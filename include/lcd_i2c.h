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
} LcdI2c;

/* Configures sda_gpio/scl_gpio for I2C, brings up the I2C peripheral, and
 * runs the HD44780 4-bit-mode reset handshake. Call clock_init() first. */
void lcd_i2c_init(LcdI2c *lcd, i2c_inst_t *i2c, uint8_t addr, uint sda_gpio, uint scl_gpio);

/* LcdBackend.write_char signature (see pico_emu/lcd_device.h) - ctx must be
 * a pointer to an already-initialized LcdI2c. line is 0-based (0 = first
 * row); col is 0-based. */
void lcd_i2c_write_char(void *ctx, uint8_t line, uint8_t col, char c);

/* Temporary diagnostic: count of i2c_write_blocking() calls (since boot)
 * that returned a negative (error/NACK) result - nothing has ever
 * actually checked this return value before. Remove once the real
 * message shows up on the LCD. */
unsigned lcd_i2c_error_count(void);

#endif
