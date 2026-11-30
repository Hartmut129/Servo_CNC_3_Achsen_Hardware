/*
 * axis_drive.hpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 *
 *  Motor output of an axis as used by AxisMpc and AxisIdentification:
 *  signed duty cycle -1 ... +1, implemented by Full_Bridge (bts7960.hpp)
 *  interface only, no source file
 */

#ifndef INC_AXIS_DRIVE_HPP_
#define INC_AXIS_DRIVE_HPP_

#ifdef __cplusplus

/**
 * @brief  Interface: motor output of one axis.
 * @details AxisMpc and AxisIdentification only command a signed duty cycle and switch the
 *         output stage on and off; they do not know the hardware behind it. Implemented by
 *         Full_Bridge (BTS7960 H bridge, bts7960.hpp) and by SimulatedAxis (self test).
 *         setDuty(): -1 ... +1, the sign selects the motor direction, the implementation
 *                    limits the value.
 *         enable():  true switches the power stage on, false sets duty 0 and switches it
 *                    off (motor terminals floating).
 * @note   Both methods are called from the 10 ms control period, they must not block.
 */
class AxisDrive{
public:
	virtual void setDuty(float duty) = 0;		// -1 ... +1, sign = motor direction
	virtual void enable(bool on) = 0;			// off: duty 0, outputs floating
	virtual ~AxisDrive(){}
};

#endif

#endif /* INC_AXIS_DRIVE_HPP_ */
