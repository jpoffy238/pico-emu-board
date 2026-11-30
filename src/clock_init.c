/* Deliberately minimal stand-in for the Pico SDK's own
 * runtime_init_clocks() (pico_runtime_init/runtime_init_clocks.c), trimmed
 * to just clk_ref and clk_sys - we have no USB, ADC, RTC, or SysTick/
 * watchdog "ticks" yet, so none of that machinery is wired up here. The
 * sequencing below (disable resus, xosc_init, cleanly switch clk_ref/
 * clk_sys off their aux sources before touching PLLs, pll_init, then
 * configure clk_ref from XOSC and clk_sys from PLL_SYS) is copied from that
 * same real SDK function - the real hardware glitch-avoidance ordering it
 * uses, not reinvented. */
#include "board.h"

#include "hardware/clocks.h"
#include "hardware/pll.h"
#include "hardware/resets.h"
#include "hardware/structs/clocks.h"
#include "hardware/xosc.h"

/* A bare spin-wait on a hardware-status register - deliberately not
 * calling the SDK's own tight_loop_contents() to avoid depending on
 * whichever pico/platform.h subset ends up vendored; the asm barrier here
 * does the same job (stops the compiler treating this as a dead loop). */
#define SPIN_WAIT() __asm__ volatile ("")

void clock_init(void) {
	/* IO_BANK0/PADS_BANK0 are held in reset out of boot2's hand-off (only
	 * what's needed for flash XIP - IO_QSPI/PADS_QSPI - is already clear).
	 * i2c_init()/pll_init() cycle their own peripheral's reset bit
	 * themselves (see board/vendor/hardware_i2c/i2c.c,
	 * board/vendor/hardware_pll/pll.c), but gpio.c never touches
	 * RESETS - the real Pico SDK's runtime_init() clears this globally
	 * before anything else runs, which this minimal startup must do too,
	 * or every gpio_set_function()/gpio_init() write (LED, I2C1 SDA/SCL
	 * pin muxing) is a silent no-op. */
	unreset_block_wait(RESETS_RESET_IO_BANK0_BITS | RESETS_RESET_PADS_BANK0_BITS);

	clocks_hw->resus.ctrl = 0;

	xosc_init();

	hw_clear_bits(&clocks_hw->clk[clk_sys].ctrl, CLOCKS_CLK_SYS_CTRL_SRC_BITS);
	while (clocks_hw->clk[clk_sys].selected != 0x1) {
		SPIN_WAIT();
	}
	hw_clear_bits(&clocks_hw->clk[clk_ref].ctrl, CLOCKS_CLK_REF_CTRL_SRC_BITS);
	while (clocks_hw->clk[clk_ref].selected != 0x1) {
		SPIN_WAIT();
	}

	pll_init(pll_sys, PLL_SYS_REFDIV, PLL_SYS_VCO_FREQ_HZ, PLL_SYS_POSTDIV1, PLL_SYS_POSTDIV2);

	clock_configure_undivided(clk_ref,
	    CLOCKS_CLK_REF_CTRL_SRC_VALUE_XOSC_CLKSRC,
	    0,
	    XOSC_HZ);

	clock_configure_undivided(clk_sys,
	    CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLKSRC_CLK_SYS_AUX,
	    CLOCKS_CLK_SYS_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
	    SYS_CLK_HZ);

	/* clk_peri (UART/SPI's clock, via UART_CLOCK_NUM in hardware/uart.h)
	 * has no glitchless mux of its own (src is always 0 - irrelevant,
	 * same as the real SDK's own clocks_init()), just an aux source;
	 * sourcing it straight from clk_sys is the standard default. Without
	 * this, clock_get_hz(clk_peri) stays 0 and uart_init() silently
	 * returns 0 (its own explicit check) instead of actually
	 * initializing anything. */
	clock_configure_undivided(clk_peri,
	    0,
	    CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLK_SYS,
	    SYS_CLK_HZ);
}
