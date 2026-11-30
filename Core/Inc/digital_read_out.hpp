/*
 * digital_read_out.hpp
 *
 *  Created on: Jul 30, 2022
 *      Author: Hartmut
 *
 *  Digital read out (DRO): reads a digital caliper / linear scale
 *  clock and data of the scale are shifted to 3.3 V by LM324 op amps
 *
 *  supported protocols (selected in the constructor, or detected by the bit count):
 *  DRO_PROTOCOL_24BIT      cheap calipers, 24 bit LSB first, 0.01 mm or 0.0005 in,
 *                          bit 20 sign, bit 23 inch mode
 *  DRO_PROTOCOL_48BIT      older scales "BIN6", 2 x 24 bit two's complement LSB first:
 *                          absolute position, then relative (displayed) position,
 *                          20480 counts per inch
 *  DRO_PROTOCOL_DIGIMATIC  Mitutoyo Digimatic, 13 nibbles BCD LSB first; the REQ line of
 *                          the gauge must be held active by hardware (continuous output)
 *  DRO_PROTOCOL_AUTO       24, 48 or 52 bits per frame select the protocol
 *  (protocols where the host drives the clock, e.g. iGaging, are not possible with a
 *   clock input)
 *
 *  timing (TIM5, 32 bit free running, one compare channel per read out):
 *  - every clock pulse start edge (EXTI) is time stamped from TIM5->CNT
 *  - the first pulse of every frame is measured: pulse length (start edge -> end edge,
 *    the end edge interrupt is enabled for this one pulse only) and clock period
 *    (first -> second start edge)
 *  - every bit is sampled by the compare interrupt at 50 % of the measured pulse length
 *  - after the sample the same compare channel is set to the idle time out
 *    (DRO_IDLE_PERIODS clock periods): no further pulse -> the frame ended, it is decoded
 *  - frame (transmission) duration and idle duration between frames are measured too
 *
 *  interrupt load: one EXTI and one TIM5 interrupt per bit, nothing between frames
 *
 *  speed and acceleration: every valid frame adds (position, frame start time) to a
 *  MotionEstimator, a least squares parabola over the recent frames gives the 1st and
 *  2nd derivative (see motion_estimator.hpp)
 *
 *  cycle time: the time between two frames is fixed by the caliper (often ~300 ms, no
 *  fast mode). begin() starts the calibration: the interrupt measures the intervals of
 *  the first DRO_CYCLE_SAMPLES + 1 valid frames, takes the mean of the intervals near the
 *  shortest one (missed frames only make intervals longer) and passes it to the
 *  MotionEstimator as reference for its window, fit size and gap limit. It runs in the
 *  background, isCycleCalibrated() tells when it is done (~1.8 s at 300 ms).
 *
 *  setup:
 *  - clock pin: EXTI line enabled in CubeMX, its HAL_GPIO_EXTI_Callback() case calls
 *    isrHandler()
 *  - call begin() for every read out after MX_GPIO_Init()
 *  - TIM5_IRQHandler() is defined in digital_read_out.cpp: do not enable TIM5 in CubeMX
 */

#ifndef INC_DIGITAL_READ_OUT_HPP_
#define INC_DIGITAL_READ_OUT_HPP_

#include "main.h"
#include "motion_estimator.hpp"
#include "position_sensor.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define DRO_MAX_READOUTS		3			// TIM5 compare channels in use (TIM5 has 4)
#define DRO_CYCLE_SAMPLES		5			// frame intervals measured for the cycle time
#define DRO_TIMER_HZ			SENSOR_TIMER_HZ	// TIM5 tick 0.1 us, 32 bit wraps after 429 s

/// frame format of the scale
enum DroProtocol {
	DRO_PROTOCOL_24BIT,
	DRO_PROTOCOL_48BIT,
	DRO_PROTOCOL_DIGIMATIC,
	DRO_PROTOCOL_AUTO
};

/**
 * @brief  Reads one digital caliper / scale (DRO) via clock and data inputs.
 * @details Construction stores the pins and takes a TIM5 compare channel, begin() sets up
 *         the hardware. The reception runs completely in interrupts (EXTI of the clock pin
 *         -> isrHandler(), TIM5 -> timerIrq()); the main loop only reads the results:
 *           position        getPositionNm() / getPositionUm(), setZero()
 *           motion          getSpeedUmPerS(), getAccelerationUmPerS2()
 *           state           isConnected(), getProtocol(), isInch()
 *           diagnostics     clock frequency, pulse length, frame / idle / cycle time,
 *                           valid and rejected frames
 *         As PositionSensor it feeds AxisMpc and AxisIdentification.
 */
class DigitalReadOut : public PositionSensor{
private:
	/// what the compare channel of this read out is waiting for
	enum CompareJob { JOB_NONE, JOB_SAMPLE, JOB_IDLE_TIMEOUT };

	// hardware
	GPIO_TypeDef* data_port;
	uint16_t data_pin;
	GPIO_TypeDef* clock_port;
	uint16_t clock_pin;
	bool invert_clock;					// true: clock pulse is low at the MCU pin
	bool invert_data;					// true: data bit 1 is low at the MCU pin
	DroProtocol protocol;
	uint8_t channel;					// TIM5 compare channel 0 ... 3, assigned by the constructor
	volatile uint32_t* start_trigger;	// EXTI->RTSR or ->FTSR: edge that starts a clock pulse
	volatile uint32_t* end_trigger;		// the other one: edge that ends a clock pulse

	// receiver state, changed only in the interrupts
	volatile CompareJob job;
	volatile bool receiving;			// a frame is being received
	bool measure_pulse;					// first pulse of the frame: wait for its end edge
	bool measure_period;				// first pulse of the frame: wait for the 2nd start edge
	uint32_t pulse_start;				// TIM5 count of the latest pulse start edge
	uint32_t frame_start;				// TIM5 count of the first pulse start edge of the frame
	uint32_t frame_end;					// TIM5 count of the last pulse end of the previous frame
	bool frame_end_valid;				// frame_end holds a time, the idle duration can be measured
	uint64_t frame_bits;				// received bits, LSB first
	uint8_t bit_count;
	bool bit_overflow;					// more bits than frame_bits holds

	// measured timing in TIM5 ticks (DRO_TIMER_HZ)
	volatile uint32_t pulse_ticks;		// clock pulse length
	volatile uint32_t period_ticks;		// clock period
	volatile uint32_t idle_timeout_ticks;	// no pulse for this long ends the frame
	volatile uint32_t frame_ticks;		// transmission duration of the last frame
	volatile uint32_t idle_ticks;		// idle duration between the last two frames

	// results
	volatile int32_t position_nm;		// scale value of the last valid frame
	volatile int32_t zero_offset_nm;	// subtracted by getPosition...()
	volatile bool inch_mode;			// scale shows inch
	volatile DroProtocol frame_protocol;	// protocol of the last valid frame
	volatile uint32_t frame_count;		// valid frames
	volatile uint32_t error_count;		// frames with a wrong bit count or content
	volatile uint32_t last_frame_ms;	// HAL_GetTick() of the last valid frame
	volatile uint32_t sample_timestamp;	// frame_start of the last valid frame
	MotionEstimator motion;				// speed / acceleration from the frame history

	// frame cycle time calibration
	uint32_t last_valid_start;			// frame_start of the previous valid frame
	bool last_valid_start_set;
	uint32_t cycle_interval[DRO_CYCLE_SAMPLES];	// measured frame intervals in TIM5 ticks
	uint8_t cycle_samples;				// intervals in cycle_interval
	volatile bool cycle_calibrated;
	volatile uint32_t cycle_ticks;		// calibrated frame cycle time, 0 before

	static DigitalReadOut* instances[DRO_MAX_READOUTS];
	static uint8_t instance_count;
	static bool timer_started;

	static void startTimer();
	static IRQn_Type exti_irq(uint16_t pin);

	bool readData();
	void schedule(CompareJob new_job, uint32_t at_count);
	void cancelCompare();
	void sampleBit();
	void endFrame();
	void calibrateCycle(uint32_t interval);
	bool decode(uint8_t bits);
	bool decode24Bit();
	bool decode48Bit();
	bool decodeDigimatic();
protected:
public:
	DigitalReadOut(GPIO_TypeDef* data_port, uint16_t data_pin,
				   GPIO_TypeDef* clock_port, uint16_t clock_pin,
				   DroProtocol protocol = DRO_PROTOCOL_24BIT,
				   bool invert_clock = false, bool invert_data = false);
	void begin();
	void startCycleCalibration();		// called by begin(), again e.g. after a caliper change
	bool isCycleCalibrated();
	uint32_t getCycleUs();				// calibrated frame cycle time, 0 before

	void isrHandler();					// EXTI of the clock pin
	void timerHandler();				// TIM5 compare of this read out, from TIM5_IRQHandler()
	static void timerIrq();				// TIM5_IRQHandler()

	bool isConnected() override;		// valid frame within DRO_TIMEOUT_MS or 3 cycles
	int32_t getPositionNm();			// position - zero offset in nanometres
	int32_t getPositionUm();			// position - zero offset in micrometres
	bool getSample(DroSample* sample) override;	// consistent position + time stamp
	uint32_t getTimerTicks() override;	// TIM5 count now, same time base as the time stamps
	void setZero();						// current position becomes 0
	int32_t getSpeedUmPerS();			// derivative of the position, 0 when not connected
	int32_t getAccelerationUmPerS2();	// 2nd derivative of the position, 0 when not connected
	bool isInch();
	DroProtocol getProtocol();			// protocol of the last valid frame

	uint32_t getClockHz();				// measured clock frequency
	uint32_t getPulseNs();				// measured clock pulse length
	uint32_t getFrameUs();				// measured transmission duration
	uint32_t getIdleUs();				// measured idle duration between frames
	uint32_t getFrameCount();
	uint32_t getErrorCount();
};



#ifdef __cplusplus
}
#endif

#endif /* INC_DIGITAL_READ_OUT_HPP_ */
