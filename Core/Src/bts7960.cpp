/*
 * bts7960.cpp
 *
 *  Created on: 11.02.2022
 *      Author: Hartmut
 */

#include "bts7960.hpp"
#include "tim.h"

#define NS_PER_SECOND			1000000000ull
#define CENTER_ALIGNED_FACTOR	2u			// one period = counting up and down

TIM_HandleTypeDef htim8;		// M1, M2: set up here (not by CubeMX)

//################################################################################################
// timers
//################################################################################################

//-----------------------------------------------------------------------------------------
/**
 * @brief  Reconfigures a timer for center aligned PWM at BTS7960_PWM_HZ.
 * @details ARR = timer_clock / (2 * BTS7960_PWM_HZ) (counting up and down is one period),
 *         PWM mode 1 (output high while CNT < CCR, duty = CCR / ARR), preloaded compare
 *         values, all channels start at 0 %.
 * @param  htim         timer handle (TIM1 or TIM8)
 * @param  timer_clock  timer input clock in Hz
 * @param  channels     timer channels to configure
 * @param  count        number of channels
 */
void BTS7960::setupTimer(TIM_HandleTypeDef* htim, uint32_t timer_clock,
						 const uint32_t* channels, uint8_t count){
	TIM_OC_InitTypeDef oc = {0};

	// center aligned: one PWM period = counting up and down = 2 * ARR clocks
	htim->Init.Prescaler = 0;
	htim->Init.CounterMode = TIM_COUNTERMODE_CENTERALIGNED1;
	htim->Init.Period = timer_clock / (CENTER_ALIGNED_FACTOR * BTS7960_PWM_HZ);
	htim->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim->Init.RepetitionCounter = 0;
	htim->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
	if (HAL_TIM_PWM_Init(htim) != HAL_OK)
		Error_Handler();

	oc.OCMode = TIM_OCMODE_PWM1;			// high while CNT < CCR -> duty = CCR / ARR
	oc.Pulse = 0;
	oc.OCPolarity = TIM_OCPOLARITY_HIGH;
	oc.OCNPolarity = TIM_OCNPOLARITY_HIGH;
	oc.OCFastMode = TIM_OCFAST_DISABLE;
	oc.OCIdleState = TIM_OCIDLESTATE_RESET;
	oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;
	for (uint8_t i = 0; i < count; i++){
		if (HAL_TIM_PWM_ConfigChannel(htim, &oc, channels[i]) != HAL_OK)	// also CCR preload
			Error_Handler();
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets up the PWM of all six half bridges: TIM8 (M1, M2) and TIM1 (M3).
 * @details Stops TIM3 (CubeMX), switches PC6 ... PC9 to TIM8 (AF3), configures both timers
 *         center aligned at 20 kHz and synchronises them: TIM1 is master, TIM8 starts with
 *         the TIM1 counter enable (trigger mode, ITR0). All outputs start at 0 %, the
 *         enable pins stay low (MX_GPIO_Init()), the motors are switched on with
 *         Full_Bridge::enable().
 * @note   Call once after the CubeMX MX_TIMx_Init() functions.
 */
void BTS7960::initTimers(){
	static const uint32_t tim8_channels[] = { TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4 };
	static const uint32_t tim1_channels[] = { TIM_CHANNEL_1, TIM_CHANNEL_2 };
	const uint8_t tim8_count = sizeof(tim8_channels) / sizeof(tim8_channels[0]);
	const uint8_t tim1_count = sizeof(tim1_channels) / sizeof(tim1_channels[0]);
	TIM_MasterConfigTypeDef master = {0};
	TIM_SlaveConfigTypeDef slave = {0};
	GPIO_InitTypeDef gpio = {0};

	// timer clock = 2 x PCLK2 when the APB2 prescaler is > 1, TIM1 and TIM8 are on APB2
	uint32_t timer_clock = HAL_RCC_GetPCLK2Freq();
	if ((RCC->CFGR & RCC_CFGR_PPRE2) != RCC_CFGR_PPRE2_DIV1)
		timer_clock *= CENTER_ALIGNED_FACTOR;

	for (uint8_t i = 0; i < tim1_count; i++)
		HAL_TIM_PWM_Stop(&htim1, tim1_channels[i]);

	// TIM3 no longer drives PC6 ... PC9: stop it and switch off its clock
	if (htim3.State != HAL_TIM_STATE_RESET)
		HAL_TIM_PWM_DeInit(&htim3);

	// TIM8: clock and pins PC6 ... PC9 as TIM8_CH1 ... CH4 (AF3 instead of TIM3 AF2)
	__HAL_RCC_TIM8_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();
	gpio.Pin = InR_M1_Pin | InL_M1_Pin | InR_M2_Pin | InL_M2_Pin;
	gpio.Mode = GPIO_MODE_AF_PP;
	gpio.Pull = GPIO_NOPULL;
	gpio.Speed = GPIO_SPEED_FREQ_LOW;
	gpio.Alternate = GPIO_AF3_TIM8;
	HAL_GPIO_Init(InR_M1_GPIO_Port, &gpio);
	htim8.Instance = TIM8;

	setupTimer(&htim1, timer_clock, tim1_channels, tim1_count);
	setupTimer(&htim8, timer_clock, tim8_channels, tim8_count);

	// TIM1 master: counter enable is the trigger output, TIM8 (ITR0 = TIM1) starts with it
	master.MasterOutputTrigger = TIM_TRGO_ENABLE;
	master.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &master) != HAL_OK)
		Error_Handler();
	slave.SlaveMode = TIM_SLAVEMODE_TRIGGER;
	slave.InputTrigger = TIM_TS_ITR0;
	if (HAL_TIM_SlaveConfigSynchro(&htim8, &slave) != HAL_OK)
		Error_Handler();

	__HAL_TIM_SET_COUNTER(&htim1, 0);
	__HAL_TIM_SET_COUNTER(&htim8, 0);

	// slave channels first (counter waits for the trigger), the first TIM1 channel starts both
	for (uint8_t i = 0; i < tim8_count; i++)
		HAL_TIM_PWM_Start(&htim8, tim8_channels[i]);
	for (uint8_t i = 0; i < tim1_count; i++)
		HAL_TIM_PWM_Start(&htim1, tim1_channels[i]);
}

//################################################################################################
// half bridge
//################################################################################################

//-----------------------------------------------------------------------------------------
/**
 * @brief  Stores the configuration of one half bridge, no hardware access.
 * @param  init  PWM / IS / enable pins, IS resistor, ADC result, timer and channel
 */
BTS7960::BTS7960(const BTS7960_Init_Typedef *init){
	pwm = init->PWM;
	enable = init->Enable;
	sense = init->I_Sense;
	r_shunt = init->R_Shunt;
	v_ref = init->v_ref;
	adc_result = init->adc_result;
	adc_result_offset = init->adc_result_offset;
	timer = init->timer;
	tchannel = init->tchannel;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the enable (INH) pin: low IN -> low side on, high IN -> high side on.
 * @return HAL_OK
 * @note   No delay: also called from the control loop.
 */
uint8_t BTS7960::Enable(){
	HAL_GPIO_WritePin(enable.PORT, enable.PIN, GPIO_PIN_SET);
	return HAL_OK;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Clears the enable (INH) pin: high and low side off, output floating.
 * @return HAL_OK
 */
uint8_t BTS7960::Disable(){
	HAL_GPIO_WritePin(enable.PORT, enable.PIN, GPIO_PIN_RESET);
	return HAL_OK;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the PWM duty of the half bridge.
 * @details compare = duty * ARR. Pulses shorter than BTS7960_MIN_PULSE_NS (the BTS7960
 *         edges take ~1 us each) are not output: a duty with a shorter high time becomes
 *         0 %, one with a shorter low time 100 % (compare above ARR: always high).
 * @param  duty  0 ... 1, values outside are limited
 */
void BTS7960::setDuty(float duty){
	uint32_t period = __HAL_TIM_GET_AUTORELOAD(timer);
	// shortest pulse in compare steps: pulse = 2 * CCR / f_timer (counting up and down)
	uint32_t timer_clock = period * CENTER_ALIGNED_FACTOR * BTS7960_PWM_HZ;
	uint32_t min_compare = (uint32_t)((uint64_t)BTS7960_MIN_PULSE_NS * timer_clock
									  / CENTER_ALIGNED_FACTOR / NS_PER_SECOND);

	uint32_t compare;
	if (duty <= 0.0f)
		compare = 0;
	else if (duty >= 1.0f)
		compare = period + 1;			// above ARR: always high
	else
		compare = (uint32_t)(duty * (float)period);

	// too short high or low time: the BTS7960 can not follow, output 0 or 100 %
	if (compare < min_compare)
		compare = 0;
	else if (compare + min_compare > period)
		compare = period + 1;

	__HAL_TIM_SET_COMPARE(timer, tchannel, compare);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the PWM duty as 16 bit value (calls setDuty()).
 * @param  value  0 ... 65535 for 0 ... 100 %
 * @return HAL_OK
 */
uint8_t BTS7960::WritePwm(uint16_t value){
	setDuty((float)value / (float)BTS7960_PWM_FULL_SCALE);
	return HAL_OK;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Current of the half bridge (placeholder).
 * @details IS output 0 ... 4 mA -> 0 ... 35 A, 6 ... 7 mA fault condition. Not implemented
 *         yet, the synchronous sampling of all half bridges is in current_sense.hpp.
 * @return 0
 */
float BTS7960::CurrentSense(){
	return 0.0f;
}

//################################################################################################
// H bridge
//################################################################################################

//-----------------------------------------------------------------------------------------
/**
 * @brief  H bridge from two half bridges with separate enable pins.
 * @param  left   half bridge driven for positive duty
 * @param  right  half bridge driven for negative duty
 */
Full_Bridge::Full_Bridge(const BTS7960_Init_Typedef *left, const BTS7960_Init_Typedef *right)
	: left_h(left), right_h(right), common_enable(false)
{
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  H bridge from two half bridges.
 * @param  left           half bridge driven for positive duty
 * @param  right          half bridge driven for negative duty
 * @param  common_enable  != 0: both enable inputs are on one pin, it is switched once
 */
Full_Bridge::Full_Bridge(const BTS7960_Init_Typedef *left, const BTS7960_Init_Typedef *right,
						 uint8_t common_enable)
	: left_h(left), right_h(right), common_enable(common_enable != 0)
{
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Left half bridge PWM, right half bridge low: current left -> right.
 * @details The right side is set to 0 first, then the left side gets the PWM.
 * @param  value  0 ... 65535 for 0 ... 100 %
 * @return HAL_OK
 */
uint8_t Full_Bridge::WritePwmLeft(uint16_t value){
	right_h.WritePwm(0);		// first the other side low, then PWM
	left_h.WritePwm(value);
	return HAL_OK;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Right half bridge PWM, left half bridge low: current right -> left.
 * @param  value  0 ... 65535 for 0 ... 100 %
 * @return HAL_OK
 */
uint8_t Full_Bridge::WritePwmRight(uint16_t value){
	left_h.WritePwm(0);
	right_h.WritePwm(value);
	return HAL_OK;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Switches both half bridges on (one pin with common enable).
 * @return HAL_OK
 */
uint8_t Full_Bridge::Enable(){
	left_h.Enable();
	if (!common_enable)
		right_h.Enable();
	return HAL_OK;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Switches both half bridges off, motor terminals floating.
 * @return HAL_OK
 */
uint8_t Full_Bridge::Disable(){
	left_h.Disable();
	if (!common_enable)
		right_h.Disable();
	return HAL_OK;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  AxisDrive: signed duty of the motor.
 * @param  duty  -1 ... +1; + = left half bridge PWM, - = right half bridge PWM
 */
void Full_Bridge::setDuty(float duty){
	if (duty >= 0.0f){
		right_h.setDuty(0.0f);
		left_h.setDuty(duty);
	}
	else {
		left_h.setDuty(0.0f);
		right_h.setDuty(-duty);
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  AxisDrive: switches the motor output on / off.
 * @param  on  true: enable; false: duty 0, then disable
 */
void Full_Bridge::enable(bool on){
	if (on){
		Enable();
	}
	else {
		setDuty(0.0f);
		Disable();
	}
}
