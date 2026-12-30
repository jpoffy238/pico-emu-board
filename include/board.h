#ifndef PICO_BOARD_H
#define PICO_BOARD_H

/* Board-level constants for the real Pico this firmware targets - the
 * original RP2040 Pico (12MHz crystal, W25Q080 QSPI flash), not a Pico 2 or
 * a third-party board. These stand in for what the Pico SDK's own CMake
 * board-config system (pico_sdk_init()/boards/pico.h) would normally
 * supply; we don't use that system, so they're spelled out here instead.
 *
 * SYS_CLK_HZ/PLL_SYS_* are the Pico SDK's own well-known default values for
 * exactly this combination (12MHz XOSC, REFDIV 1, targeting 125MHz clk_sys)
 * - see hardware/clocks.h's own conditional defaults, which resolve to
 * these same numbers when XOSC_HZ/SYS_CLK_HZ/PLL_SYS_REFDIV match this. */
/* hardware/clocks.h defines these too (same values); guard so whichever
 * header is included first wins instead of warning on redefinition. */
#ifndef MHZ
#define MHZ 1000000u
#endif
#ifndef KHZ
#define KHZ 1000u
#endif

#define XOSC_HZ (12 * MHZ)
#define SYS_CLK_HZ (125 * MHZ)

#define PLL_SYS_REFDIV 1
#define PLL_SYS_VCO_FREQ_HZ (1500 * MHZ)
#define PLL_SYS_POSTDIV1 6
#define PLL_SYS_POSTDIV2 2

/* Wiring, confirmed working against the real board via the MicroPython
 * reference driver (pico-emu-common/pico_lcd_test.py): physical header pins
 * 4/5 are GP2/GP3, which is I2C1, not I2C0. */
#define LCD_I2C_SDA_GPIO 2
#define LCD_I2C_SCL_GPIO 3
#define LCD_I2C_ADDR 0x27

/* Original Pico's onboard LED - wired directly to this GPIO, nothing else
 * (no I2C/PCF8574 involved), so it's a clean way to sanity-check timing
 * independent of the LCD path. */
#define LED_GPIO 25

/* UART0 on GP0/GP1 (physical header pins 1/2) - crossed to the Raspberry
 * Pi's own UART0 (GPIO14 TXD/GPIO15 RXD, /dev/serial0 confirmed pointed
 * at the real ttyAMA0 PL011, not the mini-UART, after disabling
 * Bluetooth) plus a shared ground. Tried bumping this to 230400 (a
 * full-screen VT100 redraw sends thousands of bytes and was visibly
 * slow) but reverted: 115200 is the practical ceiling on the Linux side
 * without remapping the UART's master clock divisor to support a custom
 * rate - not worth it for what was already a modest win on the disk
 * link's own 9600->115200 bump. 115200 8N1, standard. */
#define CONSOLE_UART_TX_GPIO 0
#define CONSOLE_UART_RX_GPIO 1
#define CONSOLE_UART_BAUD_RATE 115200

/* UART1 on GP4/GP5 (physical header pins 6/7) - a second, independent
 * UART link to the same Raspberry Pi, this one to a disk server
 * (disk_server.py, see pico-emu-common) rather than a plain console.
 * Crossed to the Pi's own uart3 overlay (GPIO4 TXD3/GPIO5 RXD3,
 * dtoverlay=uart3 in /boot/firmware/config.txt - a separate PL011, not
 * the mini-UART, which shares GPIO14/15 with the console's own
 * ttyAMA0 and would conflict with it) plus a shared ground. Same
 * baud/framing as the console - no reason to differ. */
#define DISK_UART_TX_GPIO 4
#define DISK_UART_RX_GPIO 5
/* Was 9600: at 115200, bios.asm's own interpreted DISK_GET polling loop
 * couldn't reliably drain the UART's 32-byte hardware RX FIFO (no real
 * interrupt is wired up anywhere in this project - every byte was drained
 * by software polling, paid for in interpreted-6502-instruction overhead
 * per poll). That bottleneck is gone now that disk I/O goes through
 * FloppyUartDevice's write8() handler - a single register write triggers
 * the whole wire round-trip as fast native C, not many individually-
 * interpreted polling instructions - so back to 115200, matching the
 * console. disk_server.py must be run with a matching baud_rate argument
 * (see disk_server.service's own ExecStart). Revert to 9600 if real
 * hardware shows this doesn't actually hold up. */
#ifndef DISK_UART_BAUD_RATE /* a port can override it from its build */
#define DISK_UART_BAUD_RATE 115200
#endif

/* Sets up clk_ref (from XOSC) and clk_sys (from PLL_SYS) to the values
 * above. Must run before anything that calls clock_get_hz(clk_sys) (e.g.
 * i2c_init's baud-rate math) or the delay_us/delay_ms busy-wait below. */
void clock_init(void);

/* Plain calibrated busy-wait, not backed by the TIMER peripheral - we only
 * ever need "wait at least this long" (real HD44780 datasheet minimums),
 * never a precise duration, and pulling in hardware_timer (its own
 * reset-deassert + 64-bit counter read) buys nothing we need yet. Backed
 * by pico/platform.h's own busy_wait_at_least_cycles() - a hand-
 * calibrated asm loop, not a plain C counter loop (an earlier version of
 * this used one of those, sized assuming ~1 clk_sys cycle per iteration;
 * measured on real hardware at ~8.4x too slow, since a compiler-generated
 * loop's real per-iteration cost isn't something to just assume). */
void delay_us(unsigned int us);
void delay_ms(unsigned int ms);

#endif
