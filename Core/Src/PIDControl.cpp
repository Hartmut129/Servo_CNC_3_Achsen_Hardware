/*
 * PIDControl.cpp
 *
 *  Created on: Dec 26, 2021
 *      Author: Hartmut
 */

#include <PIDControl.hpp>

//-----------------------------------------------------------------------------------------
/**
 * @brief  Controller from an init structure.
 * @details Takes Kp, Ki, Kd and the cycle time and calculates the coefficients. The limits,
 *         the windup value and the signedness of the structure are not used yet.
 * @param  initstruct  gains and cycle time
 */
PID_Control::PID_Control(PID_InitStruct_Typedef *initstruct){

#ifdef USE_FULL_ASSERT

#endif

	Ki = initstruct->Ki;
	Kp = initstruct->Kp;
	Kd = initstruct->Kd;

	Ts = initstruct->cycletime;
	ParameterUpdate();



}

//-----------------------------------------------------------------------------------------
/**
 * @brief  Controller from the gains.
 * @param  proportional_gain          Kp
 * @param  integral_gain              Ki (= Kp / Tn)
 * @param  deriviative_gain           Kd (= Kp * Tv)
 * @param  calculation_interval_time  cycle time Ts in s, Update() must be called with it
 */
PID_Control::PID_Control(double proportional_gain =1, double integral_gain = 1, double deriviative_gain = 1, float calculation_interval_time = 0.001)
{
	// TODO Auto-generated constructor stub
#ifdef USE_FULL_ASSERT

#endif

	Ki = integral_gain;
	Kp = proportional_gain;
	Kd = deriviative_gain;

	Ts = calculation_interval_time;
	ParameterUpdate();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Nothing to release.
 */
PID_Control::~PID_Control() {
	// TODO Auto-generated destructor stub
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  One controller cycle.
 * @details e = r - y, u = -ku1 u(k-1) - ku2 u(k-2) + ke0 e + ke1 e(k-1) + ke2 e(k-2),
 *         limited to UMIN ... UMAX.
 * @return controller output
 * @note   r and y have no setters yet, UMIN / UMAX are not initialised.
 */
uint16_t PID_Control::Update(void){

	e2 = e1;
	e1 = e0;
	u2 = u1;
	u1 = u0; // update variables
	//y = read();
	// read    plant output
	e0 = r - y; // compute error

	u0 = -ku1 * u1 - ku2 * u2 + ke0 * e0 + ke1 * e1 +  ke2 * e2; // filtered PID equation
	if (u0 > UMAX) u0 = UMAX;  // limit to DAC or PWM range
	if (u0 < UMIN) u0 = UMIN;
	return((int16_t)u0);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Coefficients of the difference equation from Kp, Ki, Kd, Ts and N.
 * @details PID with first order filtered derivative (filter factor N), discretised with the
 *         backward difference:
 *             a0 = 1 + N Ts,  a1 = -(2 + N Ts),  a2 = 1
 *             b0 = Kp (1 + N Ts) + Ki Ts (1 + N Ts) + Kd N
 *             b1 = -(Kp (2 + N Ts) + Ki Ts + 2 Kd N),  b2 = Kp + Kd N
 *             ku1 = a1/a0, ku2 = a2/a0, ke0..2 = b0..2/a0
 * @note   Must be called again after any parameter change.
 */
void PID_Control::ParameterUpdate(void){
//                    -- the following coefficients must be recomputed if
//                    --- any parameter is changed by user

	a0 = (1+N*Ts);
	a1 = -(2 + N*Ts);
	a2 = 1;
	b0 = Kp*(1+N*Ts) + Ki*Ts*(1+N*Ts) + Kd*N;
	b1 = -(Kp*(2+N*Ts) + Ki*Ts + 2*Kd*N);
	b2 = Kp + Kd*N;
	ku1 = a1/a0;
	ku2 = a2/a0;
	ke0 = b0/a0;
	ke1 = b1/a0;
	ke2 = b2/a0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Placeholder for an automatic tuning (Ziegler-Nichols / T-sum), empty.
 */
void PID_Control::AutoTune(void){
	// Ziegler Nichols PID parameter table
	/*
	 *
	 */

	// T Sum PID parameter table
	/*
	 *
	 */

}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Re-initialises a PWM channel with a new period and pulse.
 * @details Stops the channel, sets the period, configures PWM mode 1 and starts it again.
 * @param  timer    timer handle (passed by value: the HAL state is changed on a copy)
 * @param  channel  TIM_CHANNEL_x
 * @param  period   auto reload value
 * @param  pulse    compare value
 */
void PID_Control::setPWM(TIM_HandleTypeDef timer, uint32_t channel, uint16_t period, uint16_t pulse)
{
HAL_TIM_PWM_Stop(&timer, channel); // stop generation of pwm
TIM_OC_InitTypeDef sConfigOC;
timer.Init.Period = period; // set the period duration
HAL_TIM_PWM_Init(&timer); // reinititialise with new period value
sConfigOC.OCMode = TIM_OCMODE_PWM1;
sConfigOC.Pulse = pulse; // set the pulse duration
sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
HAL_TIM_PWM_ConfigChannel(&timer, &sConfigOC, channel);
HAL_TIM_PWM_Start(&timer, channel); // start pwm generation
}
//------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------
