/*
 * lcd_text.hpp
 *
 *  Created on: Nov 30, 2026
 *      Author: Hartmut
 *
 *  Scaled text on the ILI9341: the 8 x 16 font of the display driver (characters.h)
 *  stretched to any character cell size (nearest neighbour), e.g. 25 x 50 pixels for
 *  three large position rows or 9 x 18 for a page with eight rows.
 *
 *  The whole text field is one address window of the display; the pixels go directly
 *  to the SPI1 data register (polling, no HAL call per byte), which is ~10 times faster
 *  than ILI9341_Draw_String. The display driver itself is not changed: its address and
 *  data / command functions are used, SPI1 keeps the driver's settings.
 */

#ifndef INC_LCD_TEXT_HPP_
#define INC_LCD_TEXT_HPP_

#include <stdint.h>

#define LCD_FONT_W			8		// pixels of a character of the font (chars16)
#define LCD_FONT_H			16

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Draws a text field with scaled characters.
 * @details The field is `chars` cells wide; the text is cut or padded with blanks, so the
 *         field always overwrites its old content completely.
 * @param  x, y        top left corner in pixels
 * @param  text        null terminated text
 * @param  chars       field width in characters
 * @param  char_w      width of one character cell in pixels (LCD_FONT_W = original size)
 * @param  char_h      height of one character cell in pixels
 * @param  colour      text colour (RGB565)
 * @param  background  background colour (RGB565)
 */
void lcd_text_draw(uint16_t x, uint16_t y, const char* text, uint8_t chars,
				   uint8_t char_w, uint8_t char_h, uint16_t colour, uint16_t background);

/**
 * @brief  Fills a rectangle with one colour (fast replacement of ILI9341_Fill_Screen /
 *         ILI9341_Draw_Filled_Rectangle: one address window, direct SPI register access).
 * @param  x, y           top left corner in pixels
 * @param  width, height  size in pixels
 * @param  colour         RGB565
 */
void lcd_text_fill(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t colour);

#ifdef __cplusplus
}
#endif

#endif /* INC_LCD_TEXT_HPP_ */
