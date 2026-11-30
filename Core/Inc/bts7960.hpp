/*
 * bts7960.hpp
 *
 *  Created on: 11.02.2022
 *      Author: Hartmut
 *
 *  BTS7960 half bridges, two of them form the H bridge of a DC motor
 *
 *  motor  half bridge  pin   timer      IS (current sense)  enable (common)
 *  M1     right Q1     PC6   TIM8 CH1   PC0 SenseM1_1       PC10 Enable_M1
 *         left  Q2     PC7   TIM8 CH2   PC1 SenseM1_2
 *  M2     right Q3     PC8   TIM8 CH3   PC2 SenseM2_1       PC11 Enable_M2
 *         left  Q4     PC9   TIM8 CH4   PC3 SenseM2_2
 *  M3     right Q5     PA8   TIM1 CH1   PC4 SenseM3_1       PC12 Enable_M3
 *         left  Q6     PA9   TIM1 CH2   PC5 SenseM3_2
 *
 *  PWM (BTS7960::initTimers(), as in the 3 phase project): center aligned 20 kHz,
 *  TIM1 master, TIM8 started by TIM1 TRGO so both run in phase, both clocked with
 *  180 MHz (APB2) -> ARR 4500 for all six channels. TIM8 is set up here (not in CubeMX),
 *  PC6 ... PC9 are switched from TIM3 (CubeMX) to TIM8; TIM3 is stopped.
 *  Pulses shorter than BTS7960_MIN_PULSE_NS (edge time of the BTS7960) are not output:
 *  below -> 0 %, above 100 % - min -> 100 % (static, no switching).
 *
 *  Full_Bridge: positive duty = left half bridge PWM, right half bridge low (current
 *  left -> right through the motor), negative duty the other way round; the low half
 *  bridge and the PWM off time recirculate through the low sides (slow decay)
 */

#ifndef INC_BTS7960_HPP_
#define INC_BTS7960_HPP_

#include "main.h"
#include "axis_drive.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define BTS7960_PWM_HZ			20000u		// inaudible, ~50 us period
#define BTS7960_MIN_PULSE_NS	2000u		// ~2 edge times of the BTS7960 (R_SR = 0)
#define BTS7960_PWM_FULL_SCALE	65535u		// WritePwm(): 65535 = 100 %

extern TIM_HandleTypeDef htim8;

typedef struct {
	GPIO_TypeDef *PORT;
	uint32_t PIN;
} IO_Pins;

typedef struct{
	IO_Pins PWM;
	IO_Pins I_Sense;
	IO_Pins Enable;
	uint16_t R_Shunt;			// IS resistor in Ohm
	uint16_t *adc_result;
	uint8_t adc_result_offset;
	TIM_HandleTypeDef *timer;
	uint32_t tchannel;
	float v_ref;
} BTS7960_Init_Typedef;

/**
 * @brief  One BTS7960 half bridge: PWM channel, enable pin, current sense pin.
 * @details setDuty() / WritePwm() set the PWM duty of the half bridge (high side on time),
 *         Enable() / Disable() switch the enable (INH) pin. The PWM timers of all six half
 *         bridges are set up once by the static initTimers().
 *         CurrentSense() is a placeholder (returns 0), the synchronous current measurement
 *         is in current_sense.hpp.
 */
class BTS7960{
public:
	BTS7960(const BTS7960_Init_Typedef *init);
	uint8_t Disable();
	uint8_t Enable();
	uint8_t WritePwm(uint16_t value);	// 0 ... 65535 = 0 ... 100 % duty
	void setDuty(float duty);			// 0 ... 1
	float CurrentSense();

	static void initTimers();			// TIM1 + TIM8 PWM for all six half bridges

private:
	uint32_t r_shunt;
	float v_ref;
	IO_Pins enable;
	IO_Pins sense;
	IO_Pins pwm;
	TIM_HandleTypeDef *timer;
	uint32_t tchannel;
	uint16_t *adc_result;
	uint8_t adc_result_offset;

	static void setupTimer(TIM_HandleTypeDef* htim, uint32_t timer_clock,
						   const uint32_t* channels, uint8_t count);
};
//#######################################################################

/**
 * @brief  H bridge of one DC motor from two BTS7960 half bridges (left and right).
 * @details One side gets the PWM, the other side is held low: WritePwmLeft() / positive
 *         duty drives the current left -> right, WritePwmRight() / negative duty the other
 *         way. As AxisDrive it is the motor output of AxisMpc and AxisIdentification.
 *         With common_enable both half bridges share one enable pin.
 */
class Full_Bridge : public AxisDrive
{
public:
	Full_Bridge(const BTS7960_Init_Typedef *left, const BTS7960_Init_Typedef *right);
	Full_Bridge(const BTS7960_Init_Typedef *left, const BTS7960_Init_Typedef *right,
				uint8_t common_enable);
	uint8_t WritePwmLeft(uint16_t value);	// left PWM, right low
	uint8_t WritePwmRight(uint16_t value);	// right PWM, left low
	uint8_t Enable();
	uint8_t Disable();

	void setDuty(float duty) override;		// AxisDrive: -1 ... +1, + = left PWM
	void enable(bool on) override;

private:
	BTS7960 left_h;
	BTS7960 right_h;
	bool common_enable;						// both use the same enable pin
};



#ifdef __cplusplus
}
#endif

#endif /* INC_BTS7960_HPP_ */
