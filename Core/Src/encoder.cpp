/*
 * encoder.cpp
 *
 *  Created on: Oct 22, 2026
 *      Author: Hartmut
 */

#include "encoder.hpp"
#include "main.h"

#define ENC_DEBOUNCE_SAMPLES	3		// 1 ms samples a new level must be stable
#define ENC_STEPS_PER_DETENT	4		// Gray code steps per detent (one full quadrature cycle)

// count direction for (previous state << 2 | new state), state = ChanA << 1 | ChanB
// up:   00 -> 10 -> 11 -> 01 -> 00  (ChanA rises while ChanB is low)
// down: 00 -> 01 -> 11 -> 10 -> 00
// no change and invalid jumps (both channels changed) count 0
static const int8_t quadrature_table[16] = {
	 0, -1, +1,  0,		// from 00
	+1,  0,  0, -1,		// from 01
	-1,  0,  0, +1,		// from 10
	 0, +1, -1,  0		// from 11
};

//-----------------------------------------------------------------------------------------
/**
 * @brief  Position 0, debounce state cleared, SW6 active low (external pull-up).
 * @details No hardware access; begin() starts the sampling.
 */
Roatry_Encoder::Roatry_Encoder() : button(SW6_GPIO_Port, SW6_Pin, GPIO_PIN_RESET){
	count = 0;
	last_count = 0;
	for (uint8_t i = 0; i < 2; i++){
		raw_level[i] = 0;
		stable_level[i] = 0;
		stable_samples[i] = 0;
	}
	state = 0;
	steps = 0;
	running = false;
	count_str[0] = '\0';
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Starts the polling of ChanA / ChanB.
 * @details Masks the ChanA EXTI line (CubeMX configures it as interrupt, the channels are
 *         polled instead) and takes the current levels as rest position.
 * @note   Call after MX_GPIO_Init(); tick() must then run every 1 ms.
 */
void Roatry_Encoder::begin(){
	EXTI->IMR &= ~ChanA_Pin;
	__HAL_GPIO_EXTI_CLEAR_IT(ChanA_Pin);

	raw_level[0] = stable_level[0] = HAL_GPIO_ReadPin(ChanA_GPIO_Port, ChanA_Pin) == GPIO_PIN_SET;
	raw_level[1] = stable_level[1] = HAL_GPIO_ReadPin(ChanB_GPIO_Port, ChanB_Pin) == GPIO_PIN_SET;
	state = (stable_level[0] << 1) | stable_level[1];
	steps = 0;
	running = true;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Samples and decodes ChanA / ChanB, call every 1 ms (SysTick).
 * @details Each channel takes a new level after it was read ENC_DEBOUNCE_SAMPLES times in a
 *         row. The quadrature table turns each change of the debounced Gray code into
 *         +1 / -1 step, ENC_STEPS_PER_DETENT steps are one detent (count +-1).
 */
void Roatry_Encoder::tick(){
	if (!running)
		return;

	uint8_t level[2];
	level[0] = (ChanA_GPIO_Port->IDR & ChanA_Pin) ? 1 : 0;
	level[1] = (ChanB_GPIO_Port->IDR & ChanB_Pin) ? 1 : 0;

	for (uint8_t i = 0; i < 2; i++){
		if (level[i] != raw_level[i]){
			raw_level[i] = level[i];		// bounce: start counting again
			stable_samples[i] = 0;
		}
		else if (level[i] != stable_level[i] && ++stable_samples[i] >= ENC_DEBOUNCE_SAMPLES - 1){
			stable_level[i] = level[i];
			stable_samples[i] = 0;
		}
	}

	uint8_t new_state = (stable_level[0] << 1) | stable_level[1];
	if (new_state == state)
		return;
	steps += quadrature_table[(state << 2) | new_state];
	state = new_state;

	if (steps >= ENC_STEPS_PER_DETENT){
		steps -= ENC_STEPS_PER_DETENT;
		count = count + 1;
	}
	else if (steps <= -ENC_STEPS_PER_DETENT){
		steps += ENC_STEPS_PER_DETENT;
		count = count - 1;
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Generates the click and long press events of SW6, call from the main loop.
 */
void Roatry_Encoder::service(){
	button.service();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Current position.
 * @return detents (32 bit read, atomic)
 */
int32_t Roatry_Encoder::getCount(){
	return count;	// 32 bit read is atomic on Cortex-M
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Current position as null terminated decimal string, e.g. "-42".
 * @return pointer to a buffer of the object, overwritten by the next call
 */
uint8_t* Roatry_Encoder::getCountString(){
	int32_t value = count;
	uint32_t magnitude = value < 0 ? 0u - (uint32_t)value : (uint32_t)value;	// also works for INT32_MIN
	uint8_t digits[10];
	uint8_t n = 0;
	uint8_t i = 0;

	do {
		digits[n++] = '0' + magnitude % 10;
		magnitude /= 10;
	} while (magnitude);

	if (value < 0)
		count_str[i++] = '-';
	while (n)
		count_str[i++] = digits[--n];
	count_str[i] = '\0';

	return count_str;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the position, e.g. 0 when entering a menu.
 * @details Count and the getDelta() reference are written with interrupts disabled, so
 *         tick() can not change the count in between.
 * @param  value  new position in detents
 */
void Roatry_Encoder::setCount(int32_t value){
	// tick() changes count in the SysTick interrupt (priority 0): block all interrupts
	// for these two writes, then restore the previous mask state
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	count = value;
	last_count = value;
	__set_PRIMASK(primask);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Detents since the last call, e.g. to move a menu cursor.
 * @return position change since the last call
 */
int32_t Roatry_Encoder::getDelta(){
	int32_t now = count;
	int32_t delta = now - last_count;
	last_count = now;
	return delta;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  State of SW6.
 * @return true while SW6 is held down
 */
bool Roatry_Encoder::isButtonDown(){
	return button.isDown();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Short press event of SW6, reported on release; cleared by this call.
 * @return true once per short press
 */
bool Roatry_Encoder::buttonPressed(){
	return button.pressed();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Long press event of SW6, reported while still held; cleared by this call.
 * @return true once per long press
 */
bool Roatry_Encoder::buttonLongPressed(){
	return button.longPressed();
}
