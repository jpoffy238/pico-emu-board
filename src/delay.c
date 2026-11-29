#include "board.h"

#include "pico.h"

/* Was a hand-rolled "volatile unsigned int count; while (count--);" loop,
 * sized assuming ~1 clk_sys cycle per iteration. Measured on real
 * hardware: the LED timing sanity check in firmware/main.c (10 blinks,
 * nominally 500ms period = 5s total) actually took ~42s - about 8.4x too
 * slow. The volatile counter forces a load-decrement-store round trip to
 * memory every iteration (several instructions, not one), so the 1-
 * cycle-per-iteration assumption badly undercounted the real cost.
 * busy_wait_at_least_cycles() (pico/platform.h, vendored - already used
 * internally by clocks.c) is the real SDK's own primitive for exactly
 * this: a precisely hand-calibrated 3-cycles-per-iteration asm loop, not
 * a C loop whose cost depends on what the compiler happens to generate. */
static void delay_cycles(unsigned int cycles) {
	busy_wait_at_least_cycles(cycles);
}

void delay_us(unsigned int us) {
	delay_cycles(us * (SYS_CLK_HZ / MHZ));
}

void delay_ms(unsigned int ms) {
	delay_cycles(ms * (SYS_CLK_HZ / KHZ));
}
