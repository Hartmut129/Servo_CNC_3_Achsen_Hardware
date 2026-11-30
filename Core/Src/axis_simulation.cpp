/*
 * axis_simulation.cpp
 *
 *  Created on: Nov 30, 2026
 *      Author: Hartmut
 */

#include "axis_simulation.hpp"

#ifdef DEBUG

#include "axis_identification.hpp"
#include "axis_mpc.hpp"
#include "main.h"
#include <math.h>

#define SIM_STEP_S				0.001f		// plant step
#define SIM_MS_PER_CONTROL		10u			// AXIS_CONTROL_PERIOD_S in plant steps
#define SIM_DRO_CYCLE_MS		300u
#define SIM_DRO_JITTER_MS		2u
#define SIM_DRO_FIRST_MS		50u
#define SIM_DRO_TIMEOUT_MS		1000u
#define SIM_DRO_COUNTS_PER_MM	100.0f		// 0.01 mm resolution
#define SIM_NM_PER_MM			1000000.0f
#define SIM_UM_PER_MM			1000.0f
#define SIM_MS_PER_SECOND		1000.0f
#define SIM_TICKS_PER_MS		(SENSOR_TIMER_HZ / 1000u)
#define SIM_TICK_OFFSET			4200000000u	// time stamps wrap after ~95 s
#define SIM_HALF				0.5f
#define SIM_RANDOM_MULTIPLIER	1664525u	// LCG (Numerical Recipes)
#define SIM_RANDOM_INCREMENT	1013904223u
#define SIM_RANDOM_RANGE		4294967296.0f
#define SIM_RANDOM_SEED			12345u

// self test
#define SELFTEST_SETTLE_MS		1000u		// DRO frames before the identification starts
#define SELFTEST_IDENT_MAX_MS	200000u
#define SELFTEST_TRAVEL_MM		20.0f
#define SELFTEST_TARGET_MM		10.0f
#define SELFTEST_FEED			4.0f		// mm/s
#define SELFTEST_START_S		0.5f
#define SELFTEST_HOLD_S			1.5f
#define SELFTEST_TAIL_S			2.0f
#define SELFTEST_MOVE_MARGIN_S	1.0f		// tracking statistics skip the acceleration phase
#define SELFTEST_MOVE_END_S		0.1f		// ... and the last part before the stop

AxisSelftest axis_selftest;

// true plant: the same as the first Python simulation (reversed polarity, asymmetric)
static const SimPlant selftest_plant = {
	-1,				// direction
	24.0f, 20.0f,	// gain + / -
	0.12f, 0.16f,	// Coulomb + / -
	0.17f, 0.21f,	// stiction + / -
	0.025f,			// time constant
	0.06f			// backlash
};

//=========================================================================================
// simulated axis
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Simulated axis with the self test plant, slide at 0.
 */
SimulatedAxis::SimulatedAxis(){
	reset(&selftest_plant);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Restarts the simulation: slide and nut at 0, at rest, time 0, no DRO frame yet.
 * @param  true_plant  true properties of the simulated axis
 */
void SimulatedAxis::reset(const SimPlant* true_plant){
	plant = *true_plant;
	motor = 0.0f;
	slide = 0.0f;
	speed = 0.0f;
	acceleration = 0.0f;
	stuck = true;
	duty = 0.0f;
	enabled = false;
	time_ms = 0;
	next_frame_ms = SIM_DRO_FIRST_MS;
	random_state = SIM_RANDOM_SEED;
	sample.position_nm = 0;
	sample.timestamp = 0;
	sample.frame = 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Random DRO cycle jitter (linear congruential generator, reproducible).
 * @return -SIM_DRO_JITTER_MS ... +SIM_DRO_JITTER_MS
 */
float SimulatedAxis::jitter(){
	random_state = random_state * SIM_RANDOM_MULTIPLIER + SIM_RANDOM_INCREMENT;
	// 0 ... 1 -> -1 ... +1 -> +- jitter
	float unit = (float)random_state / SIM_RANDOM_RANGE;
	return (unit * 2.0f - 1.0f) * (float)SIM_DRO_JITTER_MS;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Advances the simulation by 1 ms.
 * @details Stiction: the slide starts only above the stiction duty. Moving: first order
 *         speed response towards gain * (duty - coulomb * direction); friction can stop the
 *         slide but never reverse it. The nut moves with the speed, the slide follows only
 *         after the backlash is taken up. When the DRO cycle has elapsed, a frame with the
 *         slide position rounded to 0.01 mm is created.
 */
void SimulatedAxis::step(){
	float input = 0.0f;
	if (enabled)
		input = duty * (float)plant.direction;		// + moves the slide +

	if (stuck){
		float stiction = plant.stiction_negative;
		if (input > 0.0f)
			stiction = plant.stiction_positive;
		if (fabsf(input) > stiction)
			stuck = false;
	}
	if (!stuck){
		// friction opposes the motion, or the input when starting from rest
		float sign = 1.0f;
		if (speed < 0.0f || (speed == 0.0f && input < 0.0f))
			sign = -1.0f;
		float gain = plant.gain_positive;
		float coulomb = plant.coulomb_positive;
		if (sign < 0.0f){
			gain = plant.gain_negative;
			coulomb = plant.coulomb_negative;
		}
		float target_speed = gain * (input - coulomb * sign);
		acceleration = (target_speed - speed) / plant.time_constant;
		float next_speed = speed + acceleration * SIM_STEP_S;
		// friction can stop the slide but never reverse it
		if (next_speed * sign <= 0.0f){
			next_speed = 0.0f;
			acceleration = 0.0f;
			stuck = true;
		}
		speed = next_speed;
	}
	else {
		speed = 0.0f;
		acceleration = 0.0f;
	}

	// the slide follows the nut only after the backlash is taken up
	motor += speed * SIM_STEP_S;
	float half_backlash = plant.backlash * SIM_HALF;
	if (motor - slide > half_backlash)
		slide = motor - half_backlash;
	if (slide - motor > half_backlash)
		slide = motor + half_backlash;

	time_ms++;
	if (time_ms >= next_frame_ms){
		// caliper: 0.01 mm steps, time stamp at the measurement
		float counts = roundf(slide * SIM_DRO_COUNTS_PER_MM);
		sample.position_nm = (int32_t)(counts / SIM_DRO_COUNTS_PER_MM * SIM_NM_PER_MM);
		sample.timestamp = getTimerTicks();
		sample.frame++;
		next_frame_ms += SIM_DRO_CYCLE_MS + (int32_t)lroundf(jitter());
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  True slide position (not quantised).
 * @return mm
 */
float SimulatedAxis::getSlide(){
	return slide;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  True speed of the nut / slide.
 * @return mm/s
 */
float SimulatedAxis::getSpeed(){
	return speed;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Simulated time since reset().
 * @return ms
 */
uint32_t SimulatedAxis::getTimeMs(){
	return time_ms;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  PositionSensor: a frame arrived within SIM_DRO_TIMEOUT_MS.
 * @return true while frames arrive
 */
bool SimulatedAxis::isConnected(){
	return sample.frame > 0 && getTimerTicks() - sample.timestamp < SIM_DRO_TIMEOUT_MS * SIM_TICKS_PER_MS;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  PositionSensor: newest DRO frame.
 * @param  out  position, time stamp and frame number
 * @return false before the first frame
 */
bool SimulatedAxis::getSample(DroSample* out){
	*out = sample;
	return sample.frame > 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  PositionSensor: simulated time in SENSOR_TIMER_HZ ticks, wraps like TIM5.
 * @return ticks
 */
uint32_t SimulatedAxis::getTimerTicks(){
	return SIM_TICK_OFFSET + time_ms * SIM_TICKS_PER_MS;		// wraps like TIM5
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  AxisDrive: duty of the simulated motor (acts only while enabled).
 * @param  value  -1 ... +1
 */
void SimulatedAxis::setDuty(float value){
	duty = value;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  AxisDrive: switches the simulated drive on / off (off: duty 0).
 * @param  on  true: on
 */
void SimulatedAxis::enable(bool on){
	enabled = on;
	if (!on)
		duty = 0.0f;
}

//=========================================================================================
// self test
//=========================================================================================

static SimulatedAxis selftest_axis;
static AxisIdentification selftest_identification(selftest_axis, selftest_axis);
static AxisMpc selftest_mpc(selftest_axis, selftest_axis);

//-----------------------------------------------------------------------------------------
/**
 * @brief  Reference of the move test: wait, ramp to the target, hold, ramp back to 0.
 * @param  seconds  time since the start of the move test
 * @return target position in mm
 */
static float selftest_reference(float seconds){
	float ramp = SELFTEST_TARGET_MM / SELFTEST_FEED;
	float reached = SELFTEST_START_S + ramp;
	float back = reached + SELFTEST_HOLD_S;
	if (seconds < SELFTEST_START_S)
		return 0.0f;
	if (seconds < reached)
		return SELFTEST_FEED * (seconds - SELFTEST_START_S);
	if (seconds < back)
		return SELFTEST_TARGET_MM;
	if (seconds < back + ramp)
		return SELFTEST_TARGET_MM - SELFTEST_FEED * (seconds - back);
	return 0.0f;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Selects the samples for the tracking statistics.
 * @details True while the reference moves at constant feed, without the first second and
 *         the end of each ramp (acceleration and stopping phases).
 * @param  seconds  time since the start of the move test
 * @return true: sample counts for the tracking error
 */
static bool selftest_cruising(float seconds){
	float ramp = SELFTEST_TARGET_MM / SELFTEST_FEED;
	float first_start = SELFTEST_START_S + SELFTEST_MOVE_MARGIN_S;
	float first_end = SELFTEST_START_S + ramp - SELFTEST_MOVE_END_S;
	float second_start = SELFTEST_START_S + ramp + SELFTEST_HOLD_S + SELFTEST_MOVE_MARGIN_S;
	float second_end = SELFTEST_START_S + 2.0f * ramp + SELFTEST_HOLD_S - SELFTEST_MOVE_END_S;
	return (seconds > first_start && seconds < first_end) || (seconds > second_start && seconds < second_end);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief identification and move test on the simulated axis, results in axis_selftest
 * 		  run from the debugger (call axis_selftest_run()), takes a few seconds
 */
extern "C" __attribute__((used)) void axis_selftest_run(void){
	// DWT cycle counter for the run times
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

	AxisSelftest* result = &axis_selftest;
	result->runs++;
	result->plant = selftest_plant;
	result->cycles_ident_max = 0;
	result->cycles_mpc_max = 0;

	// ---- identification
	selftest_axis.reset(&selftest_plant);
	while (selftest_axis.getTimeMs() < SELFTEST_SETTLE_MS)
		selftest_axis.step();
	selftest_identification.start(SELFTEST_TRAVEL_MM);
	uint32_t start_ms = selftest_axis.getTimeMs();
	float travel_min = 0.0f;
	float travel_max = 0.0f;
	while (selftest_identification.isBusy() && selftest_axis.getTimeMs() - start_ms < SELFTEST_IDENT_MAX_MS){
		uint32_t cycles = DWT->CYCCNT;
		selftest_identification.update();
		cycles = DWT->CYCCNT - cycles;
		if (cycles > result->cycles_ident_max)
			result->cycles_ident_max = cycles;
		for (uint32_t i = 0; i < SIM_MS_PER_CONTROL; i++)
			selftest_axis.step();
		float slide = selftest_axis.getSlide();
		if (slide < travel_min)
			travel_min = slide;
		if (slide > travel_max)
			travel_max = slide;
	}
	result->ident_state = selftest_identification.getState();
	result->ident_error = selftest_identification.getError();
	result->ident_seconds = (float)(selftest_axis.getTimeMs() - start_ms) / SIM_MS_PER_SECOND;
	result->identified = *selftest_identification.getResult();
	result->travel_min = travel_min;
	result->travel_max = travel_max;
	if (result->ident_state != IDENT_DONE)
		return;

	// ---- move test with the identified parameters, fresh axis at 0
	selftest_axis.reset(&selftest_plant);
	while (selftest_axis.getTimeMs() < SELFTEST_SETTLE_MS)
		selftest_axis.step();
	uint32_t cycles = DWT->CYCCNT;
	selftest_mpc.configure(&result->identified);
	result->cycles_configure = DWT->CYCCNT - cycles;
	selftest_mpc.start();

	float ramp = SELFTEST_TARGET_MM / SELFTEST_FEED;
	float duration = SELFTEST_START_S + 2.0f * ramp + SELFTEST_HOLD_S + SELFTEST_TAIL_S;
	float hold_check = SELFTEST_START_S + ramp + SELFTEST_HOLD_S - SELFTEST_MOVE_END_S;
	uint32_t updates = 0;
	uint64_t cycle_sum = 0;
	uint32_t cruise_count = 0;
	float error_sum = 0.0f;
	float error_max = 0.0f;
	float speed_error_sum = 0.0f;
	float reference[MPC_PREDICTION_STEPS];
	start_ms = selftest_axis.getTimeMs();

	for (;;){
		float seconds = (float)(selftest_axis.getTimeMs() - start_ms) / SIM_MS_PER_SECOND;
		if (seconds >= duration)
			break;
		for (uint8_t i = 0; i < MPC_PREDICTION_STEPS; i++)
			reference[i] = selftest_reference(seconds + AXIS_CONTROL_PERIOD_S * (float)(i + 1));

		cycles = DWT->CYCCNT;
		selftest_mpc.update(reference);
		cycles = DWT->CYCCNT - cycles;
		cycle_sum += cycles;
		updates++;
		if (cycles > result->cycles_mpc_max)
			result->cycles_mpc_max = cycles;

		// statistics at the start of the period
		float error_um = (selftest_axis.getSlide() - selftest_reference(seconds)) * SIM_UM_PER_MM;
		if (selftest_cruising(seconds)){
			error_sum += fabsf(error_um);
			if (fabsf(error_um) > error_max)
				error_max = fabsf(error_um);
			speed_error_sum += fabsf(selftest_mpc.getSpeedEstimate() - selftest_axis.getSpeed());
			cruise_count++;
		}
		if (seconds < hold_check)
			result->final_error_hold_um = error_um;

		for (uint32_t i = 0; i < SIM_MS_PER_CONTROL; i++)
			selftest_axis.step();
	}
	selftest_mpc.stop();
	result->final_error_end_um = (selftest_axis.getSlide() - selftest_reference(duration)) * SIM_UM_PER_MM;
	result->track_mean_um = error_sum / (float)cruise_count;
	result->track_max_um = error_max;
	result->speed_error_mean = speed_error_sum / (float)cruise_count;
	result->cycles_mpc_mean = (uint32_t)(cycle_sum / updates);
}

#endif /* DEBUG */
