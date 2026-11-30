/*
 * axis_identification.hpp
 *
 *  Created on: Nov 29, 2026
 *      Author: Hartmut
 *
 *  Automatic test of an axis in small steps, determines the AxisParameters of the model
 *  only the DRO is used as sensor (frames every ~300 ms, 0.01 mm)
 *
 *  1. breakaway: duty is raised in IDENT_DUTY_STEP steps, each held for 2 DRO frames,
 *     until the slide moves IDENT_MOVE_MM -> breakaway duty and the direction of the
 *     motor polarity; then the same in the other direction
 *  2. speed levels: duty = breakaway + n * IDENT_LEVEL_STEP, per level 4 runs:
 *     +, +, -, - (in DRO direction), each from rest, IDENT_RUN_FRAMES frames long
 *     a line through the frames after the first one gives per run
 *        speed  v   (slope)
 *        delay  td  (time the line crosses the start position after the step)
 *     after each level the axis returns to the start position; levels until a speed
 *     of IDENT_TEST_SPEED or IDENT_MAX_LEVELS levels
 *  3. evaluation:
 *     gain, Coulomb friction per direction:  |v| = gain * (duty - coulomb)  (line fit)
 *     time constant:  mean td of the runs in the same direction as the previous motion
 *     backlash:       v * (td reversed run - td same direction run), mean
 *
 *  travel: within +- travel_limit mm of the start position (default 20 mm),
 *  a run ends early when it would leave it. Duration ~1 minute at 300 ms DRO cycle.
 *  call update() every AXIS_CONTROL_PERIOD_S, it drives the motor itself
 *  simulated: gain, Coulomb friction exact, time constant within ~5 %, backlash ~3 %
 */

#ifndef INC_AXIS_IDENTIFICATION_HPP_
#define INC_AXIS_IDENTIFICATION_HPP_

#include "axis_model.hpp"
#include "axis_drive.hpp"
#include "position_sensor.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define IDENT_MAX_LEVELS		6
#define IDENT_RUNS_PER_LEVEL	4		// +, +, -, -
#define IDENT_RUN_FRAMES		5		// DRO frames per run, the first one is skipped

enum IdentState {
	IDENT_IDLE,
	IDENT_WAIT_REST,
	IDENT_BREAKAWAY,
	IDENT_RUN,
	IDENT_RETURN,
	IDENT_DONE,
	IDENT_FAILED
};

enum IdentError {
	IDENT_OK,
	IDENT_ERROR_NO_MOVEMENT,		// max duty without movement: motor / bridge / DRO?
	IDENT_ERROR_DRO_LOST,
	IDENT_ERROR_DIRECTION,			// both duty signs moved the same direction
	IDENT_ERROR_TRAVEL,				// travel limit too small for the runs
	IDENT_ERROR_INCONSISTENT,		// fit gave gain <= 0 or negative friction
	IDENT_ERROR_ABORTED
};

/**
 * @brief  Determines the AxisParameters of an axis by an automatic test in small steps.
 * @details start(travel) begins the test at the current position, update() must then be
 *         called every AXIS_CONTROL_PERIOD_S; it drives the motor itself through the
 *         AxisDrive and reads the PositionSensor. isBusy() is true while it runs,
 *         getState() / getError() give the outcome, getResult() the parameters for
 *         AxisMpc::configure(). abort() stops the test and switches the drive off.
 *         The procedure (breakaway search, speed levels, evaluation) is described at the
 *         top of this file.
 */
class AxisIdentification{
private:
	/// result of one run
	typedef struct {
		uint8_t level;
		int8_t sign;				// DRO direction +1 / -1
		bool reversed;				// direction differs from the motion before
		bool valid;					// enough frames for the line fit
		float duty;					// magnitude
		float speed;				// mm/s, signed
		float delay;				// s
	} RunResult;

	PositionSensor& sensor;
	AxisDrive& drive;
	AxisParameters result;
	IdentState state;
	IdentState after_rest;			// IDENT_BREAKAWAY or IDENT_RUN
	IdentError error;
	float travel_limit;

	float home;						// start position, mm
	float position;					// last DRO position, mm
	uint32_t frame;					// last DRO frame number
	int8_t last_motion;				// DRO direction of the last movement

	// rest detection
	uint32_t rest_frame;
	float rest_position;

	// breakaway
	int8_t breakaway_test;			// +1: first test (raw duty +), -1: second test
	float breakaway_duty;
	uint32_t step_frame;
	float step_position;

	// runs
	uint8_t level;
	uint8_t run_index;
	int8_t run_sign;
	float run_duty;					// magnitude
	float run_output;				// signed raw duty
	bool run_reversed;
	float step_start_position;
	uint32_t step_start_ticks;
	float sample_time[IDENT_RUN_FRAMES];
	float sample_offset[IDENT_RUN_FRAMES];
	uint8_t sample_count;
	RunResult runs[IDENT_MAX_LEVELS * IDENT_RUNS_PER_LEVEL];
	uint8_t run_count;

	float output;					// raw duty to the drive

	void fail(IdentError reason);
	void waitRest(IdentState next);
	void startBreakaway(int8_t test);
	void startRun();
	void finishRun();
	void evaluate();
	float breakawayFor(int8_t sign);
protected:
public:
	AxisIdentification(PositionSensor& sensor, AxisDrive& drive);
	void start(float travel_limit_mm);
	void abort();
	void update();						// every AXIS_CONTROL_PERIOD_S

	IdentState getState();
	IdentError getError();
	bool isBusy();
	const AxisParameters* getResult();	// valid when getState() == IDENT_DONE
	uint8_t getLevel();					// progress
};



#ifdef __cplusplus
}
#endif

#endif /* INC_AXIS_IDENTIFICATION_HPP_ */
