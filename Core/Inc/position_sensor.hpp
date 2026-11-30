/*
 * position_sensor.hpp
 *
 *  Created on: Nov 30, 2026
 *      Author: Hartmut
 *
 *  Position feedback of an axis as used by AxisMpc and AxisIdentification,
 *  implemented by DigitalReadOut (caliper) and SimulatedAxis (test)
 *  interface only, no source file
 */

#ifndef INC_POSITION_SENSOR_HPP_
#define INC_POSITION_SENSOR_HPP_

#include <stdint.h>

#define SENSOR_TIMER_HZ		10000000u	// time stamp resolution 0.1 us (TIM5)

/**
 * @brief  One position measurement of a PositionSensor.
 * @details position_nm  position in nanometres relative to the zero point,
 *         timestamp    SENSOR_TIMER_HZ ticks (0.1 us) when the value was measured,
 *         frame        sequence number, changes with every new measurement: the user
 *                      compares it with the last one to detect new data.
 */
typedef struct {
	int32_t position_nm;		// relative to the zero point
	uint32_t timestamp;			// SENSOR_TIMER_HZ ticks at the measurement
	uint32_t frame;				// changes with every new measurement
} DroSample;

#ifdef __cplusplus

/**
 * @brief  Interface: position feedback of one axis.
 * @details Implemented by DigitalReadOut (digital caliper on the DRO input) and by
 *         SimulatedAxis (self test). AxisMpc and AxisIdentification use only this
 *         interface, so they can be tested without machine hardware.
 *         isConnected()   true while measurements arrive (caliper plugged in, powered)
 *         getSample()     newest measurement with its time stamp, consistent
 *         getTimerTicks() the current time in the time base of the time stamps, used to
 *                         time stamp actions (e.g. a duty step) for comparison with them
 */
class PositionSensor{
public:
	virtual bool isConnected() = 0;				// recent valid measurement
	virtual bool getSample(DroSample* sample) = 0;	// false: no measurement yet
	virtual uint32_t getTimerTicks() = 0;		// now, same time base as the time stamps
	virtual ~PositionSensor(){}
};

#endif

#endif /* INC_POSITION_SENSOR_HPP_ */
