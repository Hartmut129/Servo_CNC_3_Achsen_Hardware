/*
 * axis_model.hpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 *
 *  State space model and state observer of a machine axis
 *  DC motor -> gearbox -> coupling -> Acme lead screw -> bronze nut -> slide in dovetails
 *
 *  physics behind the model:
 *  - the moving mass hardly matters (15 kg through a 2 mm lead), the speed follows the
 *    motor voltage with a short time constant (rotor + gearbox, ~10 ... 50 ms)
 *  - the Acme screw with bronze nut is self locking: the slide stands still without
 *    torque, the load can not drive the motor back
 *  - the dovetail and the nut friction dominate: a duty below the breakaway value does
 *    not move the slide, while moving the kinetic (Coulomb) friction needs coulomb_x duty
 *  - backlash in the nut: after a reversal the motor turns backlash mm before the slide
 *    follows
 *
 *  linear model (friction compensated input u, see AxisMpc):
 *      dx/dt = v
 *      dv/dt = (K * (u + d) - v) / tau
 *      dd/dt = 0                   d: input disturbance (friction / load mismatch)
 *  state z = [x mm, v mm/s, d duty], discretised exactly for the control period
 *  acceleration a = (K * (u + d) - v) / tau
 *
 *  AxisObserver: Kalman filter on z; predicts every control period with the applied u,
 *  corrects with the DRO position whenever a new frame arrives (multi rate)
 *
 *  matrix and vector operations: CMSIS-DSP (arm_mat_*_f32, arm_*_f32)
 */

#ifndef INC_AXIS_MODEL_HPP_
#define INC_AXIS_MODEL_HPP_

#include "arm_math.h"		// CMSIS-DSP matrix and vector functions

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define AXIS_STATES				3		// position, speed, disturbance
#define AXIS_STATE_POSITION		0
#define AXIS_STATE_SPEED		1
#define AXIS_STATE_DISTURBANCE	2
#define AXIS_CONTROL_PERIOD_S	0.01f	// model step = controller call interval

/// identified (or default) parameters of an axis, duty values are magnitudes 0 ... 1
typedef struct {
	float gain_positive;		// mm/s per duty above the Coulomb friction, moving +
	float gain_negative;		// same for moving -
	float coulomb_positive;		// duty to keep moving + (kinetic friction)
	float coulomb_negative;
	float breakaway_positive;	// duty to start moving + from rest (static friction)
	float breakaway_negative;
	float time_constant;		// s, speed response
	float backlash;				// mm, nut backlash
	int8_t direction;			// +1: positive duty moves the DRO positive, -1: reversed
	bool identified;			// false: defaults from the mechanics estimate
} AxisParameters;

void axis_parameters_default(AxisParameters* parameters);

/**
 * @brief  Discrete state space model of one machine axis.
 * @details State z = [position mm, speed mm/s, disturbance duty], input u = friction
 *         compensated duty, output y = position (DRO):
 *             z(k+1) = A z(k) + B u(k),    y(k) = C z(k),    C = [1 0 0]
 *         discretize() computes A and B exactly for the control period from the axis
 *         parameters (gain K, time constant tau). The matrices are stored as arrays and as
 *         CMSIS-DSP matrix instances (A, A', B, C, C') for AxisObserver and AxisMpc.
 *         step() calculates one period, acceleration() the slope of the speed.
 */
class AxisModel{
public:
	float transition[AXIS_STATES][AXIS_STATES];	// A: z(k+1) = A z(k) + B u(k)
	float transition_transposed[AXIS_STATES][AXIS_STATES];	// A'
	float input[AXIS_STATES];					// B
	float output[AXIS_STATES];					// C = [1 0 0]: the DRO measures the position
	arm_matrix_instance_f32 transition_matrix;	// A  3 x 3
	arm_matrix_instance_f32 transposed_matrix;	// A' 3 x 3
	arm_matrix_instance_f32 input_matrix;		// B  3 x 1
	arm_matrix_instance_f32 output_matrix;		// C  1 x 3
	arm_matrix_instance_f32 output_transposed;	// C' 3 x 1
	float gain;					// mean of gain_positive / gain_negative
	float time_constant;

	AxisModel();
	void discretize(const AxisParameters* parameters, float period);
	void step(const float* state, float input_value, float* next) const;
	float acceleration(const float* state, float input_value) const;
};

/**
 * @brief  Kalman filter for the state of one axis (position, speed, disturbance).
 * @details predict() runs every control period with the applied model input:
 *             z = A z + B u,   P = A P A' + Q
 *         correct() runs when a new DRO frame arrives (multi rate, ~300 ms):
 *             K = P C' / (C P C' + R),   z += K (y - C z),   P -= K C P
 *         Between DRO frames the state is the model prediction; the disturbance state
 *         learns the friction / load the model does not know (offset free control).
 *         holdStill() sets the speed to 0 while the slide is parked (self locking screw).
 *         All matrix operations use CMSIS-DSP.
 */
class AxisObserver{
private:
	float state[AXIS_STATES];
	float covariance[AXIS_STATES][AXIS_STATES];		// P
	float process_noise[AXIS_STATES][AXIS_STATES];	// Q, diagonal: variance per period
	arm_matrix_instance_f32 covariance_matrix;
	arm_matrix_instance_f32 noise_matrix;
	float measurement_noise;			// R: variance of the DRO position, mm^2
	const AxisModel* model;				// set by predict(), used by correct() for C
protected:
public:
	AxisObserver();
	void reset(float position);
	void predict(const AxisModel* model, float input_value);
	void correct(float measured_position);
	void holdStill();					// slide parked (self locking): speed is 0
	void setNoise(float position_noise, float speed_noise, float disturbance_noise,
				  float measurement);
	const float* getState();
	float getPosition();
	float getSpeed();
	float getDisturbance();
	float getDeviation(uint8_t state);	// standard deviation of a state estimate
};



#ifdef __cplusplus
}
#endif

#endif /* INC_AXIS_MODEL_HPP_ */
