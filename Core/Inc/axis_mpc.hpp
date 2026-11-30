/*
 * axis_mpc.hpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 *
 *  Model predictive position control of one axis, feedback from the DRO only
 *
 *  input:   reference vector: target positions (mm) for the next MPC_PREDICTION_STEPS
 *           control periods, i.e. the planned path, the controller sees it in advance
 *  output:  duty cycle to the drive
 *  predictions over the horizon: position, speed and acceleration
 *
 *  every update() (call every AXIS_CONTROL_PERIOD_S):
 *  1. new DRO frame -> observer correction (Kalman filter, see axis_model.hpp)
 *  2. prediction  x = Fx z + g1 u_prev + M du  over MPC_PREDICTION_STEPS periods,
 *     MPC_CONTROL_STEPS input changes du, the input is held after the last one
 *  3. du = K (r - Fx z - g1 u_prev): unconstrained optimum of
 *        J = q * sum (x - r)^2 + rho * sum du^2
 *     K is computed once in configure() (Nc x Np matrix, 4 x 40)
 *     all matrix / vector operations with CMSIS-DSP (arm_mat_*_f32, arm_*_f32)
 *  4. friction compensation outside the linear model:
 *        duty = direction * (u * K_mean / K_dir + coulomb_dir * sign(u))
 *     limited to max_duty; u is recomputed from the limited duty (no wind up)
 *  5. parking: reference standing still and position within park_tolerance -> duty 0,
 *     the self locking screw holds the slide; released above park_release (hysteresis,
 *     both must be larger than the DRO resolution of 0.01 mm)
 *
 *  simulated with an axis model (friction, stiction, backlash, 300 ms DRO, 0.01 mm):
 *  4 mm/s tracking error ~35 um mean, final position within 1 ... 2 DRO counts
 */

#ifndef INC_AXIS_MPC_HPP_
#define INC_AXIS_MPC_HPP_

#include "axis_model.hpp"
#include "axis_drive.hpp"
#include "position_sensor.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define MPC_PREDICTION_STEPS	40		// horizon 40 x 10 ms = 0.4 s
#define MPC_CONTROL_STEPS		4		// input changes optimised within the horizon

/**
 * @brief  Model predictive position controller of one axis.
 * @details Usage:
 *           configure(parameters)  model and gain matrices (once, after identification)
 *           start()                observer at the current position, drive on
 *           update(reference)      every AXIS_CONTROL_PERIOD_S, reference = target
 *                                  positions of the next MPC_PREDICTION_STEPS periods
 *           stop()                 drive off
 *         update() returns the duty it applied to the AxisDrive and stores the predicted
 *         position, speed and acceleration over the horizon (getPredicted...()).
 *         Without sensor data (isConnected() false) the output stays 0.
 * @note   update() takes ~25000 CPU cycles in the Debug build (0.14 ms at 180 MHz): call it
 *         from the main loop (10 ms flag), not from an interrupt, so the DRO interrupts
 *         are not delayed.
 */
class AxisMpc{
private:
	PositionSensor& sensor;
	AxisDrive& drive;
	AxisParameters parameters;
	AxisModel model;
	AxisObserver observer;

	// prediction and gain matrices, built by configure()
	float free_response[MPC_PREDICTION_STEPS][AXIS_STATES];	// Fx: position from the state
	float hold_response[MPC_PREDICTION_STEPS];				// g1: position from u_prev held
	float control_gain[MPC_CONTROL_STEPS][MPC_PREDICTION_STEPS];	// K
	arm_matrix_instance_f32 free_matrix;	// Fx  Np x 3
	arm_matrix_instance_f32 gain_matrix;	// K   Nc x Np

	float position_weight;		// q
	float rate_weight;			// rho
	float max_duty;
	float park_tolerance;		// mm
	float park_release;			// mm

	float previous_input;		// friction compensated model input of the last period
	float applied_duty;
	uint32_t last_frame;
	bool running;
	bool parked;
	bool dro_lost;

	float predicted_position[MPC_PREDICTION_STEPS];
	float predicted_speed[MPC_PREDICTION_STEPS];
	float predicted_acceleration[MPC_PREDICTION_STEPS];

	void buildGains();
	void predict(const float* state, float first_input, const float* input_change);
protected:
public:
	AxisMpc(PositionSensor& sensor, AxisDrive& drive);
	void configure(const AxisParameters* axis_parameters);
	void setWeights(float position, float rate);
	void setLimits(float duty_limit, float tolerance, float release);
	void start();
	void stop();
	float update(const float* reference);

	bool isRunning();
	bool isParked();
	bool isDroLost();
	float getDuty();
	float getPositionEstimate();				// mm, observer
	float getSpeedEstimate();					// mm/s, observer
	float getAccelerationEstimate();			// mm/s^2, model with the applied input
	float getDisturbance();						// duty, friction / load mismatch
	float getStateDeviation(uint8_t state);	// observer uncertainty of a state
	float getPredictedPosition(uint8_t step);	// step 0 = end of the current period
	float getPredictedSpeed(uint8_t step);
	float getPredictedAcceleration(uint8_t step);	// at the start of the period
	const AxisParameters* getParameters();
};



#ifdef __cplusplus
}
#endif

#endif /* INC_AXIS_MPC_HPP_ */
