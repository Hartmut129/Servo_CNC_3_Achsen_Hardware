/*
 * digital_read_out.cpp
 *
 *  Created on: Jul 30, 2022
 *      Author: Hartmut
 */

#include "digital_read_out.hpp"

//---------------------timing-------------------------------------------------------
#define DRO_TIMER_TOP			0xFFFFFFFFu	// TIM5 auto reload: free running 32 bit
#define DRO_TICKS_PER_US		(DRO_TIMER_HZ / 1000000u)
#define DRO_NS_PER_TICK			(1000000000u / DRO_TIMER_HZ)
#define DRO_DEFAULT_PULSE_US	50u			// pulse length estimate before the first measurement
#define DRO_DEFAULT_IDLE_US		2000u		// idle time out before the first period measurement
#define DRO_IDLE_PERIODS		10u			// clock periods without a pulse that end a frame
#define DRO_IDLE_MIN_US			100u		// limits of the idle time out
#define DRO_IDLE_MAX_US			5000u
#define DRO_TIMEOUT_MS			1000u		// no valid frame for this long: not connected
#define DRO_TIMEOUT_CYCLES		3u			// ... or for this many calibrated cycles if longer
#define DRO_US_PER_MS			1000u
#define DRO_CYCLE_TOLERANCE_DIV	4u			// intervals up to shortest + 1/4 count as one cycle
#define DRO_IRQ_PRIORITY		0u			// EXTI and TIM5: same priority, they never preempt
#define DRO_IRQ_SUBPRIORITY		0u			// each other
#define DRO_NO_CHANNEL			0xFFu		// more read outs than DRO_MAX_READOUTS

//---------------------frame formats------------------------------------------------
#define DRO_MAX_BITS			64u			// bits of frame_bits

#define DRO_BITS_24BIT			24u
#define DRO_24_VALUE_MASK		0x000FFFFFu	// bits 0 ... 19: value
#define DRO_24_SIGN_BIT			20u			// 1: negative
#define DRO_24_INCH_BIT			23u			// 1: inch mode
#define DRO_24_NM_PER_COUNT_MM	10000		// 0.01 mm
#define DRO_24_NM_PER_COUNT_IN	12700		// 0.0005 in

#define DRO_BITS_48BIT			48u
#define DRO_48_WORD_BITS		24u			// absolute word, then relative word
#define DRO_48_WORD_MASK		0x00FFFFFFu
#define DRO_48_SIGN_BIT			23u			// two's complement 24 bit
#define DRO_48_COUNTS_PER_INCH	20480

#define DRO_BITS_DIGIMATIC		52u			// 13 nibbles
#define DRO_NIBBLE_BITS			4u
#define DRO_NIBBLE_MASK			0x0Fu
#define DRO_DM_HEADER_NIBBLES	4u			// d1 ... d4
#define DRO_DM_HEADER_VALUE		0x0Fu		// every header nibble is F
#define DRO_DM_SIGN_NIBBLE		4u			// d5: 0 positive, 8 negative
#define DRO_DM_SIGN_POSITIVE	0u
#define DRO_DM_SIGN_NEGATIVE	8u
#define DRO_DM_FIRST_DIGIT		5u			// d6 ... d11: BCD digits, most significant first
#define DRO_DM_DIGITS			6u
#define DRO_DM_POINT_NIBBLE		11u			// d12: digits right of the decimal point
#define DRO_DM_MAX_POINT		5u
#define DRO_DM_UNIT_NIBBLE		12u			// d13: 0 mm, 1 inch
#define DRO_DM_UNIT_MM			0u
#define DRO_DM_UNIT_INCH		1u
#define DRO_BCD_MAX_DIGIT		9u
#define DRO_DECIMAL_BASE		10

#define DRO_NM_PER_UM			1000
#define DRO_NM_PER_MM			1000000
#define DRO_NM_PER_INCH			25400000

//---------------------static members-----------------------------------------------
DigitalReadOut* DigitalReadOut::instances[DRO_MAX_READOUTS];
uint8_t DigitalReadOut::instance_count = 0;
bool DigitalReadOut::timer_started = false;

//-----------------------------------------------------------------------------------------
/**
 * @brief  Limits a 64 bit intermediate result to the int32_t range of the position.
 * @param  value  position in nm
 * @return limited value
 */
static int32_t clamp_to_int32(int64_t value)
{
	if (value > INT32_MAX)
		return INT32_MAX;
	if (value < INT32_MIN)
		return INT32_MIN;
	return (int32_t)value;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Idle time out that ends a frame, from the measured clock period.
 * @details DRO_IDLE_PERIODS clock periods, limited to DRO_IDLE_MIN_US ... DRO_IDLE_MAX_US.
 * @param  period_ticks  clock period in TIM5 ticks
 * @return time out in TIM5 ticks
 */
static uint32_t idle_timeout_for(uint32_t period_ticks)
{
	uint32_t timeout = period_ticks * DRO_IDLE_PERIODS;
	if (timeout < DRO_IDLE_MIN_US * DRO_TICKS_PER_US)
		timeout = DRO_IDLE_MIN_US * DRO_TICKS_PER_US;
	if (timeout > DRO_IDLE_MAX_US * DRO_TICKS_PER_US)
		timeout = DRO_IDLE_MAX_US * DRO_TICKS_PER_US;
	return timeout;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  TIM5 interrupt: compare events of all read outs, see DigitalReadOut::timerIrq().
 */
extern "C" void TIM5_IRQHandler(void)
{
	DigitalReadOut::timerIrq();
}

//=========================================================================================
// setup
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Stores the configuration and takes the next free TIM5 compare channel.
 * @details No hardware access: global objects are constructed before HAL_Init(). With more
 *         than DRO_MAX_READOUTS objects the extra ones get no channel and stay inactive.
 * @param  data_port, data_pin    data input (LM324 output)
 * @param  clock_port, clock_pin  clock input (LM324 output), must be EXTI capable
 * @param  protocol               frame format, DRO_PROTOCOL_AUTO detects it by the bit count
 * @param  invert_clock           true: the clock pulse is low at the MCU pin
 * @param  invert_data            true: a data bit 1 is low at the MCU pin
 */
DigitalReadOut::DigitalReadOut(GPIO_TypeDef* data_port, uint16_t data_pin,
							   GPIO_TypeDef* clock_port, uint16_t clock_pin,
							   DroProtocol protocol, bool invert_clock, bool invert_data)
	: data_port(data_port), data_pin(data_pin), clock_port(clock_port), clock_pin(clock_pin),
	  invert_clock(invert_clock), invert_data(invert_data), protocol(protocol),
	  motion(DRO_TIMER_HZ)
{
	if (instance_count < DRO_MAX_READOUTS){
		channel = instance_count;
		instances[instance_count++] = this;
	}
	else {
		channel = DRO_NO_CHANNEL;
	}

	// the pulse starts with the edge into the active level
	if (invert_clock){
		start_trigger = &EXTI->FTSR;
		end_trigger = &EXTI->RTSR;
	}
	else {
		start_trigger = &EXTI->RTSR;
		end_trigger = &EXTI->FTSR;
	}

	job = JOB_NONE;
	receiving = false;
	measure_pulse = false;
	measure_period = false;
	pulse_start = 0;
	frame_start = 0;
	frame_end = 0;
	frame_end_valid = false;
	frame_bits = 0;
	bit_count = 0;
	bit_overflow = false;

	pulse_ticks = DRO_DEFAULT_PULSE_US * DRO_TICKS_PER_US;
	period_ticks = 0;
	idle_timeout_ticks = DRO_DEFAULT_IDLE_US * DRO_TICKS_PER_US;
	frame_ticks = 0;
	idle_ticks = 0;

	position_nm = 0;
	zero_offset_nm = 0;
	inch_mode = false;
	frame_protocol = protocol;
	frame_count = 0;
	error_count = 0;
	last_frame_ms = 0;
	sample_timestamp = 0;

	last_valid_start = 0;
	last_valid_start_set = false;
	cycle_samples = 0;
	cycle_calibrated = false;
	cycle_ticks = 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Configures the pins, the EXTI line of the clock, the NVIC and TIM5 (first call).
 * @details Data pin: input without pull. Clock pin: EXTI on the pulse start edge only (the
 *         end edge is enabled for the first pulse of a frame). Starts the cycle time
 *         calibration.
 * @note   Call after MX_GPIO_Init().
 */
void DigitalReadOut::begin(){
	if (channel == DRO_NO_CHANNEL)
		return;

	if (!timer_started)
		startTimer();

	GPIO_InitTypeDef gpio_init = {0};
	gpio_init.Pin = data_pin;
	gpio_init.Mode = GPIO_MODE_INPUT;
	gpio_init.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(data_port, &gpio_init);

	// only the pulse start edge, the end edge is enabled for the first pulse of a frame
	gpio_init.Pin = clock_pin;
	if (invert_clock)
		gpio_init.Mode = GPIO_MODE_IT_FALLING;
	else
		gpio_init.Mode = GPIO_MODE_IT_RISING;
	HAL_GPIO_Init(clock_port, &gpio_init);

	startCycleCalibration();

	IRQn_Type irq = exti_irq(clock_pin);
	HAL_NVIC_SetPriority(irq, DRO_IRQ_PRIORITY, DRO_IRQ_SUBPRIORITY);
	HAL_NVIC_EnableIRQ(irq);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Starts measuring the frame cycle time, does not block.
 * @details The interrupt collects the intervals of the next DRO_CYCLE_SAMPLES + 1 valid
 *         frames; isCycleCalibrated() tells when the result is there. Speed and
 *         acceleration keep working with the default window until then.
 * @note   Called by begin(); call again e.g. after a caliper change.
 */
void DigitalReadOut::startCycleCalibration(){
	// the receiver interrupts use these members: change them as one step
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	last_valid_start_set = false;
	cycle_samples = 0;
	cycle_calibrated = false;
	__set_PRIMASK(primask);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Starts TIM5 as free running 32 bit counter at DRO_TIMER_HZ.
 * @details Prescaler from the APB1 timer clock, compare channels in frozen mode (they only
 *         set the interrupt flag, no pins), TIM5 interrupt enabled.
 */
void DigitalReadOut::startTimer(){
	__HAL_RCC_TIM5_CLK_ENABLE();

	// APB1 timers run at twice PCLK1 when the APB1 prescaler is not 1
	uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
	if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1)
		timer_clock *= 2;

	TIM5->CR1 = 0;
	TIM5->DIER = 0;
	TIM5->CCMR1 = 0;			// frozen: compare sets only the flag
	TIM5->CCMR2 = 0;
	TIM5->CCER = 0;
	TIM5->PSC = timer_clock / DRO_TIMER_HZ - 1;		// prescaler divides by PSC + 1
	TIM5->ARR = DRO_TIMER_TOP;
	TIM5->EGR = TIM_EGR_UG;		// load the prescaler now
	TIM5->SR = 0;
	TIM5->CR1 = TIM_CR1_CEN;

	HAL_NVIC_SetPriority(TIM5_IRQn, DRO_IRQ_PRIORITY, DRO_IRQ_SUBPRIORITY);
	HAL_NVIC_EnableIRQ(TIM5_IRQn);
	timer_started = true;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  EXTI interrupt number of a GPIO pin.
 * @param  pin  GPIO_PIN_x
 * @return EXTI0_IRQn ... EXTI4_IRQn, EXTI9_5_IRQn or EXTI15_10_IRQn
 */
IRQn_Type DigitalReadOut::exti_irq(uint16_t pin){
	switch (pin){
		case GPIO_PIN_0: return EXTI0_IRQn;
		case GPIO_PIN_1: return EXTI1_IRQn;
		case GPIO_PIN_2: return EXTI2_IRQn;
		case GPIO_PIN_3: return EXTI3_IRQn;
		case GPIO_PIN_4: return EXTI4_IRQn;
		default: break;
	}
	if (pin <= GPIO_PIN_9)
		return EXTI9_5_IRQn;
	return EXTI15_10_IRQn;
}

//=========================================================================================
// interrupts
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Clock edge interrupt: time stamp, measurement, sample scheduling.
 * @details The TIM5 count is read first (exact time stamp). Only during the first pulse of
 *         a frame both edges are enabled; the pin level tells which edge it was.
 *         End edge:   pulse length measured, end edge trigger off, a pending sample is
 *                     taken now (pulse shorter than the estimate).
 *         Start edge: a new frame starts if none is being received (idle duration
 *                     measured, end edge trigger on); the second start edge gives the
 *                     clock period and the idle time out. The sample is scheduled at 50 %
 *                     of the pulse length.
 * @note   Call from HAL_GPIO_EXTI_Callback() for the clock pin.
 */
void DigitalReadOut::isrHandler(){
	uint32_t now = TIM5->CNT;
	if (channel == DRO_NO_CHANNEL)
		return;

	// only while the first pulse is measured both edges are enabled: the level tells
	// which one it was (active level: the end edge was missed, this is the next start)
	bool level = (clock_port->IDR & clock_pin) != 0;
	bool pulse_active = level != invert_clock;
	bool start_edge = true;
	if (measure_pulse && !pulse_active)
		start_edge = false;

	if (!start_edge){
		pulse_ticks = now - pulse_start;		// unsigned difference is wrap safe
		measure_pulse = false;
		*end_trigger &= ~clock_pin;
		if (job == JOB_SAMPLE)
			sampleBit();		// pulse shorter than the estimate: the end edge still has valid data
		return;
	}

	if (job == JOB_SAMPLE)
		sampleBit();			// next pulse before the sample point: take the last bit late

	if (!receiving){
		// first pulse of a frame: idle duration since the previous frame, measure again
		if (frame_end_valid)
			idle_ticks = now - frame_end;
		receiving = true;
		frame_start = now;
		frame_bits = 0;
		bit_count = 0;
		bit_overflow = false;
		measure_pulse = true;
		measure_period = true;
		*end_trigger |= clock_pin;
	}
	else if (measure_period){
		period_ticks = now - pulse_start;
		idle_timeout_ticks = idle_timeout_for(period_ticks);
		measure_period = false;
	}

	pulse_start = now;
	schedule(JOB_SAMPLE, now + pulse_ticks / 2);		// middle of the clock pulse
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  TIM5 compare event of this read out: sample point or idle time out.
 */
void DigitalReadOut::timerHandler(){
	switch (job){
		case JOB_SAMPLE:
			sampleBit();
			break;
		case JOB_IDLE_TIMEOUT:
			endFrame();
			break;
		default:
			cancelCompare();
			break;
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Passes every pending TIM5 compare flag to the read out that owns the channel.
 * @note   Called from TIM5_IRQHandler().
 */
void DigitalReadOut::timerIrq(){
	uint32_t pending = TIM5->SR & TIM5->DIER;
	for (uint8_t i = 0; i < instance_count; i++){
		uint32_t flag = TIM_SR_CC1IF << i;		// CC1IF ... CC4IF are bits 1 ... 4
		if (pending & flag){
			TIM5->SR = ~flag;					// rc_w0: writing 0 clears only this flag
			instances[i]->timerHandler();
		}
	}
}

//=========================================================================================
// receiver
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Reads the data pin.
 * @return data bit, polarity corrected (invert_data)
 */
bool DigitalReadOut::readData(){
	bool level = (data_port->IDR & data_pin) != 0;
	return level != invert_data;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the compare channel of this read out to a time and a job.
 * @details If the time has already passed (interrupt latency), the compare would only match
 *         after the 429 s wrap: the event is forced at once with the EGR register.
 * @param  new_job   JOB_SAMPLE or JOB_IDLE_TIMEOUT
 * @param  at_count  TIM5 count of the event
 */
void DigitalReadOut::schedule(CompareJob new_job, uint32_t at_count){
	volatile uint32_t* compare = &TIM5->CCR1 + channel;		// CCR1 ... CCR4 are consecutive
	uint32_t flag = TIM_DIER_CC1IE << channel;				// same bit in DIER, SR and EGR

	job = new_job;
	*compare = at_count;
	TIM5->SR = ~flag;
	TIM5->DIER |= flag;
	// signed distance to the compare time: <= 0 means the match was missed
	if ((int32_t)(at_count - TIM5->CNT) <= 0)
		TIM5->EGR = flag;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Disables the compare interrupt of this read out, no job pending.
 */
void DigitalReadOut::cancelCompare(){
	uint32_t flag = TIM_DIER_CC1IE << channel;
	job = JOB_NONE;
	TIM5->DIER &= ~flag;
	TIM5->SR = ~flag;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Stores the data bit (LSB first) and schedules the idle time out.
 * @details More than DRO_MAX_BITS bits mark the frame as overflowed (rejected later). The
 *         idle time out is set from the start of the current pulse; the next start edge
 *         replaces it with the next sample point.
 */
void DigitalReadOut::sampleBit(){
	bool bit = readData();
	if (bit_count < DRO_MAX_BITS){
		if (bit)
			frame_bits |= (uint64_t)1 << bit_count;
		bit_count++;
	}
	else {
		bit_overflow = true;
	}
	schedule(JOB_IDLE_TIMEOUT, pulse_start + idle_timeout_ticks);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Idle time out: the frame is complete.
 * @details Measures the frame duration, decodes the bits. A valid frame updates the
 *         position, the frame counter and time, the cycle time calibration and the motion
 *         estimator; an invalid one counts as error.
 */
void DigitalReadOut::endFrame(){
	cancelCompare();
	receiving = false;
	if (measure_pulse){
		*end_trigger &= ~clock_pin;		// single pulse frame, end edge never came
		measure_pulse = false;
	}
	measure_period = false;

	frame_end = pulse_start + pulse_ticks;		// end of the last pulse
	frame_end_valid = true;
	frame_ticks = frame_end - frame_start;

	if (!bit_overflow && decode(bit_count)){
		sample_timestamp = frame_start;
		frame_count++;
		last_frame_ms = HAL_GetTick();
		if (last_valid_start_set && !cycle_calibrated)
			calibrateCycle(frame_start - last_valid_start);		// wrap safe difference
		last_valid_start = frame_start;
		last_valid_start_set = true;
		// the caliper latched the position just before it started sending
		motion.addSample(position_nm, frame_start);
	}
	else {
		error_count++;		// also the partial frame when begin() was called during a frame
	}
}

//-----------------------------------------------------------------------------------------
/**
 * @brief  Collects frame intervals and calculates the cycle time when enough are there.
 * @details Cycle time = mean of the intervals at most 25 % above the shortest one: a missed
 *         or invalid frame makes an interval about twice as long and must not count. The
 *         result is passed to the motion estimator.
 * @param  interval  TIM5 ticks between the starts of two valid frames
 */
void DigitalReadOut::calibrateCycle(uint32_t interval){
	cycle_interval[cycle_samples++] = interval;
	if (cycle_samples < DRO_CYCLE_SAMPLES)
		return;

	uint32_t shortest = cycle_interval[0];
	for (uint8_t i = 1; i < DRO_CYCLE_SAMPLES; i++){
		if (cycle_interval[i] < shortest)
			shortest = cycle_interval[i];
	}

	// mean of the intervals up to 25 % above the shortest (the shortest is always one)
	uint32_t limit = shortest + shortest / DRO_CYCLE_TOLERANCE_DIV;
	uint64_t sum = 0;
	uint8_t used = 0;
	for (uint8_t i = 0; i < DRO_CYCLE_SAMPLES; i++){
		if (cycle_interval[i] <= limit){
			sum += cycle_interval[i];
			used++;
		}
	}

	cycle_ticks = (uint32_t)(sum / used);
	cycle_calibrated = true;
	motion.setCycleTicks(cycle_ticks);
}

//=========================================================================================
// protocols
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Decodes the received bits with the configured protocol or by the bit count.
 * @param  bits  number of received bits
 * @return true for a valid frame (position_nm, inch_mode and frame_protocol updated)
 */
bool DigitalReadOut::decode(uint8_t bits){
	DroProtocol frame_format = protocol;
	if (protocol == DRO_PROTOCOL_AUTO){
		if (bits == DRO_BITS_24BIT)
			frame_format = DRO_PROTOCOL_24BIT;
		else if (bits == DRO_BITS_48BIT)
			frame_format = DRO_PROTOCOL_48BIT;
		else if (bits == DRO_BITS_DIGIMATIC)
			frame_format = DRO_PROTOCOL_DIGIMATIC;
		else
			return false;
	}

	bool valid = false;
	switch (frame_format){
		case DRO_PROTOCOL_24BIT:
			valid = bits == DRO_BITS_24BIT && decode24Bit();
			break;
		case DRO_PROTOCOL_48BIT:
			valid = bits == DRO_BITS_48BIT && decode48Bit();
			break;
		case DRO_PROTOCOL_DIGIMATIC:
			valid = bits == DRO_BITS_DIGIMATIC && decodeDigimatic();
			break;
		default:
			break;
	}
	if (valid)
		frame_protocol = frame_format;
	return valid;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  24 bit protocol: bits 0 ... 19 value, bit 20 sign, bit 23 inch.
 * @details Resolution 0.01 mm (10000 nm) or 0.0005 in (12700 nm) per count.
 * @return true
 */
bool DigitalReadOut::decode24Bit(){
	uint32_t raw = (uint32_t)frame_bits;
	int64_t counts = raw & DRO_24_VALUE_MASK;
	if (raw & (1u << DRO_24_SIGN_BIT))
		counts = -counts;

	bool inch = (raw & (1u << DRO_24_INCH_BIT)) != 0;
	if (inch)
		position_nm = clamp_to_int32(counts * DRO_24_NM_PER_COUNT_IN);
	else
		position_nm = clamp_to_int32(counts * DRO_24_NM_PER_COUNT_MM);
	inch_mode = inch;
	return true;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  48 bit protocol: absolute and relative position, 24 bit two's complement each.
 * @details The relative (displayed) word is used, 20480 counts per inch.
 * @return true
 */
bool DigitalReadOut::decode48Bit(){
	int64_t counts = (int64_t)((frame_bits >> DRO_48_WORD_BITS) & DRO_48_WORD_MASK);
	// sign extension of the 24 bit two's complement value
	if (counts & ((int64_t)1 << DRO_48_SIGN_BIT))
		counts -= (int64_t)1 << DRO_48_WORD_BITS;

	// counts / (counts per inch) * nm per inch, multiplied first to keep the resolution
	position_nm = clamp_to_int32(counts * DRO_NM_PER_INCH / DRO_48_COUNTS_PER_INCH);
	inch_mode = false;
	return true;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Mitutoyo Digimatic: 13 BCD nibbles.
 * @details d1 ... d4 = F, d5 sign (0 / 8), d6 ... d11 six digits, d12 decimal point
 *         position, d13 unit (0 mm, 1 inch); every check must pass.
 * @return false if a nibble has an invalid value
 */
bool DigitalReadOut::decodeDigimatic(){
	uint8_t nibble[DRO_BITS_DIGIMATIC / DRO_NIBBLE_BITS];
	for (uint8_t i = 0; i < DRO_BITS_DIGIMATIC / DRO_NIBBLE_BITS; i++)
		nibble[i] = (frame_bits >> (i * DRO_NIBBLE_BITS)) & DRO_NIBBLE_MASK;

	for (uint8_t i = 0; i < DRO_DM_HEADER_NIBBLES; i++){
		if (nibble[i] != DRO_DM_HEADER_VALUE)
			return false;
	}
	uint8_t sign = nibble[DRO_DM_SIGN_NIBBLE];
	if (sign != DRO_DM_SIGN_POSITIVE && sign != DRO_DM_SIGN_NEGATIVE)
		return false;

	// BCD digits, most significant first, to a binary number
	int64_t number = 0;
	for (uint8_t i = 0; i < DRO_DM_DIGITS; i++){
		uint8_t digit = nibble[DRO_DM_FIRST_DIGIT + i];
		if (digit > DRO_BCD_MAX_DIGIT)
			return false;
		number = number * DRO_DECIMAL_BASE + digit;
	}

	uint8_t point = nibble[DRO_DM_POINT_NIBBLE];
	uint8_t unit = nibble[DRO_DM_UNIT_NIBBLE];
	if (point > DRO_DM_MAX_POINT || (unit != DRO_DM_UNIT_MM && unit != DRO_DM_UNIT_INCH))
		return false;

	// 10 ^ point: the digits right of the decimal point
	int64_t divisor = 1;
	for (uint8_t i = 0; i < point; i++)
		divisor *= DRO_DECIMAL_BASE;

	int64_t nanometres;
	if (unit == DRO_DM_UNIT_INCH)
		nanometres = number * DRO_NM_PER_INCH / divisor;
	else
		nanometres = number * DRO_NM_PER_MM / divisor;
	if (sign == DRO_DM_SIGN_NEGATIVE)
		nanometres = -nanometres;

	position_nm = clamp_to_int32(nanometres);
	inch_mode = unit == DRO_DM_UNIT_INCH;
	return true;
}

//=========================================================================================
// results, call from the main loop
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Connection state of the caliper.
 * @return true if a valid frame came within DRO_TIMEOUT_MS, or within DRO_TIMEOUT_CYCLES
 *         calibrated cycles if that is longer (slow calipers)
 */
bool DigitalReadOut::isConnected(){
	uint32_t timeout_ms = DRO_TIMEOUT_MS;
	uint32_t cycles_ms = getCycleUs() / DRO_US_PER_MS * DRO_TIMEOUT_CYCLES;
	if (cycles_ms > timeout_ms)
		timeout_ms = cycles_ms;
	return frame_count > 0 && HAL_GetTick() - last_frame_ms < timeout_ms;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  State of the cycle time calibration.
 * @return true when the frame cycle time is measured
 */
bool DigitalReadOut::isCycleCalibrated(){
	return cycle_calibrated;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Calibrated frame cycle time.
 * @return microseconds, 0 before the calibration
 */
uint32_t DigitalReadOut::getCycleUs(){
	return cycle_ticks / DRO_TICKS_PER_US;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Position of the last valid frame relative to setZero().
 * @return nanometres (32 bit read, atomic)
 */
int32_t DigitalReadOut::getPositionNm(){
	return position_nm - zero_offset_nm;	// 32 bit reads are atomic on Cortex-M
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Position of the last valid frame relative to setZero().
 * @return micrometres
 */
int32_t DigitalReadOut::getPositionUm(){
	return getPositionNm() / DRO_NM_PER_UM;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  PositionSensor: position, time stamp and frame number of the last valid frame.
 * @details Read with interrupts disabled, so they always belong to the same frame.
 * @param  sample  result
 * @return false before the first valid frame
 */
bool DigitalReadOut::getSample(DroSample* sample){
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	sample->position_nm = position_nm - zero_offset_nm;
	sample->timestamp = sample_timestamp;
	sample->frame = frame_count;
	__set_PRIMASK(primask);
	return sample->frame > 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  PositionSensor: TIM5 count now, the time base of the frame time stamps.
 * @return ticks at DRO_TIMER_HZ
 */
uint32_t DigitalReadOut::getTimerTicks(){
	return TIM5->CNT;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  The current position becomes 0 (speed and acceleration are not affected).
 */
void DigitalReadOut::setZero(){
	zero_offset_nm = position_nm;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Speed from the least squares fit over the recent frames.
 * @return micrometres per second, 0 when no caliper is connected
 */
int32_t DigitalReadOut::getSpeedUmPerS(){
	if (!isConnected())
		return 0;
	return motion.getSpeedUmPerS();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Acceleration from the least squares fit over the recent frames.
 * @return micrometres per second^2, 0 when no caliper is connected or fewer than 3 frames
 */
int32_t DigitalReadOut::getAccelerationUmPerS2(){
	if (!isConnected())
		return 0;
	return motion.getAccelerationUmPerS2();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Unit shown on the caliper.
 * @return true: inch mode (the position is always returned in metric units)
 */
bool DigitalReadOut::isInch(){
	return inch_mode;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Protocol of the last valid frame (useful with DRO_PROTOCOL_AUTO).
 * @return DRO_PROTOCOL_24BIT, _48BIT or _DIGIMATIC
 */
DroProtocol DigitalReadOut::getProtocol(){
	return frame_protocol;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Clock frequency measured at the start of the last frame.
 * @return Hz, 0 before the first measurement
 */
uint32_t DigitalReadOut::getClockHz(){
	uint32_t period = period_ticks;
	if (period == 0)
		return 0;
	return DRO_TIMER_HZ / period;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Clock pulse length measured at the start of the last frame.
 * @return ns (the default estimate before the first measurement)
 */
uint32_t DigitalReadOut::getPulseNs(){
	return pulse_ticks * DRO_NS_PER_TICK;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Transmission duration of the last frame (first pulse start to last pulse end).
 * @return microseconds
 */
uint32_t DigitalReadOut::getFrameUs(){
	return frame_ticks / DRO_TICKS_PER_US;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Idle duration between the last two frames.
 * @return microseconds
 */
uint32_t DigitalReadOut::getIdleUs(){
	return idle_ticks / DRO_TICKS_PER_US;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Number of valid frames since start.
 * @return count
 */
uint32_t DigitalReadOut::getFrameCount(){
	return frame_count;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Number of rejected frames (wrong bit count, invalid content, glitches).
 * @return count
 */
uint32_t DigitalReadOut::getErrorCount(){
	return error_count;
}
