#ifndef PICO_BOARD_TIME_H
#define PICO_BOARD_TIME_H

#include <stdbool.h>
#include <stdint.h>

/* A monotonic 64-bit microsecond counter from the RP2040's TIMER
 * peripheral. clock_init() deliberately leaves the TIMER in reset and its
 * 1MHz tick (the watchdog block's tick generator, fed from clk_ref)
 * stopped, since nothing needed them until now. */

/* Releases the TIMER from reset and starts its 1MHz tick. Returns false
 * if the counter did not actually advance afterwards (so a caller can
 * show "no time" rather than a frozen clock). Call clock_init() first. */
bool board_time_init(void);

/* Microseconds since board_time_init(). Safe to call from the main loop
 * only (no locking); the 64-bit read is made consistent by re-reading the
 * high word. */
uint64_t board_time_us(void);

#endif
