#include "lcd_i2c.h"

#include "board.h"
#include "hardware/gpio.h"

/* PCF8574/HD44780 command and control-bit constants - identical to
 * pico-emu-common/pico_lcd_test.py's own, which is the hardware-validated
 * reference for all of this. */
#define LCD_CLEARDISPLAY 0x01
#define LCD_RETURNHOME 0x02
#define LCD_ENTRYMODESET 0x04
#define LCD_DISPLAYCONTROL 0x08
#define LCD_FUNCTIONSET 0x20

#define LCD_ENTRYLEFT 0x02

#define LCD_DISPLAYON 0x04

#define LCD_2LINE 0x08
#define LCD_5x8DOTS 0x00
#define LCD_4BITMODE 0x00

#define LCD_BACKLIGHT 0x08
#define LCD_NOBACKLIGHT 0x00

#define LCD_EN 0x04 /* Enable bit */
#define LCD_RS 0x01 /* Register select bit (0 = command, 1 = data) */

static void write_byte(LcdI2c *lcd, uint8_t value) {
	uint8_t buf[1] = {value};
	if (i2c_write_blocking(lcd->i2c, lcd->addr, buf, 1, false) < 0) {
		lcd->ok = false;
	}
	delay_us(500);
}

static void lcd_strobe(LcdI2c *lcd, uint8_t data) {
	uint8_t backlight = lcd->backlight_on ? LCD_BACKLIGHT : LCD_NOBACKLIGHT;
	write_byte(lcd, data | LCD_EN | backlight);
	delay_us(2000);
	write_byte(lcd, (uint8_t) (data & ~LCD_EN) | backlight);
	delay_us(500);
}

static void lcd_write_four_bits(LcdI2c *lcd, uint8_t data) {
	uint8_t backlight = lcd->backlight_on ? LCD_BACKLIGHT : LCD_NOBACKLIGHT;
	write_byte(lcd, data | backlight);
	lcd_strobe(lcd, data);
}

static void lcd_write(LcdI2c *lcd, uint8_t cmd, uint8_t mode) {
	lcd_write_four_bits(lcd, (uint8_t) (mode | (cmd & 0xF0)));
	lcd_write_four_bits(lcd, (uint8_t) (mode | ((cmd << 4) & 0xF0)));
}

void lcd_i2c_init(LcdI2c *lcd, i2c_inst_t *i2c, uint8_t addr, uint sda_gpio, uint scl_gpio) {
	lcd->i2c = i2c;
	lcd->addr = addr;
	lcd->backlight_on = true;
	lcd->ok = true;
	lcd->cur_line = -1;
	lcd->cur_col = -1;

	gpio_set_function(sda_gpio, GPIO_FUNC_I2C);
	gpio_set_function(scl_gpio, GPIO_FUNC_I2C);
	gpio_pull_up(sda_gpio);
	gpio_pull_up(scl_gpio);
	i2c_init(i2c, 100000);

	/* Real HD44780 "reset by instruction" handshake - the datasheet's own
	 * >4.1ms / >100us minimums. These (and write_byte()/lcd_strobe()'s own
	 * delays above) were originally copied 1:1 from pico_lcd_test.py's
	 * literal sleep() values - which turns out to matter: MicroPython's
	 * own per-statement interpreter overhead was quietly providing real
	 * margin on top of those numbers that this much-faster bare-metal C
	 * code never had (confirmed on real hardware: once delay_us()/
	 * delay_ms() were fixed to be accurate rather than ~8x too slow by
	 * accident, writes that "mostly worked" stopped showing anything at
	 * all on the LCD). Padded out well past the datasheet minimums here,
	 * not just matched to them - there's no real-time constraint on this
	 * one-shot smoke test that argues for being stingy. */
	/* pico_lcd_test.py calls its *full* 8-bit lcd_write(0x03) here, not a
	 * raw single-nibble write - meaning it actually sends TWO nibbles per
	 * step (0x00 then 0x30 for cmd=0x03), not one. That matters: the LCD
	 * module's own power is never cut across repeated Pico-only reflashes
	 * (only the Pico itself resets), so the HD44780 may already be
	 * sitting in 4-bit mode from a previous session, not the fresh
	 * power-on 8-bit state this handshake assumes. Python's two-nibble
	 * pattern happens to decode as a harmless Return-Home-equivalent
	 * command either way it's paired, so it's robust to both starting
	 * states - a single raw nibble write per step isn't, and gets
	 * misaligned (and stays misaligned for everything after) if the
	 * controller was already in 4-bit mode. Match it exactly rather than
	 * the "more correct per the datasheet" single-nibble version. */
	delay_ms(50);
	lcd_write(lcd, 0x03, 0);
	delay_us(5000);
	lcd_write(lcd, 0x03, 0);
	delay_us(1000);
	lcd_write(lcd, 0x03, 0);
	delay_us(1000);
	lcd_write(lcd, 0x02, 0);
	delay_us(1000);
	lcd_write(lcd, LCD_FUNCTIONSET | LCD_2LINE | LCD_5x8DOTS | LCD_4BITMODE, 0);
	lcd_write(lcd, LCD_DISPLAYCONTROL | LCD_DISPLAYON, 0);
	lcd_write(lcd, LCD_CLEARDISPLAY, 0);
	delay_ms(2); /* Clear Display needs ~1.52ms to actually finish executing */
	lcd_write(lcd, LCD_ENTRYMODESET | LCD_ENTRYLEFT, 0);
	delay_ms(200);
}

void lcd_i2c_write_char(void *ctx, uint8_t line, uint8_t col, char c) {
	LcdI2c *lcd = (LcdI2c *) ctx;
	static const uint8_t line_addr[4] = {0x80, 0xC0, 0x94, 0xD4};
	uint8_t row = line < 4 ? line : 0;
	/* Set the DDRAM address for the first character of a line (same as
	 * pico_lcd_test.py's lcd_display_string) or whenever this isn't simply
	 * the next cell after the last one written - everything else relies on
	 * the HD44780's own auto-increment, which is also much cheaper (an
	 * address command costs as much as a character). */
	if (col == 0 || lcd->cur_line != (int8_t) row || lcd->cur_col != (int8_t) col) {
		lcd_write(lcd, (uint8_t) (line_addr[row] + col), 0);
		lcd->cur_line = (int8_t) row;
	}
	lcd_write(lcd, (uint8_t) c, LCD_RS);
	/* Past the last column the cursor lands somewhere unrelated to this
	 * row's next cell, so force a fresh address next time. */
	lcd->cur_col = (col + 1 < LCD_I2C_COLS) ? (int8_t) (col + 1) : (int8_t) -1;
}
