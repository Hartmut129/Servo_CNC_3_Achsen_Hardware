/*
 * menu.hpp
 *
 *  Created on: Nov 30, 2026
 *      Author: Hartmut
 *
 *  Menu of the 3 axis CNC on the ILI9341 display (landscape 320 x 240, font 8 x 16:
 *  40 characters x 15 lines: title, up to MENU_ROWS data rows, key help)
 *
 *  screens (encoder turns from one to the next, wraps around):
 *    1      Positions      X, Y, Z position and DRO state
 *    2 - 4  Axis X/Y/Z     position, speed, acceleration, DRO protocol and cycle time
 *             submenu      DRO signal: clock, pulse, frame / idle time, frame counters
 *    5 - 7  Observer X/Y/Z controller mode, estimated position, speed, acceleration,
 *                          disturbance, duty
 *             submenus     Uncertainty: standard deviation of each state estimate
 *                          Prediction:  position, speed, acceleration in 0.1 / 0.4 s
 *                          Model:       identified axis parameters
 *
 *  keys:  encoder   next / previous screen, inside a submenu next / previous submenu
 *         SW6       enter the submenus of the screen (only screens that have some)
 *         SW1       leave the submenus, back to the screen
 *
 *  start: splash screen for MENU_SPLASH_MS (not blocking), then screen 1
 *
 *  layout: 5 px border; title bar and key help in the 8 x 16 font, the data rows are
 *  scaled (lcd_text.hpp) so they fill the space between: the character size follows
 *  from the longest label + value and the number of rows of the page (three position
 *  rows get 25 x 50 pixel characters). A value that outgrows its field re-lays the page.
 *
 *  drawing: update() draws at most one row per call (up to ~25 ms for the largest
 *  characters): after a screen change the background, title, labels, then the values;
 *  the values are refreshed every MENU_REFRESH_MS. The main loop stays responsive.
 */

#ifndef INC_MENU_HPP_
#define INC_MENU_HPP_

#include "pushbutton.hpp"
#include "encoder.hpp"
#include "digital_read_out.hpp"
#include "axis_mpc.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define MENU_AXES			3		// X, Y, Z
#define MENU_ROWS			10		// data rows per page
#define MENU_LABEL_CHARS	17		// label column incl. '\0'
#define MENU_VALUE_CHARS	21		// value column incl. '\0'
#define MENU_TITLE_CHARS	41		// one display line incl. '\0'
#define MENU_SPLASH_MS		2000	// splash screen after begin()

/**
 * @brief  Status display of the axes: positions, axis details and observer states.
 * @details Shows seven screens (see the top of this file); screens with more data than
 *         fits on the display have submenus (pages). The encoder selects the screen or,
 *         inside the submenus, the page; SW6 enters the submenus, SW1 leaves them.
 *         The values are read from the DigitalReadOut and AxisMpc objects of the axes,
 *         the menu itself changes nothing on the machine.
 *         update() is called from the main loop; it handles the keys and draws one row
 *         per call. begin() sets the display orientation and shows the splash screen,
 *         after MENU_SPLASH_MS update() continues with screen 1.
 */
class Menu{
private:
	enum Screen {
		SCREEN_POSITIONS,
		SCREEN_AXIS_X,				// SCREEN_AXIS_X + axis index
		SCREEN_AXIS_Y,
		SCREEN_AXIS_Z,
		SCREEN_OBSERVER_X,			// SCREEN_OBSERVER_X + axis index
		SCREEN_OBSERVER_Y,
		SCREEN_OBSERVER_Z,
		SCREEN_COUNT
	};
	enum AxisPage { AXIS_MAIN, AXIS_SIGNAL, AXIS_PAGES };
	enum ObserverPage { OBSERVER_MAIN, OBSERVER_UNCERTAINTY, OBSERVER_PREDICTION, OBSERVER_MODEL, OBSERVER_PAGES };
	enum DrawStep { DRAW_SPLASH, DRAW_CLEAR, DRAW_LAYOUT, DRAW_TITLE, DRAW_LABELS, DRAW_FOOTER, DRAW_VALUES, DRAW_IDLE };

	Roatry_Encoder& knob;			// screen / page selection, SW6: enter
	PushButton& back_button;		// SW1: leave the submenus
	DigitalReadOut* readout[MENU_AXES];
	AxisMpc* controller[MENU_AXES];

	uint8_t screen;					// Screen
	uint8_t page;					// 0: the screen itself, 1 ...: submenu pages
	DrawStep draw_step;
	uint16_t clear_y;				// next band to clear in DRAW_CLEAR
	uint8_t draw_row;				// next row to draw in DRAW_LABELS / DRAW_VALUES
	uint8_t row_count;				// rows of the current page
	uint8_t label_chars;			// layout of the data rows, set by computeLayout()
	uint8_t value_chars;			// value field width in characters
	uint8_t char_w;					// character cell of the data rows in pixels
	uint8_t char_h;
	uint16_t row_pitch;				// pixels from one row to the next
	uint32_t last_refresh;			// HAL_GetTick() of the last value refresh
	uint32_t splash_start;			// HAL_GetTick() when the splash screen was drawn

	void drawSplash();
	void handleInput();
	void showPage(uint8_t new_screen, uint8_t new_page);
	void drawStep();
	void computeLayout();
	uint16_t rowY(uint8_t row);
	uint8_t pageCount(uint8_t screen_index);
	void pageTitle(char* title);
	bool rowText(uint8_t row, char* label, char* value);

	bool positionsRow(uint8_t row, char* label, char* value);
	bool axisRow(uint8_t axis, uint8_t row, char* label, char* value);
	bool signalRow(uint8_t axis, uint8_t row, char* label, char* value);
	bool observerRow(uint8_t axis, uint8_t row, char* label, char* value);
	bool uncertaintyRow(uint8_t axis, uint8_t row, char* label, char* value);
	bool predictionRow(uint8_t axis, uint8_t row, char* label, char* value);
	bool modelRow(uint8_t axis, uint8_t row, char* label, char* value);
protected:
public:
	Menu(Roatry_Encoder& knob, PushButton& back_button,
		 DigitalReadOut& readout_x, DigitalReadOut& readout_y, DigitalReadOut& readout_z,
		 AxisMpc& controller_x, AxisMpc& controller_y, AxisMpc& controller_z);
	void begin();
	void update();
};



#ifdef __cplusplus
}
#endif

#endif /* INC_MENU_HPP_ */
