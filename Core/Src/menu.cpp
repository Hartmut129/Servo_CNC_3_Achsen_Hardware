/*
 * menu.cpp
 *
 *  Created on: Nov 30, 2026
 *      Author: Hartmut
 */

#include "menu.hpp"
#include <stdio.h>
#include <string.h>
#include <math.h>

extern "C"{
#include "ILI9341_Driver.h"
}
#include "lcd_text.hpp"

// display
#define MENU_LCD_ROTATION	1			// landscape 320 x 240 (3: rotated by 180 degree)
#define MENU_FONT			2			// ILI9341_Draw_String font: 8 x 16 pixels
#define MENU_CHAR_W			8
#define MENU_LCD_WIDTH		320
#define MENU_LCD_HEIGHT		240
#define MENU_LINE_CHARS		(MENU_LCD_WIDTH / MENU_CHAR_W)

// layout: border around everything, title bar and key help in the font size
#define MENU_BORDER			5			// pixels free at every edge
#define CONTENT_W			(MENU_LCD_WIDTH - 2 * MENU_BORDER)
#define HEADER_H			28			// title bar (full width, text inside the border)
#define TITLE_Y				((HEADER_H - LCD_FONT_H) / 2)
#define FOOTER_Y			(MENU_LCD_HEIGHT - MENU_BORDER - LCD_FONT_H)
#define FOOTER_CHARS		(CONTENT_W / LCD_FONT_W)
#define TITLE_CHARS			(CONTENT_W / LCD_FONT_W)
#define ROWS_TOP			(HEADER_H + MENU_BORDER)
#define ROWS_BOTTOM			(FOOTER_Y - MENU_BORDER)	// first pixel below the data rows

// scaling of the data rows
#define LABEL_GAP_CHARS		1			// between label and value
#define VALUE_SPARE_CHARS	2			// room for longer values (sign, digits)
#define VALUE_MIN_CHARS		8
#define CHAR_ASPECT			(LCD_FONT_H / LCD_FONT_W)	// cell height = 2 x width like the font
#define ROW_FILL_PERCENT	85			// character height in percent of the row pitch
#define PERCENT_INT			100
#define CHAR_W_MIN			6			// smallest readable cell (6 x 12)
#define CHAR_W_MAX			26			// largest cell (26 x 52)
#define CLEAR_BAND_LINES	24			// screen lines cleared per update() call (~11 ms)
#define MENU_REFRESH_MS		250			// value refresh interval
#define MENU_SCROLL_DIRECTION	(-1)	// encoder detents -> screen steps (-1: reversed)

// splash screen (from the signal generator menu)
#define SPLASH_FRAME		4			// yellow frame inset
#define SPLASH_BOX_X		12			// blue name box
#define SPLASH_BOX_Y0		24
#define SPLASH_BOX_Y1		84
#define SPLASH_NAME_Y		34
#define SPLASH_AXES_Y		58
#define SPLASH_BOARD_Y		98
#define SPLASH_DATE_Y		120
#define SPLASH_KNOB_Y		172			// encoder knob symbol
#define SPLASH_KNOB_R		28
#define SPLASH_MARK_HALF_W	2			// pointer of the knob
#define SPLASH_MARK_Y0		148
#define SPLASH_MARK_Y1		164
#define SPLASH_STATUS_Y		210

// colours
#define COLOUR_BACKGROUND	BLACK
#define COLOUR_TITLE		WHITE
#define COLOUR_HEADER		NAVY		// title bar
#define COLOUR_FRAME		YELLOW		// splash screen frame and knob
#define COLOUR_KNOB			DARKGREY
#define COLOUR_LABEL		LIGHTGREY
#define COLOUR_VALUE		WHITE
#define COLOUR_FOOTER		DARKGREY

// units and scaling
#define NM_PER_MM			1000000.0f
#define UM_PER_MM			1000.0f
#define UM_PER_MM_INT		1000
#define US_PER_MS			1000.0f
#define NS_PER_US			1000.0f
#define HZ_PER_KHZ			1000.0f
#define MS_PER_S			1000.0f
#define DECIMAL_BASE		10
#define MENU_MAX_DECIMALS	6			// digits after the decimal point (int32 range)

// decimal places of the displayed values
#define DIGITS_POSITION		3			// mm: 1 um
#define DIGITS_SPEED		3			// mm/s
#define DIGITS_ACCELERATION	2			// mm/s^2
#define DIGITS_DISTURBANCE	4			// duty
#define DIGITS_DUTY			3
#define DIGITS_TIME			1			// ms, us, kHz
#define DIGITS_GAIN			2			// mm/s per duty
#define DIGITS_WHOLE		0
#define DIGITS_DEVIATION_UM	1			// position uncertainty in um
#define PERCENT				100.0f

// prediction rows: step index = time / control period - 1 (step 0 ends after one period)
#define PREDICTION_SHORT_S	0.1f
#define PREDICTION_LONG_S	0.4f

static const char axis_name[MENU_AXES] = { 'X', 'Y', 'Z' };

//=========================================================================================
// text formatting (newlib nano printf has no float support)
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Draws text padded with blanks to a field width (overwrites the old content).
 * @details From the signal generator menu.
 * @param  x, y        top left corner in pixels
 * @param  color       text colour
 * @param  background  background colour
 * @param  text        text, cut at width
 * @param  width       field width in characters
 */
static void lcd_text(unsigned int x, unsigned int y, unsigned int color, unsigned int background,
					 const char* text, uint8_t width)
{
	char field[MENU_LINE_CHARS + 1];
	uint8_t i = 0;

	if (width > MENU_LINE_CHARS)
		width = MENU_LINE_CHARS;
	for (; i < width && text[i]; i++)
		field[i] = text[i];
	for (; i < width; i++)
		field[i] = ' ';
	field[i] = '\0';
	ILI9341_Draw_String(x, y, color, background, field, MENU_FONT);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Draws text horizontally centered (from the signal generator menu).
 * @param  y           top in pixels
 * @param  color       text colour
 * @param  background  background colour
 * @param  text        text, cut at one display line
 */
static void lcd_text_centered(unsigned int y, unsigned int color, unsigned int background, const char* text)
{
	uint8_t length = strlen(text);
	if (length > MENU_LINE_CHARS)
		length = MENU_LINE_CHARS;
	// left edge so that the text is in the middle of the display
	lcd_text((MENU_LCD_WIDTH - length * MENU_CHAR_W) / 2, y, color, background, text, length);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Skips the leading blanks of a right aligned value.
 * @param  text  null terminated text
 * @return pointer to the first character that is not a blank
 */
static const char* skip_blanks(const char* text)
{
	while (*text == ' ')
		text++;
	return text;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Blank between number and unit, none without unit (no trailing blank).
 * @param  unit  unit text, may be empty
 * @return " " or ""
 */
static const char* unit_separator(const char* unit)
{
	if (unit[0] == '\0')
		return "";
	return " ";
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Formats a value as fixed point decimal number with unit, right aligned in the
 *         value column.
 * @details value * 10^decimals is rounded to an integer, then printed as whole part and
 *         fraction with integer printf; values beyond +-2e9 after scaling are shown as
 *         "overflow".
 * @param  text      result, MENU_VALUE_CHARS characters
 * @param  value     number to show
 * @param  decimals  digits after the decimal point, 0 ... 6
 * @param  unit      unit text, e.g. "mm/s" (may be empty)
 */
static void format_fixed(char* text, float value, uint8_t decimals, const char* unit)
{
	char number[MENU_VALUE_CHARS];
	char fraction_text[MENU_MAX_DECIMALS + 2];		// '.', digits, '\0'
	if (decimals > MENU_MAX_DECIMALS)
		decimals = MENU_MAX_DECIMALS;
	int32_t scale = 1;
	for (uint8_t i = 0; i < decimals; i++)
		scale *= DECIMAL_BASE;

	float scaled = value * (float)scale;
	if (!isfinite(scaled) || fabsf(scaled) > (float)INT32_MAX){
		snprintf(text, MENU_VALUE_CHARS, "%*s", MENU_VALUE_CHARS - 1, "overflow");
		return;
	}
	int32_t rounded = (int32_t)lroundf(scaled);
	const char* sign = "";
	if (rounded < 0){
		sign = "-";
		rounded = -rounded;
	}
	// whole part and fraction of the fixed point number
	int32_t whole = rounded / scale;
	int32_t fraction = rounded % scale;

	// fraction digits with leading zeros, written from the last digit backwards
	fraction_text[0] = '\0';
	if (decimals > 0){
		fraction_text[0] = '.';
		for (int8_t digit = decimals; digit >= 1; digit--){
			fraction_text[digit] = (char)('0' + fraction % DECIMAL_BASE);
			fraction /= DECIMAL_BASE;
		}
		fraction_text[decimals + 1] = '\0';
	}
	snprintf(number, sizeof(number), "%s%ld%s%s%s", sign, (long)whole, fraction_text, unit_separator(unit), unit);
	snprintf(text, MENU_VALUE_CHARS, "%*s", MENU_VALUE_CHARS - 1, number);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Right aligns a text in the value column (the padding overwrites old values).
 * @param  text     result, MENU_VALUE_CHARS characters
 * @param  content  text to show
 */
static void format_text(char* text, const char* content)
{
	snprintf(text, MENU_VALUE_CHARS, "%*s", MENU_VALUE_CHARS - 1, content);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Formats an unsigned counter right aligned in the value column.
 * @param  text   result, MENU_VALUE_CHARS characters
 * @param  count  number to show
 * @param  unit   unit text (may be empty)
 */
static void format_count(char* text, uint32_t count, const char* unit)
{
	char number[MENU_VALUE_CHARS];
	snprintf(number, sizeof(number), "%lu%s%s", (unsigned long)count, unit_separator(unit), unit);
	format_text(text, number);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Index of a prediction step for a time ahead.
 * @param  seconds  time ahead
 * @return 0 ... MPC_PREDICTION_STEPS - 1
 */
static uint8_t prediction_step(float seconds)
{
	// step i ends (i + 1) control periods ahead
	int32_t step = (int32_t)lroundf(seconds / AXIS_CONTROL_PERIOD_S) - 1;
	if (step < 0)
		step = 0;
	if (step > MPC_PREDICTION_STEPS - 1)
		step = MPC_PREDICTION_STEPS - 1;
	return (uint8_t)step;
}

//=========================================================================================
// setup and input
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Binds the menu to its input devices and to the objects it displays.
 * @details No hardware access (global object); begin() starts the display.
 * @param  knob         rotary encoder with SW6
 * @param  back_button  SW1
 * @param  readout_x, readout_y, readout_z           DRO of the axes
 * @param  controller_x, controller_y, controller_z  controllers / observers of the axes
 */
Menu::Menu(Roatry_Encoder& knob, PushButton& back_button,
		   DigitalReadOut& readout_x, DigitalReadOut& readout_y, DigitalReadOut& readout_z,
		   AxisMpc& controller_x, AxisMpc& controller_y, AxisMpc& controller_z)
	: knob(knob), back_button(back_button)
{
	readout[0] = &readout_x;
	readout[1] = &readout_y;
	readout[2] = &readout_z;
	controller[0] = &controller_x;
	controller[1] = &controller_y;
	controller[2] = &controller_z;
	screen = SCREEN_POSITIONS;
	page = 0;
	draw_step = DRAW_SPLASH;
	splash_start = 0;
	clear_y = 0;
	draw_row = 0;
	row_count = 0;
	label_chars = 0;
	value_chars = 0;
	char_w = LCD_FONT_W;
	char_h = LCD_FONT_H;
	row_pitch = 0;
	last_refresh = 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Sets the display to landscape and shows the splash screen.
 * @details update() keeps the splash screen for MENU_SPLASH_MS (not blocking: the main
 *         loop and the watchdog refresh keep running), then shows the positions screen.
 * @note   Call after ILI9341_Init() and knob.begin(); takes ~100 ms (SPI transfer).
 */
void Menu::begin(){
	ILI9341_Set_Rotation(MENU_LCD_ROTATION);
	knob.setCount(0);
	screen = SCREEN_POSITIONS;
	page = 0;
	drawSplash();
	draw_step = DRAW_SPLASH;
	splash_start = HAL_GetTick();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Splash screen: frame, machine name, board, build date, encoder knob symbol.
 * @details Taken over from the signal generator menu.
 */
void Menu::drawSplash(){
	ILI9341_Fill_Screen(COLOUR_BACKGROUND);
	ILI9341_Draw_Empty_Rectangle(COLOUR_FRAME, SPLASH_FRAME, SPLASH_FRAME,
								 MENU_LCD_WIDTH - 1 - SPLASH_FRAME, MENU_LCD_HEIGHT - 1 - SPLASH_FRAME);

	ILI9341_Draw_Filled_Rectangle(COLOUR_HEADER, SPLASH_BOX_X, SPLASH_BOX_Y0,
								  MENU_LCD_WIDTH - 1 - SPLASH_BOX_X, SPLASH_BOX_Y1);
	lcd_text_centered(SPLASH_NAME_Y, COLOUR_TITLE, COLOUR_HEADER, "SERVO CNC");
	lcd_text_centered(SPLASH_AXES_Y, COLOUR_TITLE, COLOUR_HEADER, "3 Achsen");

	lcd_text_centered(SPLASH_BOARD_Y, COLOUR_LABEL, COLOUR_BACKGROUND, "NUCLEO-F446RE");
	lcd_text_centered(SPLASH_DATE_Y, COLOUR_LABEL, COLOUR_BACKGROUND, __DATE__);

	// encoder knob: filled circle, outline, pointer at the top
	ILI9341_Draw_Circle(MENU_LCD_WIDTH / 2, SPLASH_KNOB_Y, SPLASH_KNOB_R, COLOUR_KNOB, 1);
	ILI9341_Draw_Circle(MENU_LCD_WIDTH / 2, SPLASH_KNOB_Y, SPLASH_KNOB_R, COLOUR_FRAME, 0);
	ILI9341_Draw_Filled_Rectangle(COLOUR_FRAME, MENU_LCD_WIDTH / 2 - SPLASH_MARK_HALF_W, SPLASH_MARK_Y0,
								  MENU_LCD_WIDTH / 2 + SPLASH_MARK_HALF_W, SPLASH_MARK_Y1);

	lcd_text_centered(SPLASH_STATUS_Y, COLOUR_FOOTER, COLOUR_BACKGROUND, "starting ...");
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Handles the keys and draws the next row.
 * @note   Call regularly from the main loop; knob.service() and back_button.service()
 *         must be called before it. Takes at most one row (~10 ms of SPI transfer).
 */
void Menu::update(){
	if (draw_step == DRAW_SPLASH){
		if (HAL_GetTick() - splash_start >= MENU_SPLASH_MS){
			knob.getDelta();			// turns during the splash screen are dropped
			showPage(SCREEN_POSITIONS, 0);
		}
		return;
	}
	handleInput();
	drawStep();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Encoder: next / previous screen or submenu page; SW6 enter, SW1 leave.
 * @details On the screen level (page 0) the encoder moves through the seven screens; SW6
 *         opens page 1 if the screen has submenus. Inside the submenus (page >= 1) the
 *         encoder moves through the pages 1 ... count - 1; SW1 returns to page 0.
 *         Both directions wrap around.
 */
void Menu::handleInput(){
	// turning direction of the knob mapped to the scroll direction of the menu
	int32_t detents = knob.getDelta() * MENU_SCROLL_DIRECTION;
	bool enter = knob.buttonPressed();
	bool leave = back_button.pressed();

	if (page == 0){
		if (enter && pageCount(screen) > 1){
			showPage(screen, 1);
			return;
		}
		if (detents != 0){
			// screen index modulo SCREEN_COUNT, also for negative turns
			int32_t next = ((int32_t)screen + detents) % SCREEN_COUNT;
			if (next < 0)
				next += SCREEN_COUNT;
			showPage((uint8_t)next, 0);
		}
		return;
	}

	if (leave){
		showPage(screen, 0);
		return;
	}
	if (detents != 0){
		// submenu pages are 1 ... count - 1: wrap within this range
		int32_t submenus = pageCount(screen) - 1;
		int32_t next = ((int32_t)page - 1 + detents) % submenus;
		if (next < 0)
			next += submenus;
		showPage(screen, (uint8_t)(next + 1));
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Selects a page and starts drawing it from the background.
 * @param  new_screen  Screen
 * @param  new_page    0: the screen, 1 ...: submenu page
 */
void Menu::showPage(uint8_t new_screen, uint8_t new_page){
	screen = new_screen;
	page = new_page;
	draw_step = DRAW_CLEAR;
	clear_y = 0;
	draw_row = 0;
	row_count = 0;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Number of pages of a screen.
 * @param  screen_index  Screen
 * @return 1: no submenus, > 1: page 0 and the submenu pages
 */
uint8_t Menu::pageCount(uint8_t screen_index){
	if (screen_index >= SCREEN_AXIS_X && screen_index <= SCREEN_AXIS_Z)
		return AXIS_PAGES;
	if (screen_index >= SCREEN_OBSERVER_X && screen_index <= SCREEN_OBSERVER_Z)
		return OBSERVER_PAGES;
	return 1;
}

//=========================================================================================
// drawing
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Draws the next part of the page, at most one row per call.
 * @details DRAW_CLEAR   background below the title bar, CLEAR_BAND_LINES per call
 *         DRAW_LAYOUT  character size and positions of the data rows (computeLayout())
 *         DRAW_TITLE   blue title bar with name and screen number
 *         DRAW_LABELS  one label per call
 *         DRAW_FOOTER  key help
 *         DRAW_VALUES  one value per call
 *         DRAW_IDLE    waits MENU_REFRESH_MS, then DRAW_VALUES again
 */
void Menu::drawStep(){
	char label[MENU_LABEL_CHARS];
	char value[MENU_VALUE_CHARS];
	char title[MENU_TITLE_CHARS];
	char counter[MENU_TITLE_CHARS];
	char field[MENU_VALUE_CHARS];

	switch (draw_step){
		case DRAW_CLEAR: {
			// below the title bar in bands, so no call blocks the main loop for long
			if (clear_y < HEADER_H)
				clear_y = HEADER_H;
			uint16_t lines = CLEAR_BAND_LINES;
			if (clear_y + lines > MENU_LCD_HEIGHT)
				lines = MENU_LCD_HEIGHT - clear_y;
			lcd_text_fill(0, clear_y, MENU_LCD_WIDTH, lines, COLOUR_BACKGROUND);
			clear_y += lines;
			if (clear_y >= MENU_LCD_HEIGHT)
				draw_step = DRAW_LAYOUT;
			break;
		}

		case DRAW_LAYOUT:
			computeLayout();
			draw_step = DRAW_TITLE;
			break;

		case DRAW_TITLE: {
			pageTitle(title);
			snprintf(counter, sizeof(counter), "%d/%d", screen + 1, SCREEN_COUNT);
			uint8_t counter_chars = strlen(counter);
			lcd_text_fill(0, 0, MENU_LCD_WIDTH, HEADER_H, COLOUR_HEADER);
			lcd_text_draw(MENU_BORDER, TITLE_Y, title, TITLE_CHARS - counter_chars - LABEL_GAP_CHARS,
						  LCD_FONT_W, LCD_FONT_H, COLOUR_TITLE, COLOUR_HEADER);
			// screen number right aligned at the border
			lcd_text_draw(MENU_LCD_WIDTH - MENU_BORDER - counter_chars * LCD_FONT_W, TITLE_Y, counter,
						  counter_chars, LCD_FONT_W, LCD_FONT_H, COLOUR_TITLE, COLOUR_HEADER);
			draw_step = DRAW_LABELS;
			draw_row = 0;
			break;
		}

		case DRAW_LABELS:
			if (draw_row >= row_count){
				draw_step = DRAW_FOOTER;
				break;
			}
			rowText(draw_row, label, value);
			lcd_text_draw(MENU_BORDER, rowY(draw_row), label, label_chars, char_w, char_h,
						  COLOUR_LABEL, COLOUR_BACKGROUND);
			draw_row++;
			break;

		case DRAW_FOOTER:
			if (page == 0 && pageCount(screen) > 1)
				strcpy(title, "Enc: screen   SW6: details");
			else if (page == 0)
				strcpy(title, "Enc: screen");
			else
				strcpy(title, "Enc: page     SW1: back");
			lcd_text_draw(MENU_BORDER, FOOTER_Y, title, FOOTER_CHARS, LCD_FONT_W, LCD_FONT_H,
						  COLOUR_FOOTER, COLOUR_BACKGROUND);
			draw_step = DRAW_VALUES;
			draw_row = 0;
			break;

		case DRAW_VALUES:
			if (draw_row >= row_count){
				draw_step = DRAW_IDLE;
				last_refresh = HAL_GetTick();
				break;
			}
			rowText(draw_row, label, value);
			{
				const char* text = skip_blanks(value);
				if (strlen(text) > value_chars){
					showPage(screen, page);		// value outgrew its field: lay the page out again
					break;
				}
				// right aligned in the value field, the field ends at the right border
				snprintf(field, sizeof(field), "%*s", value_chars, text);
				lcd_text_draw(MENU_LCD_WIDTH - MENU_BORDER - value_chars * char_w, rowY(draw_row),
							  field, value_chars, char_w, char_h, COLOUR_VALUE, COLOUR_BACKGROUND);
			}
			draw_row++;
			break;

		default:
			if (HAL_GetTick() - last_refresh >= MENU_REFRESH_MS){
				draw_step = DRAW_VALUES;
				draw_row = 0;
			}
			break;
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Character size and row positions of the data rows of the current page.
 * @details Counts the rows and measures the longest label and value (without the padding
 *         blanks). Columns = label + gap + value field (longest value + spare, at least
 *         VALUE_MIN_CHARS). The cell width is the largest that fits
 *           - the columns into the content width (display minus 2 borders) and
 *           - a cell height of ROW_FILL_PERCENT of the row pitch (rows spread evenly over
 *             the space between title bar and key help),
 *         limited to CHAR_W_MIN ... CHAR_W_MAX; the height is CHAR_ASPECT x the width.
 */
void Menu::computeLayout(){
	char label[MENU_LABEL_CHARS];
	char value[MENU_VALUE_CHARS];
	uint8_t longest_value = 0;

	label_chars = 0;
	row_count = 0;
	while (row_count < MENU_ROWS && rowText(row_count, label, value)){
		uint8_t label_length = strlen(label);
		uint8_t value_length = strlen(skip_blanks(value));
		if (label_length > label_chars)
			label_chars = label_length;
		if (value_length > longest_value)
			longest_value = value_length;
		row_count++;
	}

	value_chars = longest_value + VALUE_SPARE_CHARS;
	if (value_chars < VALUE_MIN_CHARS)
		value_chars = VALUE_MIN_CHARS;
	if (value_chars > MENU_VALUE_CHARS - 1)
		value_chars = MENU_VALUE_CHARS - 1;

	uint8_t rows = row_count;
	if (rows == 0)
		rows = 1;
	row_pitch = (ROWS_BOTTOM - ROWS_TOP) / rows;

	// widest cell that fits the columns into the content width
	uint16_t columns = label_chars + LABEL_GAP_CHARS + value_chars;
	uint16_t width_limit = CONTENT_W / columns;
	// widest cell whose height (CHAR_ASPECT x width) fills ROW_FILL_PERCENT of the pitch
	uint16_t height_limit = (uint32_t)row_pitch * ROW_FILL_PERCENT / PERCENT_INT / CHAR_ASPECT;

	uint16_t width = width_limit;
	if (height_limit < width)
		width = height_limit;
	if (width > CHAR_W_MAX)
		width = CHAR_W_MAX;
	if (width < CHAR_W_MIN)
		width = CHAR_W_MIN;
	char_w = (uint8_t)width;
	char_h = (uint8_t)(width * CHAR_ASPECT);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Top pixel row of a data row: rows spread evenly, characters centered in the pitch.
 * @param  row  0 ... row_count - 1
 * @return y in pixels
 */
uint16_t Menu::rowY(uint8_t row){
	return ROWS_TOP + row * row_pitch + (row_pitch - char_h) / 2;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Title of the current page: name and submenu name (the screen number is drawn
 *         separately at the right end of the title bar).
 * @param  title  result, MENU_TITLE_CHARS characters
 */
void Menu::pageTitle(char* title){
	static const char* const axis_pages[AXIS_PAGES] = { "", " > DRO signal" };
	static const char* const observer_pages[OBSERVER_PAGES] = { "", " > Uncertainty", " > Prediction", " > Model" };

	if (screen == SCREEN_POSITIONS){
		strcpy(title, "Positions");
		return;
	}
	if (screen <= SCREEN_AXIS_Z){
		uint8_t axis = screen - SCREEN_AXIS_X;
		snprintf(title, MENU_TITLE_CHARS, "Axis %c%s", axis_name[axis], axis_pages[page]);
		return;
	}
	uint8_t axis = screen - SCREEN_OBSERVER_X;
	snprintf(title, MENU_TITLE_CHARS, "Observer %c%s", axis_name[axis], observer_pages[page]);
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Label and value of one row of the current page.
 * @param  row    0 ... MENU_ROWS - 1
 * @param  label  result, MENU_LABEL_CHARS characters
 * @param  value  result, MENU_VALUE_CHARS characters, right aligned
 * @return false: the page has no such row (end of the page)
 */
bool Menu::rowText(uint8_t row, char* label, char* value){
	if (screen == SCREEN_POSITIONS)
		return positionsRow(row, label, value);

	if (screen <= SCREEN_AXIS_Z){
		uint8_t axis = screen - SCREEN_AXIS_X;
		if (page == AXIS_SIGNAL)
			return signalRow(axis, row, label, value);
		return axisRow(axis, row, label, value);
	}

	uint8_t axis = screen - SCREEN_OBSERVER_X;
	switch (page){
		case OBSERVER_UNCERTAINTY:
			return uncertaintyRow(axis, row, label, value);
		case OBSERVER_PREDICTION:
			return predictionRow(axis, row, label, value);
		case OBSERVER_MODEL:
			return modelRow(axis, row, label, value);
		default:
			return observerRow(axis, row, label, value);
	}
}

//=========================================================================================
// page contents
//=========================================================================================

//-----------------------------------------------------------------------------------------
/**
 * @brief  Screen 1: position of X, Y, Z, "no DRO" without caliper data.
 * @param  row    0 ... 2 = X, Y, Z
 * @param  label  result
 * @param  value  result
 * @return false after the last row
 */
bool Menu::positionsRow(uint8_t row, char* label, char* value){
	if (row >= MENU_AXES)
		return false;
	snprintf(label, MENU_LABEL_CHARS, "%c", axis_name[row]);
	if (!readout[row]->isConnected()){
		format_text(value, "no DRO");
		return true;
	}
	format_fixed(value, (float)readout[row]->getPositionNm() / NM_PER_MM, DIGITS_POSITION, "mm");
	return true;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Screens 2 - 4: position, speed, acceleration and DRO state of one axis.
 * @param  axis   0 ... 2
 * @param  row    row index
 * @param  label  result
 * @param  value  result
 * @return false after the last row
 */
bool Menu::axisRow(uint8_t axis, uint8_t row, char* label, char* value){
	DigitalReadOut* dro = readout[axis];
	static const char* const protocol_name[] = { "24 bit", "48 bit", "Digimatic", "auto" };

	switch (row){
		case 0:
			strcpy(label, "Position");
			format_fixed(value, (float)dro->getPositionNm() / NM_PER_MM, DIGITS_POSITION, "mm");
			return true;
		case 1:
			strcpy(label, "Speed");
			format_fixed(value, (float)dro->getSpeedUmPerS() / UM_PER_MM, DIGITS_SPEED, "mm/s");
			return true;
		case 2:
			strcpy(label, "Acceleration");
			format_fixed(value, (float)dro->getAccelerationUmPerS2() / UM_PER_MM, DIGITS_ACCELERATION, "mm/s2");
			return true;
		case 3:
			strcpy(label, "DRO");
			if (dro->isConnected())
				format_text(value, "connected");
			else
				format_text(value, "no data");
			return true;
		case 4:
			strcpy(label, "Protocol");
			format_text(value, protocol_name[dro->getProtocol()]);
			return true;
		case 5:
			strcpy(label, "Caliper unit");
			if (dro->isInch())
				format_text(value, "inch");
			else
				format_text(value, "mm");
			return true;
		case 6:
			strcpy(label, "Cycle time");
			if (dro->isCycleCalibrated())
				format_fixed(value, (float)dro->getCycleUs() / US_PER_MS, DIGITS_TIME, "ms");
			else
				format_text(value, "measuring");
			return true;
		default:
			return false;
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Submenu "DRO signal": measured clock timing and frame counters of one axis.
 * @param  axis   0 ... 2
 * @param  row    row index
 * @param  label  result
 * @param  value  result
 * @return false after the last row
 */
bool Menu::signalRow(uint8_t axis, uint8_t row, char* label, char* value){
	DigitalReadOut* dro = readout[axis];

	switch (row){
		case 0:
			strcpy(label, "Clock");
			format_fixed(value, (float)dro->getClockHz() / HZ_PER_KHZ, DIGITS_TIME, "kHz");
			return true;
		case 1:
			strcpy(label, "Clock pulse");
			format_fixed(value, (float)dro->getPulseNs() / NS_PER_US, DIGITS_TIME, "us");
			return true;
		case 2:
			strcpy(label, "Frame time");
			format_count(value, dro->getFrameUs(), "us");
			return true;
		case 3:
			strcpy(label, "Idle time");
			format_fixed(value, (float)dro->getIdleUs() / US_PER_MS, DIGITS_TIME, "ms");
			return true;
		case 4:
			strcpy(label, "Valid frames");
			format_count(value, dro->getFrameCount(), "");
			return true;
		case 5:
			strcpy(label, "Rejected frames");
			format_count(value, dro->getErrorCount(), "");
			return true;
		default:
			return false;
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Screens 5 - 7: controller mode and the estimated states of one axis.
 * @param  axis   0 ... 2
 * @param  row    row index
 * @param  label  result
 * @param  value  result
 * @return false after the last row
 */
bool Menu::observerRow(uint8_t axis, uint8_t row, char* label, char* value){
	AxisMpc* mpc = controller[axis];

	switch (row){
		case 0:
			strcpy(label, "Mode");
			if (!mpc->isRunning())
				format_text(value, "stopped");
			else if (mpc->isDroLost())
				format_text(value, "DRO lost");
			else if (mpc->isParked())
				format_text(value, "parked");
			else
				format_text(value, "control");
			return true;
		case 1:
			strcpy(label, "Position");
			format_fixed(value, mpc->getPositionEstimate(), DIGITS_POSITION, "mm");
			return true;
		case 2:
			strcpy(label, "Speed");
			format_fixed(value, mpc->getSpeedEstimate(), DIGITS_SPEED, "mm/s");
			return true;
		case 3:
			strcpy(label, "Acceleration");
			format_fixed(value, mpc->getAccelerationEstimate(), DIGITS_ACCELERATION, "mm/s2");
			return true;
		case 4:
			strcpy(label, "Disturbance");
			format_fixed(value, mpc->getDisturbance(), DIGITS_DISTURBANCE, "duty");
			return true;
		case 5:
			strcpy(label, "Duty");
			format_fixed(value, mpc->getDuty(), DIGITS_DUTY, "");
			return true;
		default:
			return false;
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Submenu "Uncertainty": standard deviation of each observer state estimate.
 * @param  axis   0 ... 2
 * @param  row    row index
 * @param  label  result
 * @param  value  result
 * @return false after the last row
 */
bool Menu::uncertaintyRow(uint8_t axis, uint8_t row, char* label, char* value){
	AxisMpc* mpc = controller[axis];

	switch (row){
		case 0:
			strcpy(label, "Position sd");
			format_fixed(value, mpc->getStateDeviation(AXIS_STATE_POSITION) * UM_PER_MM, DIGITS_DEVIATION_UM, "um");
			return true;
		case 1:
			strcpy(label, "Speed sd");
			format_fixed(value, mpc->getStateDeviation(AXIS_STATE_SPEED), DIGITS_SPEED, "mm/s");
			return true;
		case 2:
			strcpy(label, "Disturbance sd");
			format_fixed(value, mpc->getStateDeviation(AXIS_STATE_DISTURBANCE), DIGITS_DISTURBANCE, "duty");
			return true;
		default:
			return false;
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Submenu "Prediction": predicted position, speed, acceleration in 0.1 and 0.4 s.
 * @param  axis   0 ... 2
 * @param  row    row index
 * @param  label  result
 * @param  value  result
 * @return false after the last row
 */
bool Menu::predictionRow(uint8_t axis, uint8_t row, char* label, char* value){
	AxisMpc* mpc = controller[axis];
	uint8_t short_step = prediction_step(PREDICTION_SHORT_S);
	uint8_t long_step = prediction_step(PREDICTION_LONG_S);

	switch (row){
		case 0:
			strcpy(label, "Pos   +0.1 s");
			format_fixed(value, mpc->getPredictedPosition(short_step), DIGITS_POSITION, "mm");
			return true;
		case 1:
			strcpy(label, "Pos   +0.4 s");
			format_fixed(value, mpc->getPredictedPosition(long_step), DIGITS_POSITION, "mm");
			return true;
		case 2:
			strcpy(label, "Speed +0.1 s");
			format_fixed(value, mpc->getPredictedSpeed(short_step), DIGITS_SPEED, "mm/s");
			return true;
		case 3:
			strcpy(label, "Speed +0.4 s");
			format_fixed(value, mpc->getPredictedSpeed(long_step), DIGITS_SPEED, "mm/s");
			return true;
		case 4:
			strcpy(label, "Accel +0.1 s");
			format_fixed(value, mpc->getPredictedAcceleration(short_step), DIGITS_ACCELERATION, "mm/s2");
			return true;
		case 5:
			strcpy(label, "Accel +0.4 s");
			format_fixed(value, mpc->getPredictedAcceleration(long_step), DIGITS_ACCELERATION, "mm/s2");
			return true;
		default:
			return false;
	}
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Submenu "Model": the axis parameters the observer and the controller use.
 * @param  axis   0 ... 2
 * @param  row    row index
 * @param  label  result
 * @param  value  result
 * @return false after the last row
 */
bool Menu::modelRow(uint8_t axis, uint8_t row, char* label, char* value){
	const AxisParameters* parameters = controller[axis]->getParameters();

	switch (row){
		case 0:
			strcpy(label, "Parameters");
			if (parameters->identified)
				format_text(value, "identified");
			else
				format_text(value, "default");
			return true;
		case 1:
			strcpy(label, "Gain +");
			format_fixed(value, parameters->gain_positive, DIGITS_GAIN, "mm/s/duty");
			return true;
		case 2:
			strcpy(label, "Gain -");
			format_fixed(value, parameters->gain_negative, DIGITS_GAIN, "mm/s/duty");
			return true;
		case 3:
			strcpy(label, "Coulomb + / -");
			{
				char both[MENU_VALUE_CHARS];
				// both friction values in one row: duty in percent
				snprintf(both, sizeof(both), "%ld / %ld %%",
						 lroundf(parameters->coulomb_positive * PERCENT),
						 lroundf(parameters->coulomb_negative * PERCENT));
				format_text(value, both);
			}
			return true;
		case 4:
			strcpy(label, "Breakaway + / -");
			{
				char both[MENU_VALUE_CHARS];
				snprintf(both, sizeof(both), "%ld / %ld %%",
						 lroundf(parameters->breakaway_positive * PERCENT),
						 lroundf(parameters->breakaway_negative * PERCENT));
				format_text(value, both);
			}
			return true;
		case 5:
			strcpy(label, "Time constant");
			format_fixed(value, parameters->time_constant * MS_PER_S, DIGITS_TIME, "ms");
			return true;
		case 6:
			strcpy(label, "Backlash");
			format_fixed(value, parameters->backlash * UM_PER_MM, DIGITS_WHOLE, "um");
			return true;
		case 7:
			strcpy(label, "Motor polarity");
			if (parameters->direction > 0)
				format_text(value, "normal");
			else
				format_text(value, "reversed");
			return true;
		default:
			return false;
	}
}
