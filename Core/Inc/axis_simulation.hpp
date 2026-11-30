/*
 * axis_simulation.hpp
 *
 *  Created on: Nov 30, 2026
 *      Author: Hartmut
 *
 *  Debug builds only: simulated axis + DRO to test AxisIdentification and AxisMpc on
 *  the MCU without machine hardware
 *
 *  SimulatedAxis   plant: speed response tau, gain and Coulomb friction per direction,
 *                  stiction, nut backlash, motor polarity; DRO: frames every
 *                  SIM_DRO_CYCLE_MS +- SIM_DRO_JITTER_MS, quantised to 0.01 mm
 *                  simulated time in 1 ms steps, time stamps start shortly before the
 *                  32 bit wrap (tests the wrap handling)
 *  axis_selftest_run()  identification, then a move 0 -> 10 mm -> 0 at 4 mm/s with the
 *                  identified parameters; results and run times in axis_selftest
 *                  (start from the debugger: call axis_selftest_run())
 */

#ifndef INC_AXIS_SIMULATION_HPP_
#define INC_AXIS_SIMULATION_HPP_

#ifdef DEBUG

#include "axis_model.hpp"
#include "axis_drive.hpp"
#include "position_sensor.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/// true plant of the simulation
typedef struct {
	int8_t direction;			// +1: positive duty moves the slide +
	float gain_positive;		// mm/s per duty
	float gain_negative;
	float coulomb_positive;		// duty
	float coulomb_negative;
	float stiction_positive;	// duty to break away
	float stiction_negative;
	float time_constant;		// s
	float backlash;				// mm
} SimPlant;

/// results of axis_selftest_run(), read with the debugger
typedef struct {
	uint32_t runs;
	SimPlant plant;
	int32_t ident_state;		// IdentState
	int32_t ident_error;		// IdentError
	float ident_seconds;		// simulated duration
	AxisParameters identified;
	float travel_min;			// mm, slide range during the identification
	float travel_max;
	float track_mean_um;		// while moving at constant feed
	float track_max_um;
	float final_error_hold_um;	// at 10 mm
	float final_error_end_um;	// back at 0
	float speed_error_mean;		// mm/s, observer vs plant while moving
	uint32_t cycles_configure;	// CPU cycles AxisMpc::configure() (gain build)
	uint32_t cycles_mpc_max;	// CPU cycles AxisMpc::update(), worst case
	uint32_t cycles_mpc_mean;
	uint32_t cycles_ident_max;	// CPU cycles AxisIdentification::update()
} AxisSelftest;

extern AxisSelftest axis_selftest;
void axis_selftest_run(void);

#ifdef __cplusplus
}

/**
 * @brief  Simulated machine axis with DRO for tests without hardware (Debug builds only).
 * @details Acts as AxisDrive (the controller sets its duty) and as PositionSensor (it
 *         delivers DRO frames). step() advances the simulated time by 1 ms: speed response
 *         with time constant, Coulomb friction and stiction per direction, nut backlash,
 *         motor polarity; every ~300 ms (+- jitter) a DRO frame with 0.01 mm resolution.
 *         The time stamps start shortly before the 32 bit wrap to test the wrap handling.
 *         getSlide() / getSpeed() give the true values for the evaluation.
 */
class SimulatedAxis : public PositionSensor, public AxisDrive{
private:
	SimPlant plant;
	float motor;				// mm, nut side of the backlash
	float slide;				// mm
	float speed;				// mm/s
	float acceleration;			// mm/s^2
	bool stuck;
	float duty;
	bool enabled;
	uint32_t time_ms;			// simulated time
	uint32_t next_frame_ms;
	uint32_t random_state;
	DroSample sample;

	float jitter();
protected:
public:
	SimulatedAxis();
	void reset(const SimPlant* true_plant);
	void step();				// 1 ms
	float getSlide();
	float getSpeed();
	uint32_t getTimeMs();

	// PositionSensor
	bool isConnected() override;
	bool getSample(DroSample* out) override;
	uint32_t getTimerTicks() override;
	// AxisDrive
	void setDuty(float value) override;
	void enable(bool on) override;
};

#endif /* __cplusplus */

#endif /* DEBUG */

#endif /* INC_AXIS_SIMULATION_HPP_ */
