#include "board_time.h"

#include "board.h"
#include "hardware/regs/addressmap.h"
#include "hardware/resets.h"
#include "hardware/structs/timer.h"

/* WATCHDOG's TICK register (RP2040 datasheet 4.7.5): CYCLES (bits 8:0) is
 * how many clk_ref cycles make one microsecond tick; ENABLE is bit 9. The
 * real SDK sets this in its own runtime init, which this minimal startup
 * doesn't run. */
#define WATCHDOG_TICK (*(volatile uint32_t *) (WATCHDOG_BASE + 0x2c))
#define WATCHDOG_TICK_ENABLE (1u << 9)

bool board_time_init(void) {
	unreset_block_wait(RESETS_RESET_TIMER_BITS);
	WATCHDOG_TICK = (XOSC_HZ / MHZ) | WATCHDOG_TICK_ENABLE; /* clk_ref is the 12MHz crystal */

	uint64_t before = board_time_us();
	delay_us(200);
	return board_time_us() > before;
}

uint64_t board_time_us(void) {
	uint32_t hi, lo;
	do {
		hi = timer_hw->timerawh;
		lo = timer_hw->timerawl;
	} while (hi != timer_hw->timerawh);
	return ((uint64_t) hi << 32) | lo;
}
