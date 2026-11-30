/*
 * axis_model.cpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 */

#include "axis_model.hpp"
#include <math.h>

// defaults: rough estimate for the mechanics, replaced by AxisIdentification
#define AXIS_DEFAULT_GAIN			20.0f		// mm/s per duty
#define AXIS_DEFAULT_COULOMB		0.15f		// duty
#define AXIS_DEFAULT_BREAKAWAY		0.20f		// duty
#define AXIS_DEFAULT_TIME_CONSTANT	0.03f		// s
#define AXIS_DEFAULT_BACKLASH		0.05f		// mm
#define AXIS_HALF					0.5f
#define AXIS_OUTPUTS				1			// the DRO measures one value: the position

// observer noise defaults (variances per control period / per measurement)
#define OBSERVER_POSITION_NOISE		1e-8f		// mm^2
#define OBSERVER_SPEED_NOISE		1e-3f		// (mm/s)^2
#define OBSERVER_DISTURBANCE_NOISE	1e-6f		// duty^2
#define OBSERVER_MEASUREMENT_NOISE	2e-5f		// mm^2: 0.01 mm steps + timing jitter
#define OBSERVER_INITIAL_SPEED		1.0f		// (mm/s)^2 uncertainty after reset
#define OBSERVER_INITIAL_DISTURBANCE 1e-2f		// duty^2

//-----------------------------------------------------------------------------------------
/**
 * @brief  Fills the parameters with a rough estimate of the mechanics.
 * @details Used until the axis is identified: gain 20 mm/s per duty, Coulomb friction 0.15,
 *         breakaway 0.20, time constant 30 ms, backlash 0.05 mm, normal motor polarity.
 * @param  parameters  structure to fill
 */
void axis_parameters_default(AxisParameters* parameters){
	parameters->gain_positive = AXIS_DEFAULT_GAIN;
	parameters->gain_negative = AXIS_DEFAULT_GAIN;
	parameters->coulomb_positive = AXIS_DEFAULT_COULOMB;
	parameters->coulomb_negative = AXIS_DEFAULT_COULOMB;
	parameters->breakaway_positive = AXIS_DEFAULT_BREAKAWAY;
	parameters->breakaway_negative = AXIS_DEFAULT_BREAKAWAY;
	parameters->time_constant = AXIS_DEFAULT_TIME_CONSTANT;
	parameters->backlash = AXIS_DEFAULT_BACKLASH;
	parameters->direction = 1;
	parameters->identified = false;
}

//=========================================================================================
// model
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets up the CMSIS-DSP matrix instances on the member arrays and C = [1 0 0].
 * @details The model starts with the default parameters (axis_parameters_default()) so it
 *         is usable before configure(); discretize() replaces A and B.
 */
AxisModel::AxisModel(){
	arm_mat_init_f32(&transition_matrix, AXIS_STATES, AXIS_STATES, &transition[0][0]);
	arm_mat_init_f32(&transposed_matrix, AXIS_STATES, AXIS_STATES, &transition_transposed[0][0]);
	arm_mat_init_f32(&input_matrix, AXIS_STATES, 1, input);
	arm_mat_init_f32(&output_matrix, AXIS_OUTPUTS, AXIS_STATES, output);
	arm_mat_init_f32(&output_transposed, AXIS_STATES, AXIS_OUTPUTS, output);	// vector: same data

	arm_fill_f32(0.0f, output, AXIS_STATES);
	output[AXIS_STATE_POSITION] = 1.0f;

	AxisParameters defaults;
	axis_parameters_default(&defaults);
	discretize(&defaults, AXIS_CONTROL_PERIOD_S);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Calculates A, A' and B for one period from the axis parameters.
 * @details Exact discretisation of dx/dt = v, dv/dt = (K (u + d) - v) / tau, dd/dt = 0
 *         (zero order hold of u):
 *             alpha  = e^(-T/tau)                  speed decay per period
 *             v(k+1) = alpha v + K (1-alpha) (u+d)
 *             x(k+1) = x + tau (1-alpha) v + K (T - tau (1-alpha)) (u+d)
 *         K is the mean of the gains of both directions; the direction dependent gain and
 *         the friction are compensated in AxisMpc before the model input.
 * @param  parameters  axis parameters (gain, time constant)
 * @param  period      control period in s (AXIS_CONTROL_PERIOD_S)
 */
void AxisModel::discretize(const AxisParameters* parameters, float period){
	gain = (parameters->gain_positive + parameters->gain_negative) * AXIS_HALF;
	time_constant = parameters->time_constant;

	float alpha = expf(-period / time_constant);
	float speed_to_position = time_constant * (1.0f - alpha);		// integral of the decay
	float input_to_position = gain * (period - speed_to_position);
	float input_to_speed = gain * (1.0f - alpha);

	arm_fill_f32(0.0f, &transition[0][0], AXIS_STATES * AXIS_STATES);
	transition[AXIS_STATE_POSITION][AXIS_STATE_POSITION] = 1.0f;
	transition[AXIS_STATE_POSITION][AXIS_STATE_SPEED] = speed_to_position;
	transition[AXIS_STATE_POSITION][AXIS_STATE_DISTURBANCE] = input_to_position;
	transition[AXIS_STATE_SPEED][AXIS_STATE_SPEED] = alpha;
	transition[AXIS_STATE_SPEED][AXIS_STATE_DISTURBANCE] = input_to_speed;
	transition[AXIS_STATE_DISTURBANCE][AXIS_STATE_DISTURBANCE] = 1.0f;
	arm_mat_trans_f32(&transition_matrix, &transposed_matrix);		// A' for P = A P A' + Q

	input[AXIS_STATE_POSITION] = input_to_position;
	input[AXIS_STATE_SPEED] = input_to_speed;
	input[AXIS_STATE_DISTURBANCE] = 0.0f;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  One period of the model: next = A state + B input_value.
 * @param  state        current state [x, v, d]
 * @param  input_value  friction compensated duty of this period
 * @param  next         result, may not be the same array as state
 */
void AxisModel::step(const float* state, float input_value, float* next) const {
	float input_part[AXIS_STATES];
	arm_mat_vec_mult_f32(&transition_matrix, state, next);			// A z
	arm_scale_f32(input, input_value, input_part, AXIS_STATES);		// B u
	arm_add_f32(next, input_part, next, AXIS_STATES);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Acceleration at the start of a period: dv/dt = (K (u + d) - v) / tau.
 * @param  state        state [x, v, d]
 * @param  input_value  friction compensated duty
 * @return acceleration in mm/s^2
 */
float AxisModel::acceleration(const float* state, float input_value) const {
	float drive = gain * (input_value + state[AXIS_STATE_DISTURBANCE]);
	return (drive - state[AXIS_STATE_SPEED]) / time_constant;
}

//=========================================================================================
// observer
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Matrix instances on P and Q, default noise values, state at 0 at rest.
 */
AxisObserver::AxisObserver(){
	arm_mat_init_f32(&covariance_matrix, AXIS_STATES, AXIS_STATES, &covariance[0][0]);
	arm_mat_init_f32(&noise_matrix, AXIS_STATES, AXIS_STATES, &process_noise[0][0]);
	model = 0;
	setNoise(OBSERVER_POSITION_NOISE, OBSERVER_SPEED_NOISE, OBSERVER_DISTURBANCE_NOISE,
			 OBSERVER_MEASUREMENT_NOISE);
	reset(0.0f);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Starts the estimate at a known position at rest.
 * @details Speed and disturbance 0, their uncertainty large (OBSERVER_INITIAL_...), so the
 *         first DRO frames correct them quickly; the position uncertainty is the
 *         measurement noise.
 * @param  position  start position in mm
 */
void AxisObserver::reset(float position){
	arm_fill_f32(0.0f, state, AXIS_STATES);
	arm_fill_f32(0.0f, &covariance[0][0], AXIS_STATES * AXIS_STATES);
	state[AXIS_STATE_POSITION] = position;
	covariance[AXIS_STATE_POSITION][AXIS_STATE_POSITION] = measurement_noise;
	covariance[AXIS_STATE_SPEED][AXIS_STATE_SPEED] = OBSERVER_INITIAL_SPEED;
	covariance[AXIS_STATE_DISTURBANCE][AXIS_STATE_DISTURBANCE] = OBSERVER_INITIAL_DISTURBANCE;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the noise model of the Kalman filter.
 * @details Q (diagonal) is the variance added per control period: how much the model may
 *         be wrong per step in position, speed and disturbance. R is the variance of one
 *         DRO measurement (0.01 mm steps -> ~1e-5 mm^2 plus timing jitter). Larger Q /
 *         smaller R: the estimate follows the measurements faster but more noisily.
 * @param  position_noise     Q position, mm^2
 * @param  speed_noise        Q speed, (mm/s)^2
 * @param  disturbance_noise  Q disturbance, duty^2
 * @param  measurement        R, mm^2
 */
void AxisObserver::setNoise(float position_noise, float speed_noise, float disturbance_noise,
							float measurement){
	arm_fill_f32(0.0f, &process_noise[0][0], AXIS_STATES * AXIS_STATES);
	process_noise[AXIS_STATE_POSITION][AXIS_STATE_POSITION] = position_noise;
	process_noise[AXIS_STATE_SPEED][AXIS_STATE_SPEED] = speed_noise;
	process_noise[AXIS_STATE_DISTURBANCE][AXIS_STATE_DISTURBANCE] = disturbance_noise;
	measurement_noise = measurement;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Time update for one control period.
 * @details z = A z + B u (model step), P = A P A' + Q (CMSIS-DSP). Remembers the model for
 *         the next correct().
 * @param  axis_model   model with the current A, B, C
 * @param  input_value  friction compensated duty that was applied in this period
 * @note   Call once per control period, after a possible correct().
 */
void AxisObserver::predict(const AxisModel* axis_model, float input_value){
	model = axis_model;
	float next[AXIS_STATES];
	model->step(state, input_value, next);
	arm_copy_f32(next, state, AXIS_STATES);

	float product[AXIS_STATES][AXIS_STATES];
	float propagated[AXIS_STATES][AXIS_STATES];
	arm_matrix_instance_f32 product_matrix;
	arm_matrix_instance_f32 propagated_matrix;
	arm_mat_init_f32(&product_matrix, AXIS_STATES, AXIS_STATES, &product[0][0]);
	arm_mat_init_f32(&propagated_matrix, AXIS_STATES, AXIS_STATES, &propagated[0][0]);

	arm_mat_mult_f32(&model->transition_matrix, &covariance_matrix, &product_matrix);	// A P
	arm_mat_mult_f32(&product_matrix, &model->transposed_matrix, &propagated_matrix);	// A P A'
	arm_mat_add_f32(&propagated_matrix, &noise_matrix, &covariance_matrix);				// + Q
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Measurement update with a new DRO position.
 * @details S = C P C' + R, K = P C' / S, z += K (y - C z), P -= K C P (CMSIS-DSP).
 *         Without a preceding predict() (no model known yet) nothing is done.
 * @param  measured_position  DRO position in mm
 * @note   Call only when a new frame arrived, not every period.
 */
void AxisObserver::correct(float measured_position){
	if (model == 0)
		return;		// predict() has not run yet: no model

	float covariance_output[AXIS_STATES];		// P C'  3 x 1
	float output_covariance[AXIS_STATES];		// C P   1 x 3
	float innovation_variance;					// C P C' 1 x 1
	float kalman_gain[AXIS_STATES];
	float correction[AXIS_STATES][AXIS_STATES];	// K C P 3 x 3
	arm_matrix_instance_f32 covariance_output_matrix;
	arm_matrix_instance_f32 output_covariance_matrix;
	arm_matrix_instance_f32 innovation_matrix;
	arm_matrix_instance_f32 gain_matrix;
	arm_matrix_instance_f32 correction_matrix;
	arm_mat_init_f32(&covariance_output_matrix, AXIS_STATES, AXIS_OUTPUTS, covariance_output);
	arm_mat_init_f32(&output_covariance_matrix, AXIS_OUTPUTS, AXIS_STATES, output_covariance);
	arm_mat_init_f32(&innovation_matrix, AXIS_OUTPUTS, AXIS_OUTPUTS, &innovation_variance);
	arm_mat_init_f32(&gain_matrix, AXIS_STATES, AXIS_OUTPUTS, kalman_gain);
	arm_mat_init_f32(&correction_matrix, AXIS_STATES, AXIS_STATES, &correction[0][0]);

	arm_mat_mult_f32(&covariance_matrix, &model->output_transposed, &covariance_output_matrix);	// P C'
	arm_mat_mult_f32(&model->output_matrix, &covariance_output_matrix, &innovation_matrix);		// C P C'
	arm_scale_f32(covariance_output, 1.0f / (innovation_variance + measurement_noise),
				  kalman_gain, AXIS_STATES);													// K

	float predicted_output;
	arm_dot_prod_f32(model->output, state, AXIS_STATES, &predicted_output);			// C z
	float state_correction[AXIS_STATES];
	arm_scale_f32(kalman_gain, measured_position - predicted_output, state_correction, AXIS_STATES);
	arm_add_f32(state, state_correction, state, AXIS_STATES);						// z += K (y - C z)

	arm_mat_mult_f32(&model->output_matrix, &covariance_matrix, &output_covariance_matrix);	// C P
	arm_mat_mult_f32(&gain_matrix, &output_covariance_matrix, &correction_matrix);			// K C P
	arm_mat_sub_f32(&covariance_matrix, &correction_matrix, &covariance_matrix);			// P -= K C P
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the estimated speed to 0 while the slide is parked.
 * @details The self locking screw and the friction hold the slide, so the speed is known to
 *         be 0; this keeps the estimate from drifting on the DRO quantisation.
 */
void AxisObserver::holdStill(){
	state[AXIS_STATE_SPEED] = 0.0f;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Current state estimate.
 * @return pointer to [position mm, speed mm/s, disturbance duty], valid until the next
 *         predict() / correct()
 */
const float* AxisObserver::getState(){
	return state;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Estimated position.
 * @return mm
 */
float AxisObserver::getPosition(){
	return state[AXIS_STATE_POSITION];
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Estimated speed.
 * @return mm/s
 */
float AxisObserver::getSpeed(){
	return state[AXIS_STATE_SPEED];
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Estimated input disturbance (friction / load the model does not know).
 * @return duty, added to the model input
 */
float AxisObserver::getDisturbance(){
	return state[AXIS_STATE_DISTURBANCE];
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Uncertainty of a state estimate: square root of its covariance diagonal element.
 * @details Small after a DRO correction, grows with the process noise Q until the next
 *         frame; a value that keeps growing means the measurements do not reach the filter.
 * @param  state_index  AXIS_STATE_POSITION, _SPEED or _DISTURBANCE (others: 0)
 * @return standard deviation in the unit of the state (mm, mm/s, duty)
 */
float AxisObserver::getDeviation(uint8_t state_index){
	if (state_index >= AXIS_STATES)
		return 0.0f;
	float variance = covariance[state_index][state_index];
	if (variance <= 0.0f)
		return 0.0f;		// rounding can make it slightly negative right after a correction
	return sqrtf(variance);
}
