/*
 * motion_estimator.cpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 */

#include "motion_estimator.hpp"
#include "arm_math.h"		// CMSIS-DSP matrix functions
#include <math.h>

#define MOTION_MS_PER_SECOND		1000u
#define MOTION_NM_PER_UM			1000.0f
#define MOTION_MIN_SPEED_SAMPLES	2u			// difference quotient
#define MOTION_MIN_FIT_SAMPLES		3u			// parabola: speed and acceleration
#define MOTION_ACCEL_FACTOR			2.0f		// p''(t) = 2*c
#define MOTION_COEFFICIENTS			3u			// a, b, c of the parabola
#define MOTION_CONSTANT				0u			// column of a: 1
#define MOTION_LINEAR				1u			// column of b: t
#define MOTION_SQUARE				2u			// column of c: t^2

//-----------------------------------------------------------------------------------------
/**
 * @brief  Rounds a float result and limits it to the int32_t range.
 * @param  value  result in um/s or um/s^2
 * @return rounded and limited value
 */
static int32_t round_to_int32(float value)
{
	if (value >= (float)INT32_MAX)
		return INT32_MAX;
	if (value <= (float)INT32_MIN)
		return INT32_MIN;
	return (int32_t)lroundf(value);
}

//-----------------------------------------------------------------------------------------
/**
 * @brief  Empty history, default window (MOTION_DEFAULT_WINDOW_MS, all samples).
 * @param  ticks_per_second  resolution of the time stamps passed to addSample()
 */
MotionEstimator::MotionEstimator(uint32_t ticks_per_second)
	: ticks_per_second(ticks_per_second)
{
	// window in ticks; divide first so the product stays within 32 bit
	window_ticks = ticks_per_second / MOTION_MS_PER_SECOND * MOTION_DEFAULT_WINDOW_MS;
	gap_ticks = window_ticks;
	fit_size = MOTION_HISTORY_SIZE;
	cycle_ticks = 0;
	reset();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Adapts the fit to the sample cycle time.
 * @details Fit size: as many samples as cover MOTION_FIT_SPAN_MS (3 ... MOTION_HISTORY_SIZE),
 *         window: (fit size - 1) cycles + half a cycle, gap limit: MOTION_GAP_CYCLES cycles.
 *         The history is kept, the next addSample() uses the new values.
 * @param  sample_cycle_ticks  time between two samples in timer ticks, 0 is ignored
 */
void MotionEstimator::setCycleTicks(uint32_t sample_cycle_ticks){
	if (sample_cycle_ticks == 0)
		return;

	// samples spaced by one cycle that cover the span, +1 for the newest sample
	uint32_t span_ticks = ticks_per_second / MOTION_MS_PER_SECOND * MOTION_FIT_SPAN_MS;
	uint32_t samples = span_ticks / sample_cycle_ticks + 1;
	if (samples < MOTION_MIN_FIT_SAMPLES)
		samples = MOTION_MIN_FIT_SAMPLES;
	if (samples > MOTION_HISTORY_SIZE)
		samples = MOTION_HISTORY_SIZE;

	cycle_ticks = sample_cycle_ticks;
	fit_size = (uint8_t)samples;
	// the fit_size newest samples are (fit_size - 1) cycles old, + half a cycle for jitter
	window_ticks = sample_cycle_ticks * (fit_size - 1) + sample_cycle_ticks / 2;
	gap_ticks = sample_cycle_ticks * MOTION_GAP_CYCLES;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Forgets the history, speed and acceleration become 0.
 */
void MotionEstimator::reset(){
	newest = 0;
	count = 0;
	speed_um_s = 0;
	acceleration_um_s2 = 0;
	fit_samples = 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Stores a position and recalculates speed and acceleration.
 * @details A gap longer than the gap limit starts a new history (e.g. caliper unplugged).
 * @param  position    position in nanometres
 * @param  time_ticks  time stamp of the position, a wrapping counter is allowed
 * @note   Called from the DRO interrupt once per frame.
 */
void MotionEstimator::addSample(int32_t position, uint32_t time_ticks){
	if (count > 0 && time_ticks - timestamp[newest] > gap_ticks)
		reset();		// unsigned difference is wrap safe

	// next slot of the ring buffer, overwrites the oldest sample when full
	if (count > 0)
		newest = (newest + 1) % MOTION_HISTORY_SIZE;
	position_nm[newest] = position;
	timestamp[newest] = time_ticks;
	if (count < MOTION_HISTORY_SIZE)
		count++;

	estimate();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Least squares fit of p(t) = a + b t + c t^2 over the samples within the window.
 * @details Time and position are relative to the newest sample (t <= 0, p(0) ~ 0), this
 *         keeps single precision accurate. Design matrix X (rows [1 t t^2]), normal
 *         equations X'X [a b c]' = X'p solved with CMSIS-DSP; speed = b, acceleration = 2c.
 *         With 2 samples: difference quotient, acceleration 0; with fewer: both 0.
 */
void MotionEstimator::estimate(){
	float design[MOTION_HISTORY_SIZE][MOTION_COEFFICIENTS];	// X
	float values[MOTION_HISTORY_SIZE];						// p in um
	uint8_t used = 0;

	for (uint8_t age = 0; age < count && used < fit_size; age++){
		// walk back from the newest sample through the ring buffer
		uint8_t index = (newest + MOTION_HISTORY_SIZE - age) % MOTION_HISTORY_SIZE;
		uint32_t age_ticks = timestamp[newest] - timestamp[index];
		if (age_ticks > window_ticks)
			break;		// older samples are outside the window as well

		float t = -(float)age_ticks / (float)ticks_per_second;		// seconds, <= 0
		design[used][MOTION_CONSTANT] = 1.0f;
		design[used][MOTION_LINEAR] = t;
		design[used][MOTION_SQUARE] = t * t;
		values[used] = (float)(position_nm[index] - position_nm[newest]) / MOTION_NM_PER_UM;
		used++;
	}

	if (used >= MOTION_MIN_FIT_SAMPLES){
		float design_transposed[MOTION_COEFFICIENTS][MOTION_HISTORY_SIZE];	// X'
		float normal[MOTION_COEFFICIENTS][MOTION_COEFFICIENTS];				// X'X
		float normal_inverse[MOTION_COEFFICIENTS][MOTION_COEFFICIENTS];
		float right_side[MOTION_COEFFICIENTS];								// X'p
		float coefficients[MOTION_COEFFICIENTS];							// a, b, c
		arm_matrix_instance_f32 design_matrix;
		arm_matrix_instance_f32 transposed_matrix;
		arm_matrix_instance_f32 normal_matrix;
		arm_matrix_instance_f32 inverse_matrix;
		arm_mat_init_f32(&design_matrix, used, MOTION_COEFFICIENTS, &design[0][0]);
		arm_mat_init_f32(&transposed_matrix, MOTION_COEFFICIENTS, used, &design_transposed[0][0]);
		arm_mat_init_f32(&normal_matrix, MOTION_COEFFICIENTS, MOTION_COEFFICIENTS, &normal[0][0]);
		arm_mat_init_f32(&inverse_matrix, MOTION_COEFFICIENTS, MOTION_COEFFICIENTS, &normal_inverse[0][0]);

		arm_mat_trans_f32(&design_matrix, &transposed_matrix);					// X'
		arm_mat_mult_f32(&transposed_matrix, &design_matrix, &normal_matrix);	// X'X
		arm_mat_vec_mult_f32(&transposed_matrix, values, right_side);			// X'p
		// the inverse overwrites normal; singular only for equal time stamps
		if (arm_mat_inverse_f32(&normal_matrix, &inverse_matrix) == ARM_MATH_SUCCESS){
			arm_mat_vec_mult_f32(&inverse_matrix, right_side, coefficients);	// (X'X)^-1 X'p
			float speed = coefficients[MOTION_LINEAR];
			float acceleration = MOTION_ACCEL_FACTOR * coefficients[MOTION_SQUARE];
			if (isfinite(speed) && isfinite(acceleration)){
				speed_um_s = round_to_int32(speed);
				acceleration_um_s2 = round_to_int32(acceleration);
				fit_samples = used;
				return;
			}
		}
	}

	if (used >= MOTION_MIN_SPEED_SAMPLES){
		// difference quotient between the newest and the previous sample
		uint8_t previous = (newest + MOTION_HISTORY_SIZE - 1) % MOTION_HISTORY_SIZE;
		uint32_t delta_ticks = timestamp[newest] - timestamp[previous];
		if (delta_ticks > 0){
			float delta_um = (float)(position_nm[newest] - position_nm[previous]) / MOTION_NM_PER_UM;
			speed_um_s = round_to_int32(delta_um * (float)ticks_per_second / (float)delta_ticks);
			acceleration_um_s2 = 0;
			fit_samples = MOTION_MIN_SPEED_SAMPLES;
			return;
		}
	}

	speed_um_s = 0;
	acceleration_um_s2 = 0;
	fit_samples = 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Speed at the newest sample.
 * @return micrometres per second
 */
int32_t MotionEstimator::getSpeedUmPerS(){
	return speed_um_s;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Acceleration at the newest sample.
 * @return micrometres per second^2 (0 with fewer than 3 samples)
 */
int32_t MotionEstimator::getAccelerationUmPerS2(){
	return acceleration_um_s2;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Samples used by the last estimate.
 * @return 0 none, 2 speed only (difference quotient), >= 3 speed and acceleration
 */
uint8_t MotionEstimator::getFitSamples(){
	return fit_samples;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Maximum samples per fit for the current cycle time (setCycleTicks()).
 * @return 3 ... MOTION_HISTORY_SIZE
 */
uint8_t MotionEstimator::getFitSize(){
	return fit_size;
}
