/*
 * motion_estimator.hpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 *
 *  Speed and acceleration from a history of time stamped positions
 *
 *  The newest samples within the window are fitted by least squares with a parabola
 *  p(t) = a + b*t + c*t^2,  t relative to the newest sample:
 *      speed        = p'(0)  = b
 *      acceleration = p''(0) = 2*c
 *  The time stamps are used as they are, so irregular sample intervals (calipers send
 *  every 20 ... 300 ms) are handled correctly; the fit smooths the position quantisation.
 *  With only 2 samples the speed is the difference quotient and the acceleration 0.
 *
 *  window: before setCycleTicks() all MOTION_HISTORY_SIZE samples within
 *  MOTION_DEFAULT_WINDOW_MS are used. With the measured sample cycle time the fit takes
 *  as many samples as cover MOTION_FIT_SPAN_MS (3 ... MOTION_HISTORY_SIZE), e.g.
 *  300 ms cycle -> 4 samples over 0.9 s, 20 ms cycle -> 8 samples over 140 ms;
 *  MOTION_GAP_CYCLES missing samples in a row start a new history.
 *
 *  addSample() is meant for interrupt context (once per DRO frame, single precision with
 *  CMSIS-DSP: normal equations X'X [a b c]' = X'p, condition <= 3e5, error < 1 um/s),
 *  the getters read 32 bit results and can be called from the main loop.
 */

#ifndef INC_MOTION_ESTIMATOR_HPP_
#define INC_MOTION_ESTIMATOR_HPP_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define MOTION_HISTORY_SIZE		8		// max samples in the fit
#define MOTION_DEFAULT_WINDOW_MS	1000u	// before setCycleTicks(): window and gap limit
#define MOTION_FIT_SPAN_MS		1000u	// time span the fit should cover
#define MOTION_GAP_CYCLES		4u		// longer gap (3 samples missing) starts a new history

/**
 * @brief  Speed and acceleration of a position signal from its recent history.
 * @details addSample(position, time) stores the sample in a ring buffer and fits a
 *         parabola through the newest samples (least squares, see the top of this file);
 *         speed and acceleration are the first and second derivative at the newest sample.
 *         setCycleTicks() adapts the number of samples and the time window to the sample
 *         rate (DigitalReadOut calls it after its cycle time calibration).
 *         The getters return the result of the last addSample().
 */
class MotionEstimator{
private:
	int32_t position_nm[MOTION_HISTORY_SIZE];	// ring buffer
	uint32_t timestamp[MOTION_HISTORY_SIZE];	// time of the sample in timer ticks
	uint8_t newest;								// index of the newest sample
	uint8_t count;								// valid samples in the ring buffer
	uint32_t ticks_per_second;					// time stamp resolution
	uint32_t window_ticks;						// samples older than this are not used
	uint32_t gap_ticks;							// a longer gap starts a new history
	uint8_t fit_size;							// max samples in the fit
	uint32_t cycle_ticks;						// sample cycle time, 0 = not set

	volatile int32_t speed_um_s;				// results of the last addSample()
	volatile int32_t acceleration_um_s2;
	volatile uint8_t fit_samples;				// samples used by the last fit

	void estimate();
protected:
public:
	MotionEstimator(uint32_t ticks_per_second);
	void reset();
	void setCycleTicks(uint32_t sample_cycle_ticks);	// adapts window, fit size and gap limit
	void addSample(int32_t position, uint32_t time_ticks);

	int32_t getSpeedUmPerS();					// micrometres per second
	int32_t getAccelerationUmPerS2();			// micrometres per second^2
	uint8_t getFitSamples();					// 0 nothing, 2 speed only, >= 3 both
	uint8_t getFitSize();						// max samples per fit for the cycle time
};



#ifdef __cplusplus
}
#endif

#endif /* INC_MOTION_ESTIMATOR_HPP_ */
