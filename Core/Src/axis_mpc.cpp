/*
 * axis_mpc.cpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 */

#include "axis_mpc.hpp"
#include <math.h>

#define MPC_DEFAULT_POSITION_WEIGHT	1.0f		// per mm^2
#define MPC_DEFAULT_RATE_WEIGHT		1e-4f		// per duty^2: larger = calmer, slower
#define MPC_DEFAULT_MAX_DUTY		0.9f
#define MPC_DEFAULT_PARK_TOLERANCE	0.010f		// mm, 1 DRO count
#define MPC_DEFAULT_PARK_RELEASE	0.020f		// mm, 2 DRO counts
#define MPC_NM_PER_MM				1000000.0f
#define MPC_OUTPUTS					1			// predicted output: the position

// scratch matrices of buildGains(), shared by all axes (configure() is not reentrant)
// double precision: M'M + (rho/q) I has a condition number of ~1e7, single precision
// (7 digits) gives gain errors of tens of percent
static float input_response[MPC_PREDICTION_STEPS][MPC_CONTROL_STEPS];			// Gx
static float64_t change_response[MPC_PREDICTION_STEPS][MPC_CONTROL_STEPS];	// M
static float64_t change_transposed[MPC_CONTROL_STEPS][MPC_PREDICTION_STEPS];	// M'
static float64_t hessian[MPC_CONTROL_STEPS][MPC_CONTROL_STEPS];				// M'M + (rho/q) I
static float64_t hessian_inverse[MPC_CONTROL_STEPS][MPC_CONTROL_STEPS];
static float64_t gain_double[MPC_CONTROL_STEPS][MPC_PREDICTION_STEPS];		// K

//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the fields of a double precision matrix instance.
 * @details CMSIS-DSP has arm_mat_init_f32 but no arm_mat_init_f64.
 * @param  matrix   instance to set
 * @param  rows     number of rows
 * @param  columns  number of columns
 * @param  data     row major data, rows * columns values
 */
static void matrix_init_f64(arm_matrix_instance_f64* matrix, uint16_t rows, uint16_t columns,
							float64_t* data)
{
	matrix->numRows = rows;
	matrix->numCols = columns;
	matrix->pData = data;
}

//=========================================================================================
// setup
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Binds the controller to its sensor and drive, default weights and limits.
 * @details Builds the gain matrices for the default parameters so the object is consistent;
 *         configure() with identified parameters replaces them. The drive is not touched.
 * @param  sensor  position feedback (DigitalReadOut or SimulatedAxis)
 * @param  drive   motor output (Full_Bridge or SimulatedAxis)
 */
AxisMpc::AxisMpc(PositionSensor& sensor, AxisDrive& drive)
	: sensor(sensor), drive(drive)
{
	arm_mat_init_f32(&free_matrix, MPC_PREDICTION_STEPS, AXIS_STATES, &free_response[0][0]);
	arm_mat_init_f32(&gain_matrix, MPC_CONTROL_STEPS, MPC_PREDICTION_STEPS, &control_gain[0][0]);

	position_weight = MPC_DEFAULT_POSITION_WEIGHT;
	rate_weight = MPC_DEFAULT_RATE_WEIGHT;
	max_duty = MPC_DEFAULT_MAX_DUTY;
	park_tolerance = MPC_DEFAULT_PARK_TOLERANCE;
	park_release = MPC_DEFAULT_PARK_RELEASE;
	previous_input = 0.0f;
	applied_duty = 0.0f;
	last_frame = 0;
	running = false;
	parked = true;
	dro_lost = false;
	arm_fill_f32(0.0f, predicted_position, MPC_PREDICTION_STEPS);
	arm_fill_f32(0.0f, predicted_speed, MPC_PREDICTION_STEPS);
	arm_fill_f32(0.0f, predicted_acceleration, MPC_PREDICTION_STEPS);

	AxisParameters defaults;
	axis_parameters_default(&defaults);
	configure(&defaults);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Takes new axis parameters: discretises the model and rebuilds the gain matrices.
 * @param  axis_parameters  identified parameters (AxisIdentification::getResult())
 * @note   ~370000 CPU cycles (~2 ms, double precision gain calculation): call while
 *         stopped, not from an interrupt.
 */
void AxisMpc::configure(const AxisParameters* axis_parameters){
	parameters = *axis_parameters;
	model.discretize(&parameters, AXIS_CONTROL_PERIOD_S);
	buildGains();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the cost weights and rebuilds the gain matrix.
 * @details J = q * sum (x - r)^2 + rho * sum du^2. A larger rho / q ratio gives calmer,
 *         slower corrections, a smaller one faster and more nervous ones.
 * @param  position  q, weight of the position error, per mm^2
 * @param  rate      rho, weight of the duty changes, per duty^2
 */
void AxisMpc::setWeights(float position, float rate){
	position_weight = position;
	rate_weight = rate;
	buildGains();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Output limit and parking window.
 * @param  duty_limit  largest duty magnitude, 0 ... 1
 * @param  tolerance   parking: position error below this (mm) with a still reference
 * @param  release     parked axis restarts above this error (mm); both values must be
 *                     larger than the DRO resolution (0.01 mm), release > tolerance
 */
void AxisMpc::setLimits(float duty_limit, float tolerance, float release){
	max_duty = duty_limit;
	park_tolerance = tolerance;
	park_release = release;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Builds the prediction matrices and the gain matrix of the MPC.
 * @details Fx[i]      = C A^(i+1): position i+1 periods ahead caused by the state
 *         impulse[m] = C A^m B:   position m+1 periods after an input of one period
 *         Gx[i][j]   position i+1 periods ahead caused by input slot j (the last of the
 *                    MPC_CONTROL_STEPS slots is held until the end of the horizon)
 *         M[i][c]    position caused by input change c = sum of Gx[i][j] for j >= c
 *         g1[i]      = M[i][0]: position caused by holding the previous input
 *         K          = (M'M + (rho/q) I)^-1 M'   (unconstrained optimum, Nc x Np)
 *         M'M + (rho/q) I has a condition number of ~1e7, so K is calculated in double
 *         precision (arm_mat_*_f64) and stored as float for the control loop.
 *         If the weights make the problem unsolvable, K stays 0 (no control).
 * @note   Uses static scratch matrices: not reentrant, only one axis at a time.
 */
void AxisMpc::buildGains(){
	float power[2][AXIS_STATES][AXIS_STATES];		// A^i, ping-pong buffers
	arm_matrix_instance_f32 power_matrix[2];
	arm_mat_init_f32(&power_matrix[0], AXIS_STATES, AXIS_STATES, &power[0][0][0]);
	arm_mat_init_f32(&power_matrix[1], AXIS_STATES, AXIS_STATES, &power[1][0][0]);
	uint8_t current = 0;

	// A^0 = I
	arm_fill_f32(0.0f, &power[current][0][0], AXIS_STATES * AXIS_STATES);
	for (uint8_t i = 0; i < AXIS_STATES; i++)
		power[current][i][i] = 1.0f;

	// impulse[0] = C B, then per step A^(i+1) = A A^i, Fx[i] = C A^(i+1), impulse[i+1] = Fx[i] B
	float impulse[MPC_PREDICTION_STEPS];
	arm_dot_prod_f32(model.output, model.input, AXIS_STATES, &impulse[0]);
	for (uint8_t i = 0; i < MPC_PREDICTION_STEPS; i++){
		uint8_t next = 1 - current;
		arm_mat_mult_f32(&model.transition_matrix, &power_matrix[current], &power_matrix[next]);
		current = next;

		arm_matrix_instance_f32 free_row;
		arm_mat_init_f32(&free_row, MPC_OUTPUTS, AXIS_STATES, free_response[i]);
		arm_mat_mult_f32(&model.output_matrix, &power_matrix[current], &free_row);
		if (i + 1 < MPC_PREDICTION_STEPS)
			arm_dot_prod_f32(free_response[i], model.input, AXIS_STATES, &impulse[i + 1]);
	}

	// Gx: input of period j acts on all later positions, slots after the last are held
	arm_fill_f32(0.0f, &input_response[0][0], MPC_PREDICTION_STEPS * MPC_CONTROL_STEPS);
	for (uint8_t i = 0; i < MPC_PREDICTION_STEPS; i++){
		for (uint8_t period = 0; period <= i; period++){
			uint8_t slot = period;
			if (slot > MPC_CONTROL_STEPS - 1)
				slot = MPC_CONTROL_STEPS - 1;
			input_response[i][slot] += impulse[i - period];
		}
	}

	// M[i][c] = sum over slots >= c,  g1 = Gx * [1 1 ... 1] = M[i][0]
	for (uint8_t i = 0; i < MPC_PREDICTION_STEPS; i++){
		float64_t running_sum = 0.0;
		for (int8_t slot = MPC_CONTROL_STEPS - 1; slot >= 0; slot--){
			running_sum += input_response[i][slot];
			change_response[i][slot] = running_sum;
		}
		hold_response[i] = (float)running_sum;
	}

	// no control rather than a wrong one if the weights make the problem unsolvable
	arm_fill_f32(0.0f, &control_gain[0][0], MPC_CONTROL_STEPS * MPC_PREDICTION_STEPS);
	if (position_weight <= 0.0f)
		return;

	// K = (q M'M + rho I)^-1 q M' = (M'M + (rho/q) I)^-1 M'
	arm_matrix_instance_f64 change_matrix;
	arm_matrix_instance_f64 transposed_matrix;
	arm_matrix_instance_f64 hessian_matrix;
	arm_matrix_instance_f64 inverse_matrix;
	arm_matrix_instance_f64 gain_double_matrix;
	matrix_init_f64(&change_matrix, MPC_PREDICTION_STEPS, MPC_CONTROL_STEPS, &change_response[0][0]);
	matrix_init_f64(&transposed_matrix, MPC_CONTROL_STEPS, MPC_PREDICTION_STEPS, &change_transposed[0][0]);
	matrix_init_f64(&hessian_matrix, MPC_CONTROL_STEPS, MPC_CONTROL_STEPS, &hessian[0][0]);
	matrix_init_f64(&inverse_matrix, MPC_CONTROL_STEPS, MPC_CONTROL_STEPS, &hessian_inverse[0][0]);
	matrix_init_f64(&gain_double_matrix, MPC_CONTROL_STEPS, MPC_PREDICTION_STEPS, &gain_double[0][0]);

	arm_mat_trans_f64(&change_matrix, &transposed_matrix);						// M'
	arm_mat_mult_f64(&transposed_matrix, &change_matrix, &hessian_matrix);		// M'M
	float64_t regularisation = (float64_t)rate_weight / (float64_t)position_weight;
	for (uint8_t i = 0; i < MPC_CONTROL_STEPS; i++)
		hessian[i][i] += regularisation;										// + (rho/q) I

	// the inverse overwrites hessian
	if (arm_mat_inverse_f64(&hessian_matrix, &inverse_matrix) != ARM_MATH_SUCCESS)
		return;
	arm_mat_mult_f64(&inverse_matrix, &transposed_matrix, &gain_double_matrix);	// H^-1 M'

	// the control loop works in single precision
	for (uint8_t slot = 0; slot < MPC_CONTROL_STEPS; slot++){
		for (uint8_t i = 0; i < MPC_PREDICTION_STEPS; i++)
			control_gain[slot][i] = (float)gain_double[slot][i];
	}
}

//=========================================================================================
// control
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Starts the control at the current position.
 * @details The observer starts at the sensor position at rest, the previous input is 0,
 *         the axis is parked until the reference moves; the drive is enabled with duty 0.
 */
void AxisMpc::start(){
	DroSample sample;
	sensor.getSample(&sample);
	observer.reset((float)sample.position_nm / MPC_NM_PER_MM);
	last_frame = sample.frame;
	previous_input = 0.0f;
	applied_duty = 0.0f;
	parked = true;
	dro_lost = false;
	drive.setDuty(0.0f);
	drive.enable(true);
	running = true;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Stops the control: duty 0, drive disabled (motor terminals floating).
 */
void AxisMpc::stop(){
	running = false;
	applied_duty = 0.0f;
	drive.setDuty(0.0f);
	drive.enable(false);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  One control period: observer, optimisation, friction compensation, output.
 * @details 1. new DRO frame -> observer correction
 *         2. e = r - (Fx z + g1 u_prev): reference minus the prediction without change
 *         3. du = K e, the first change is applied: u = u_prev + du[0]
 *         4. parked (reference still and error within the parking window): duty 0, the
 *            self locking screw holds the slide
 *         5. otherwise friction compensation: duty = u K_mean / K_dir + coulomb_dir sign(u),
 *            limited to max_duty; u is recalculated from the limited duty (no wind up)
 *         6. drive output, predictions over the horizon, observer time update
 *         Without sensor data the output is 0 and isDroLost() is true.
 * @param  reference  target positions in mm for the next MPC_PREDICTION_STEPS periods,
 *                    reference[0] = end of this period
 * @return applied duty -1 ... +1 (including the motor polarity)
 * @note   Call every AXIS_CONTROL_PERIOD_S from the main loop (~0.14 ms in Debug).
 */
float AxisMpc::update(const float* reference){
	if (!running)
		return 0.0f;

	// without position feedback the axis must not move
	if (!sensor.isConnected()){
		dro_lost = true;
		applied_duty = 0.0f;
		drive.setDuty(0.0f);
		return 0.0f;
	}
	dro_lost = false;

	DroSample sample;
	if (sensor.getSample(&sample) && sample.frame != last_frame){
		last_frame = sample.frame;
		observer.correct((float)sample.position_nm / MPC_NM_PER_MM);
	}

	float state[AXIS_STATES];
	arm_copy_f32(observer.getState(), state, AXIS_STATES);

	// e = r - (Fx z + g1 u_prev): reference minus the prediction without input change
	float free_prediction[MPC_PREDICTION_STEPS];
	float held_input[MPC_PREDICTION_STEPS];
	float error[MPC_PREDICTION_STEPS];
	arm_mat_vec_mult_f32(&free_matrix, state, free_prediction);
	arm_scale_f32(hold_response, previous_input, held_input, MPC_PREDICTION_STEPS);
	arm_add_f32(free_prediction, held_input, free_prediction, MPC_PREDICTION_STEPS);
	arm_sub_f32(reference, free_prediction, error, MPC_PREDICTION_STEPS);

	// du = K e
	float input_change[MPC_CONTROL_STEPS];
	arm_mat_vec_mult_f32(&gain_matrix, error, input_change);
	float input_value = previous_input + input_change[0];

	// parking with hysteresis: reference standing still over the horizon
	float reference_travel = fabsf(reference[MPC_PREDICTION_STEPS - 1] - reference[0]);
	float position_error = fabsf(reference[0] - state[AXIS_STATE_POSITION]);
	bool standing = reference_travel < park_tolerance;
	if (standing && (position_error < park_tolerance || (parked && position_error < park_release))){
		parked = true;
		applied_duty = 0.0f;
		input_value = -state[AXIS_STATE_DISTURBANCE];		// model: no drive force
		observer.holdStill();
	}
	else {
		parked = false;
		// friction compensation and direction dependent gain
		float sign = 1.0f;
		float gain = parameters.gain_positive;
		float coulomb = parameters.coulomb_positive;
		if (input_value < 0.0f){
			sign = -1.0f;
			gain = parameters.gain_negative;
			coulomb = parameters.coulomb_negative;
		}
		float duty = input_value * model.gain / gain + coulomb * sign;
		if (duty > max_duty)
			duty = max_duty;
		if (duty < -max_duty)
			duty = -max_duty;
		// model input that the limited duty really gives (no wind up)
		input_value = (duty - coulomb * sign) * gain / model.gain;
		applied_duty = duty * (float)parameters.direction;
	}
	drive.setDuty(applied_duty);

	predict(state, input_value, input_change);
	observer.predict(&model, input_value);
	previous_input = input_value;
	return applied_duty;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Predicted position, speed and acceleration over the horizon.
 * @details Simulates the model from the current state with the planned inputs: the applied
 *         input, then the optimised changes du[1] ... du[Nc-1], then held.
 * @param  state         state estimate at the start of the period
 * @param  first_input   model input applied in this period
 * @param  input_change  optimised input changes du[0 ... Nc-1]
 */
void AxisMpc::predict(const float* state, float first_input, const float* input_change){
	float current[AXIS_STATES];
	float next[AXIS_STATES];
	arm_copy_f32(state, current, AXIS_STATES);

	float input_value = first_input;
	for (uint8_t i = 0; i < MPC_PREDICTION_STEPS; i++){
		if (i > 0 && i < MPC_CONTROL_STEPS)
			input_value += input_change[i];
		predicted_acceleration[i] = model.acceleration(current, input_value);
		model.step(current, input_value, next);
		arm_copy_f32(next, current, AXIS_STATES);
		predicted_position[i] = current[AXIS_STATE_POSITION];
		predicted_speed[i] = current[AXIS_STATE_SPEED];
	}
}

//=========================================================================================
// results
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Control state.
 * @return true between start() and stop()
 */
bool AxisMpc::isRunning(){
	return running;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Parking state.
 * @return true while the axis stands at the target with duty 0
 */
bool AxisMpc::isParked(){
	return parked;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sensor state of the last update().
 * @return true if no sensor data arrived (output forced to 0)
 */
bool AxisMpc::isDroLost(){
	return dro_lost;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Duty applied by the last update().
 * @return -1 ... +1, including the motor polarity
 */
float AxisMpc::getDuty(){
	return applied_duty;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Position estimated by the observer (between the DRO frames: model prediction).
 * @return mm
 */
float AxisMpc::getPositionEstimate(){
	return observer.getPosition();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Speed estimated by the observer.
 * @return mm/s
 */
float AxisMpc::getSpeedEstimate(){
	return observer.getSpeed();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Acceleration from the model with the current state and the applied input.
 * @return mm/s^2
 */
float AxisMpc::getAccelerationEstimate(){
	return model.acceleration(observer.getState(), previous_input);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Disturbance estimated by the observer: friction / load mismatch of the model.
 * @return duty
 */
float AxisMpc::getDisturbance(){
	return observer.getDisturbance();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Uncertainty of an observer state estimate (standard deviation).
 * @param  state  AXIS_STATE_POSITION, _SPEED or _DISTURBANCE
 * @return mm, mm/s or duty
 */
float AxisMpc::getStateDeviation(uint8_t state){
	return observer.getDeviation(state);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Predicted position of the last update().
 * @param  step  0 = end of the current period ... MPC_PREDICTION_STEPS - 1 (limited)
 * @return mm
 */
float AxisMpc::getPredictedPosition(uint8_t step){
	if (step >= MPC_PREDICTION_STEPS)
		step = MPC_PREDICTION_STEPS - 1;
	return predicted_position[step];
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Predicted speed of the last update().
 * @param  step  0 = end of the current period ... MPC_PREDICTION_STEPS - 1 (limited)
 * @return mm/s
 */
float AxisMpc::getPredictedSpeed(uint8_t step){
	if (step >= MPC_PREDICTION_STEPS)
		step = MPC_PREDICTION_STEPS - 1;
	return predicted_speed[step];
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Predicted acceleration of the last update().
 * @param  step  0 = start of the current period ... MPC_PREDICTION_STEPS - 1 (limited)
 * @return mm/s^2
 */
float AxisMpc::getPredictedAcceleration(uint8_t step){
	if (step >= MPC_PREDICTION_STEPS)
		step = MPC_PREDICTION_STEPS - 1;
	return predicted_acceleration[step];
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Parameters of the last configure().
 * @return pointer to the stored copy
 */
const AxisParameters* AxisMpc::getParameters(){
	return &parameters;
}
