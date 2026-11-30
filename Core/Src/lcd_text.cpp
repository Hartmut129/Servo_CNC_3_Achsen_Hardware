/*
 * lcd_text.cpp
 *
 *  Created on: Nov 30, 2026
 *      Author: Hartmut
 */

#include "lcd_text.hpp"
#include "main.h"

extern "C"{
#include "ILI9341_Driver.h"
#include "characters.h"		// chars16: 8 x 16 font of the display driver

// global functions of ILI9341_Driver.c that its header does not declare
void ILI9341_Set_Address(unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2);
void ILI9341_SPI_Send(unsigned char data);
}

#define LCD_FIRST_CHAR		0x20		// chars16 starts with ' '
#define LCD_LAST_CHAR		0x7E		// '~'
#define LCD_MEMORY_WRITE	0x2C		// ILI9341 command: pixel data follows
#define LCD_BYTE_BITS		8
#define LCD_FONT_MSB		7			// bit of the leftmost pixel in a font row byte

//-----------------------------------------------------------------------------------------
/**
 * @brief  Sends one byte on SPI1 by register access (waits for a free transmit buffer).
 * @details In 2 line mode the received bytes are not read; the overrun flag this sets is
 *         cleared by spi_finish().
 * @param  data  byte to send
 */
static inline void spi_write(uint8_t data)
{
	while ((SPI1->SR & SPI_SR_TXE) == 0)
		;
	*(volatile uint8_t*)&SPI1->DR = data;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Waits until the last byte is on the line, clears the overrun flag.
 * @details The data / command pin may only change after the transfer is complete; the
 *         overrun flag would otherwise be left for the next HAL transfer.
 */
static void spi_finish(void)
{
	while ((SPI1->SR & SPI_SR_TXE) == 0)
		;
	while (SPI1->SR & SPI_SR_BSY)
		;
	// reading DR, then SR clears the overrun flag (reference manual sequence)
	volatile uint32_t clear = SPI1->DR;
	clear = SPI1->SR;
	(void)clear;
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Fills a rectangle with one colour.
 * @details One address window, then width * height pixels of the same colour written
 *         directly to the SPI data register.
 * @param  x, y           top left corner in pixels
 * @param  width, height  size in pixels (0: nothing)
 * @param  colour         RGB565
 * @note   ~1.4 us per pixel pair of bytes at 11.25 MHz: 320 x 24 pixels ~ 11 ms.
 */
void lcd_text_fill(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t colour)
{
	if (width == 0 || height == 0)
		return;
	ILI9341_Set_Address(x, y, x + width - 1, y + height - 1);
	DC_COMMAND;
	ILI9341_SPI_Send(LCD_MEMORY_WRITE);
	DC_DATA;

	uint8_t colour_high = colour >> LCD_BYTE_BITS;
	uint8_t colour_low = colour & UINT8_MAX;
	uint32_t pixels = (uint32_t)width * height;
	for (uint32_t pixel = 0; pixel < pixels; pixel++){
		spi_write(colour_high);
		spi_write(colour_low);
	}
	spi_finish();
}
//-----------------------------------------------------------------------------------------
/**
 * @brief  Draws a text field with scaled characters (see lcd_text.hpp).
 * @details One address window covers the field (chars * char_w x char_h pixels). It is
 *         filled row by row: for every pixel the font pixel at the scaled position
 *         (nearest neighbour) selects text or background colour.
 * @param  x, y        top left corner in pixels
 * @param  text        null terminated text
 * @param  chars       field width in characters
 * @param  char_w      width of one character cell in pixels
 * @param  char_h      height of one character cell in pixels
 * @param  colour      text colour (RGB565)
 * @param  background  background colour (RGB565)
 * @note   Takes ~2 * chars * char_w * char_h / 11.25 MHz * 8, e.g. 12 characters of
 *         25 x 50 pixels: ~25 ms.
 */
void lcd_text_draw(uint16_t x, uint16_t y, const char* text, uint8_t chars,
				   uint8_t char_w, uint8_t char_h, uint16_t colour, uint16_t background)
{
	if (chars == 0 || char_w == 0 || char_h == 0)
		return;

	// font index of every cell: the text, blanks after its end, unknown characters as blank
	uint8_t glyph[UINT8_MAX];
	bool ended = false;
	for (uint8_t cell = 0; cell < chars; cell++){
		char character = ' ';
		if (!ended && text[cell] == '\0')
			ended = true;
		if (!ended)
			character = text[cell];
		if (character < LCD_FIRST_CHAR || character > LCD_LAST_CHAR)
			character = ' ';
		glyph[cell] = (uint8_t)(character - LCD_FIRST_CHAR);
	}

	uint16_t width = (uint16_t)chars * char_w;
	ILI9341_Set_Address(x, y, x + width - 1, y + char_h - 1);
	DC_COMMAND;
	ILI9341_SPI_Send(LCD_MEMORY_WRITE);
	DC_DATA;

	uint8_t colour_high = colour >> LCD_BYTE_BITS;
	uint8_t colour_low = colour & UINT8_MAX;
	uint8_t background_high = background >> LCD_BYTE_BITS;
	uint8_t background_low = background & UINT8_MAX;

	for (uint16_t pixel_row = 0; pixel_row < char_h; pixel_row++){
		// font row of this pixel row: scaled down from char_h to LCD_FONT_H rows
		uint8_t font_row = (uint8_t)(pixel_row * LCD_FONT_H / char_h);
		for (uint8_t cell = 0; cell < chars; cell++){
			uint8_t bits = chars16[glyph[cell]][font_row];
			for (uint8_t pixel_column = 0; pixel_column < char_w; pixel_column++){
				// font column of this pixel column, the leftmost pixel is the MSB
				uint8_t font_column = (uint8_t)(pixel_column * LCD_FONT_W / char_w);
				if ((bits >> (LCD_FONT_MSB - font_column)) & 1){
					spi_write(colour_high);
					spi_write(colour_low);
				}
				else {
					spi_write(background_high);
					spi_write(background_low);
				}
			}
		}
	}
	spi_finish();
}
