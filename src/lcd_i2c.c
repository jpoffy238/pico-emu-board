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
	i2c_write_blocking(lcd->i2c, lcd->addr, buf, 1, false);
	delay_us(100);
}

static void lcd_strobe(LcdI2c *lcd, uint8_t data) {
	uint8_t backlight = lcd->backlight_on ? LCD_BACKLIGHT : LCD_NOBACKLIGHT;
	write_byte(lcd, data | LCD_EN | backlight);
	delay_us(500);
	write_byte(lcd, (uint8_t) (data & ~LCD_EN) | backlight);
	delay_us(100);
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

	gpio_set_function(sda_gpio, GPIO_FUNC_I2C);
	gpio_set_function(scl_gpio, GPIO_FUNC_I2C);
	gpio_pull_up(sda_gpio);
	gpio_pull_up(scl_gpio);
	i2c_init(i2c, 100000);

	/* Real HD44780 "reset by instruction" handshake - the datasheet's own
	 * >4.1ms / >100us minimums, spelled out explicitly rather than the
	 * Pi-era sleep(0.0001) values that only worked by accident of Linux's
	 * i2c-dev stack overhead (see pico_lcd_test.py's own comment on this -
	 * same lesson applies here, just more so, since bare-metal RP2040 has
	 * even less hidden margin than MicroPython did). */
	delay_ms(50);
	lcd_write_four_bits(lcd, 0x03);
	delay_us(4500);
	lcd_write_four_bits(lcd, 0x03);
	delay_us(200);
	lcd_write_four_bits(lcd, 0x03);
	delay_us(200);
	lcd_write_four_bits(lcd, 0x02);
	delay_us(200);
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
	/* Re-sends the DDRAM address before every character instead of relying
	 * on the HD44780's own auto-increment (what pico_lcd_test.py's
	 * lcd_display_string loop does) - costs one extra command per
	 * character, but means LcdDevice's col tracking and the physical
	 * controller's address counter can never drift out of sync with each
	 * other, which matters here since LcdDevice is driven one register
	 * write at a time by whatever CPU core is running, not by a single
	 * unbroken loop. */
	lcd_write(lcd, (uint8_t) (line_addr[row] + col), 0);
	lcd_write(lcd, (uint8_t) c, LCD_RS);
}
