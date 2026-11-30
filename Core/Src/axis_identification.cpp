/*
 * axis_identification.cpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 */

#include "axis_identification.hpp"
#include <math.h>

#define IDENT_DUTY_STEP			0.01f		// breakaway search step
#define IDENT_DUTY_MAX			0.8f		// never more during the test
#define IDENT_MOVE_MM			0.03f		// 3 DRO counts: the slide moved
#define IDENT_REST_MM			0.015f		// position change between frames at rest
#define IDENT_BREAKAWAY_FRAMES	2u			// frames per breakaway step
#define IDENT_LEVEL_STEP		0.05f		// duty above breakaway per level
#define IDENT_SETTLE_FRAMES		1u			// first frame of a run: speed still rising
#define IDENT_MIN_FIT_POINTS	2u
#define IDENT_TEST_SPEED		5.0f		// mm/s: highest feed of interest
#define IDENT_RETURN_MM			1.0f		// return to start: close enough
#define IDENT_DEFAULT_TRAVEL	20.0f		// mm
#define IDENT_MIN_TIME_CONSTANT	0.001f		// s
#define IDENT_NM_PER_MM			1000000.0f
#define IDENT_HALF_RANGE		0x80000000u	// wrap safe "later than" for TIM5 counts
#define IDENT_MIN_DENOMINATOR	1e-12f		// all x equal: no line

static const int8_t run_signs[IDENT_RUNS_PER_LEVEL] = { 1, 1, -1, -1 };

//-----------------------------------------------------------------------------------------
/**
 * @brief  Least squares line y = intercept + slope * x.
 * @param  x, y       data points
 * @param  count      number of points
 * @param  slope      result
 * @param  intercept  result
 * @return false with fewer than 2 points or all x equal (no line)
 */
static bool fit_line(const float* x, const float* y, uint8_t count, float* slope, float* intercept)
{
	if (count < IDENT_MIN_FIT_POINTS)
		return false;
	float sum_x = 0, sum_y = 0, sum_xx = 0, sum_xy = 0;
	for (uint8_t i = 0; i < count; i++){
		sum_x += x[i];
		sum_y += y[i];
		sum_xx += x[i] * x[i];
		sum_xy += x[i] * y[i];
	}
	// normal equations of the line: n * sum xx - (sum x)^2 is n^2 * variance of x
	float denominator = (float)count * sum_xx - sum_x * sum_x;
	if (fabsf(denominator) < IDENT_MIN_DENOMINATOR)
		return false;
	*slope = ((float)count * sum_xy - sum_x * sum_y) / denominator;
	*intercept = (sum_y - *slope * sum_x) / (float)count;
	return true;
}

//=========================================================================================
// control
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Binds the test to its sensor and drive, state idle, default parameters.
 * @param  sensor  position feedback
 * @param  drive   motor output
 */
AxisIdentification::AxisIdentification(PositionSensor& sensor, AxisDrive& drive)
	: sensor(sensor), drive(drive)
{
	axis_parameters_default(&result);
	state = IDENT_IDLE;
	after_rest = IDENT_IDLE;
	error = IDENT_OK;
	travel_limit = IDENT_DEFAULT_TRAVEL;
	output = 0.0f;
	run_count = 0;
	level = 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Starts the test at the current position.
 * @details Takes the current position as home, enables the drive and waits for rest before
 *         the breakaway search. Fails at once (IDENT_ERROR_DRO_LOST) without sensor data.
 * @param  travel_limit_mm  allowed travel to each side of the start position
 */
void AxisIdentification::start(float travel_limit_mm){
	DroSample sample;
	if (!sensor.isConnected() || !sensor.getSample(&sample)){
		fail(IDENT_ERROR_DRO_LOST);
		return;
	}
	axis_parameters_default(&result);
	travel_limit = travel_limit_mm;
	home = (float)sample.position_nm / IDENT_NM_PER_MM;
	position = home;
	frame = sample.frame;
	last_motion = 0;
	run_count = 0;
	level = 0;
	run_index = 0;
	error = IDENT_OK;
	output = 0.0f;
	drive.setDuty(0.0f);
	drive.enable(true);
	breakaway_test = 1;
	waitRest(IDENT_BREAKAWAY);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Stops the test: duty 0, drive disabled, state IDENT_FAILED / IDENT_ERROR_ABORTED.
 */
void AxisIdentification::abort(){
	fail(IDENT_ERROR_ABORTED);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Ends the test with an error: duty 0, drive disabled.
 * @param  reason  error code for getError()
 */
void AxisIdentification::fail(IdentError reason){
	error = reason;
	state = IDENT_FAILED;
	output = 0.0f;
	drive.setDuty(0.0f);
	drive.enable(false);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Duty 0 and wait until two DRO frames in a row show the same position.
 * @param  next  state that follows the rest (IDENT_BREAKAWAY or IDENT_RUN)
 */
void AxisIdentification::waitRest(IdentState next){
	after_rest = next;
	rest_frame = frame;
	rest_position = position;
	output = 0.0f;
	state = IDENT_WAIT_REST;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  One period of the test state machine, sets the drive duty.
 * @details IDENT_WAIT_REST  duty 0 until the slide stands still
 *         IDENT_BREAKAWAY  duty raised by IDENT_DUTY_STEP every 2 frames until the slide
 *                          moves IDENT_MOVE_MM: breakaway duty, motor polarity
 *         IDENT_RUN        constant duty, the frames after the step are collected
 *         IDENT_RETURN     back to the start position after each level
 *         Without sensor data the test fails (drive off).
 * @note   Call every AXIS_CONTROL_PERIOD_S while isBusy().
 */
void AxisIdentification::update(){
	if (state == IDENT_IDLE || state == IDENT_DONE || state == IDENT_FAILED)
		return;

	if (!sensor.isConnected()){
		fail(IDENT_ERROR_DRO_LOST);
		return;
	}
	DroSample sample;
	sensor.getSample(&sample);
	bool new_frame = sample.frame != frame;
	frame = sample.frame;
	position = (float)sample.position_nm / IDENT_NM_PER_MM;

	switch (state){
		case IDENT_WAIT_REST:
			output = 0.0f;
			if (new_frame){
				bool still = fabsf(position - rest_position) < IDENT_REST_MM;
				rest_position = position;
				if (still){
					if (after_rest == IDENT_BREAKAWAY)
						startBreakaway(breakaway_test);
					else
						startRun();			// sets the run duty at once
				}
			}
			break;

		case IDENT_BREAKAWAY:
			if (frame - step_frame >= IDENT_BREAKAWAY_FRAMES){
				float moved = position - step_position;
				if (fabsf(moved) >= IDENT_MOVE_MM){
					int8_t motion = 1;
					if (moved < 0.0f)
						motion = -1;
					if (breakaway_test > 0){
						result.direction = motion;		// raw + moves the DRO this way
					}
					else if (motion == last_motion){
						fail(IDENT_ERROR_DIRECTION);
						return;
					}
					if (motion > 0)
						result.breakaway_positive = breakaway_duty;
					else
						result.breakaway_negative = breakaway_duty;
					last_motion = motion;

					if (breakaway_test > 0){
						breakaway_test = -1;
						waitRest(IDENT_BREAKAWAY);
					}
					else {
						waitRest(IDENT_RUN);
					}
					break;
				}
				breakaway_duty += IDENT_DUTY_STEP;
				if (breakaway_duty > IDENT_DUTY_MAX){
					fail(IDENT_ERROR_NO_MOVEMENT);
					return;
				}
				step_frame = frame;
				step_position = position;
			}
			output = breakaway_duty * (float)breakaway_test;
			break;

		case IDENT_RUN:
			if (new_frame){
				// frames that started after the duty step belong to the run
				uint32_t age = sample.timestamp - step_start_ticks;
				if (age < IDENT_HALF_RANGE && sample_count < IDENT_RUN_FRAMES){
					sample_time[sample_count] = (float)age / (float)SENSOR_TIMER_HZ;
					sample_offset[sample_count] = position - step_start_position;
					sample_count++;
				}
				bool beyond = (position - home) * (float)run_sign > travel_limit;
				if (sample_count >= IDENT_RUN_FRAMES || beyond){
					finishRun();
					break;
				}
			}
			output = run_output;
			break;

		case IDENT_RETURN: {
			float offset = position - home;
			if (fabsf(offset) < IDENT_RETURN_MM){
				waitRest(IDENT_RUN);
				break;
			}
			int8_t sign = 1;
			if (offset > 0.0f)
				sign = -1;
			last_motion = sign;
			float duty = breakawayFor(sign) + IDENT_LEVEL_STEP;
			if (duty > IDENT_DUTY_MAX)
				duty = IDENT_DUTY_MAX;
			output = duty * (float)sign * (float)result.direction;
			break;
		}

		default:
			output = 0.0f;
			break;
	}
	drive.setDuty(output);
}

//=========================================================================================
// test steps
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Starts a breakaway search at duty 0.
 * @param  test  +1: first test with positive raw duty, -1: second test with negative duty
 */
void AxisIdentification::startBreakaway(int8_t test){
	breakaway_test = test;
	breakaway_duty = 0.0f;
	step_frame = frame;
	step_position = position;
	state = IDENT_BREAKAWAY;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Breakaway duty found for a direction.
 * @param  sign  DRO direction +1 / -1
 * @return duty magnitude
 */
float AxisIdentification::breakawayFor(int8_t sign){
	if (sign > 0)
		return result.breakaway_positive;
	return result.breakaway_negative;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Starts run run_index of the current level from rest.
 * @details Duty = breakaway + (level + 1) * IDENT_LEVEL_STEP in the direction of the run;
 *         the duty is applied before the time stamp is taken, so the step time is exact.
 *         A run is "reversed" when its direction differs from the motion before (nut
 *         backlash has to be taken up first).
 */
void AxisIdentification::startRun(){
	run_sign = run_signs[run_index];
	run_duty = breakawayFor(run_sign) + (float)(level + 1) * IDENT_LEVEL_STEP;
	if (run_duty > IDENT_DUTY_MAX)
		run_duty = IDENT_DUTY_MAX;
	run_output = run_duty * (float)run_sign * (float)result.direction;
	run_reversed = run_sign != last_motion;
	last_motion = run_sign;

	step_start_position = position;
	sample_count = 0;
	output = run_output;
	drive.setDuty(output);
	step_start_ticks = sensor.getTimerTicks();
	state = IDENT_RUN;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Evaluates a run and continues with the next run, level or the evaluation.
 * @details A line through the frames after the first one (speed still rising) gives the
 *         speed (slope) and the delay (time where the line crosses the start position).
 *         After the 4 runs of a level: evaluation if a run reached IDENT_TEST_SPEED or all
 *         levels are done, otherwise return to the start position.
 */
void AxisIdentification::finishRun(){
	output = 0.0f;
	drive.setDuty(0.0f);

	RunResult* run = &runs[run_count++];
	run->level = level;
	run->sign = run_sign;
	run->reversed = run_reversed;
	run->duty = run_duty;
	run->valid = false;
	run->speed = 0.0f;
	run->delay = 0.0f;
	if (sample_count > IDENT_SETTLE_FRAMES){
		float slope, intercept;
		uint8_t points = sample_count - IDENT_SETTLE_FRAMES;
		if (fit_line(&sample_time[IDENT_SETTLE_FRAMES], &sample_offset[IDENT_SETTLE_FRAMES],
					 points, &slope, &intercept) && slope != 0.0f){
			run->valid = true;
			run->speed = slope;
			run->delay = -intercept / slope;		// line crosses the start position
		}
	}

	run_index++;
	if (run_index < IDENT_RUNS_PER_LEVEL){
		waitRest(IDENT_RUN);
		return;
	}

	// level complete: fast enough or enough levels -> evaluate, else back to the start
	run_index = 0;
	bool fast = false;
	for (uint8_t i = 0; i < run_count; i++){
		if (runs[i].level == level && runs[i].valid && fabsf(runs[i].speed) >= IDENT_TEST_SPEED)
			fast = true;
	}
	level++;
	if (fast || level >= IDENT_MAX_LEVELS){
		evaluate();
		return;
	}
	state = IDENT_RETURN;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Calculates the model parameters from all valid runs.
 * @details gain, Coulomb friction per direction: line |v| = gain * duty - gain * coulomb
 *         time constant: mean delay of the runs without reversal
 *         backlash:      speed * (delay of the reversed run - delay without reversal)
 *         Fails if there are not enough runs (travel limit too small) or the line gives a
 *         gain <= 0 or a negative friction.
 */
void AxisIdentification::evaluate(){
	output = 0.0f;
	drive.setDuty(0.0f);

	// gain and Coulomb friction per direction: |v| = gain * duty - gain * coulomb
	for (int8_t sign = 1; sign >= -1; sign -= 2){
		float duty[IDENT_MAX_LEVELS * IDENT_RUNS_PER_LEVEL];
		float speed[IDENT_MAX_LEVELS * IDENT_RUNS_PER_LEVEL];
		uint8_t count = 0;
		for (uint8_t i = 0; i < run_count; i++){
			if (runs[i].valid && runs[i].sign == sign){
				duty[count] = runs[i].duty;
				speed[count] = fabsf(runs[i].speed);
				count++;
			}
		}
		float slope, intercept;
		if (!fit_line(duty, speed, count, &slope, &intercept)){
			fail(IDENT_ERROR_TRAVEL);		// not enough valid runs with different duty
			return;
		}
		float coulomb = -intercept / slope;
		if (slope <= 0.0f || coulomb < 0.0f){
			fail(IDENT_ERROR_INCONSISTENT);
			return;
		}
		if (sign > 0){
			result.gain_positive = slope;
			result.coulomb_positive = coulomb;
		}
		else {
			result.gain_negative = slope;
			result.coulomb_negative = coulomb;
		}
	}

	// time constant: delay of the runs without reversal (no backlash in them)
	float delay_sum = 0.0f;
	uint8_t delay_count = 0;
	for (uint8_t i = 0; i < run_count; i++){
		if (runs[i].valid && !runs[i].reversed){
			delay_sum += runs[i].delay;
			delay_count++;
		}
	}
	if (delay_count == 0){
		fail(IDENT_ERROR_TRAVEL);
		return;
	}
	result.time_constant = delay_sum / (float)delay_count;
	if (result.time_constant < IDENT_MIN_TIME_CONSTANT)
		result.time_constant = IDENT_MIN_TIME_CONSTANT;

	// backlash: a reversed run starts later by backlash / speed than a run without reversal
	float backlash_sum = 0.0f;
	uint8_t backlash_count = 0;
	for (uint8_t test_level = 0; test_level < level; test_level++){
		for (int8_t sign = 1; sign >= -1; sign -= 2){
			const RunResult* reversed = 0;
			const RunResult* same = 0;
			for (uint8_t i = 0; i < run_count; i++){
				const RunResult* run = &runs[i];
				if (!run->valid || run->level != test_level || run->sign != sign)
					continue;
				if (run->reversed && reversed == 0)
					reversed = run;
				if (!run->reversed && same == 0)
					same = run;
			}
			if (reversed != 0 && same != 0){
				backlash_sum += fabsf(reversed->speed) * (reversed->delay - same->delay);
				backlash_count++;
			}
		}
	}
	result.backlash = 0.0f;
	if (backlash_count > 0)
		result.backlash = backlash_sum / (float)backlash_count;
	if (result.backlash < 0.0f)
		result.backlash = 0.0f;

	result.identified = true;
	error = IDENT_OK;
	state = IDENT_DONE;
	drive.enable(false);
}

//=========================================================================================
// results
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Current state of the test.
 * @return IDENT_DONE: result valid, IDENT_FAILED: see getError()
 */
IdentState AxisIdentification::getState(){
	return state;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Reason of a failed test.
 * @return IDENT_OK while running or after success
 */
IdentError AxisIdentification::getError(){
	return error;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Test state.
 * @return true while the test runs (update() must be called)
 */
bool AxisIdentification::isBusy(){
	return state != IDENT_IDLE && state != IDENT_DONE && state != IDENT_FAILED;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Identified parameters.
 * @return pointer to the result, valid when getState() == IDENT_DONE
 */
const AxisParameters* AxisIdentification::getResult(){
	return &result;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Progress of the speed level runs.
 * @return number of finished levels
 */
uint8_t AxisIdentification::getLevel(){
	return level;
}
