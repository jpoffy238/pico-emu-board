#ifndef PICO_BOARD_LCD_I2C_H
#define PICO_BOARD_LCD_I2C_H

#include <stdbool.h>
#include <stdint.h>

#include "hardware/i2c.h"

/* Real hardware_i2c-backed implementation of the PCF8574-over-HD44780
 * protocol - the C port of the already hardware-validated MicroPython
 * driver (pico-emu-common/pico_lcd_test.py). Same command constants, same
 * real HD44780 datasheet timing minimums (not the Pi-era sleep(0.0001)
 * values that only "worked" by accident of Linux's own i2c-dev overhead -
 * see that file's own comments for the full story). This is the real
 * LcdBackend for pico_emu's LcdDevice (pico-emu-common/lcd_device.h). */
typedef struct {
	i2c_inst_t *i2c;
	uint8_t addr;
	bool backlight_on;
	/* false once any I2C write failed (no ACK) - e.g. no LCD attached - so
	 * a caller can stop spending milliseconds per character on a display
	 * that isn't there. */
	bool ok;
	/* Where the HD44780's own auto-incrementing cursor is, as far as this
	 * driver knows (-1 = unknown), so a write to the next column needs no
	 * new address command. */
	int8_t cur_line;
	int8_t cur_col;
} LcdI2c;

/* Columns per row - only used to know when auto-increment runs off the end
 * of a row (this driver is for the 20x2 module; 16x2 would need 16). */
#define LCD_I2C_COLS 20

/* Configures sda_gpio/scl_gpio for I2C, brings up the I2C peripheral, and
 * runs the HD44780 4-bit-mode reset handshake. Call clock_init() first. */
void lcd_i2c_init(LcdI2c *lcd, i2c_inst_t *i2c, uint8_t addr, uint sda_gpio, uint scl_gpio);

/* LcdBackend.write_char signature (see pico_emu/lcd_device.h) - ctx must be
 * a pointer to an already-initialized LcdI2c. line is 0-based (0 = first
 * row); col is 0-based. Sets the cursor address whenever the write is not
 * a continuation of the previous one (always for col 0), so both streaming
 * a string and updating one isolated character work. */
void lcd_i2c_write_char(void *ctx, uint8_t line, uint8_t col, char c);

#endif
