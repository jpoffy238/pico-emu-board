#ifndef _HARDWARE_TIMER_H
#define _HARDWARE_TIMER_H

#include <stdint.h>

/* Deliberately minimal stand-in, NOT a vendored SDK file (hence living
 * under board/include, not board/vendor/include, same convention as
 * pico/our_config.h) - we don't have the real TIMER peripheral wired up
 * (see board.h's own comment on why delay_us/delay_ms don't use it
 * either). hardware_uart's vendored uart.c unconditionally #includes
 * "hardware/timer.h" and references both declarations below, but in
 * code paths our own usage never actually reaches at runtime:
 *   - busy_wait_us() is only called from uart_disable_before_lcr_write(),
 *     and only on the branch where the UART is already enabled - our
 *     only uart_init() call always runs before that, so this is dead at
 *     runtime, but still compiled (and linked, since the containing
 *     function IS reachable from uart_init()).
 *   - time_us_32() is only used by uart_is_readable_within_us(), which
 *     we never call at all - --gc-sections discards it, so this
 *     declaration exists only so uart.c compiles cleanly, not because
 *     anything calls it.
 * busy_wait_us() gets a real implementation in board/src/timer_stub.c,
 * routed to our own already-calibrated delay_us(). time_us_32() is
 * declared but deliberately left undefined - if anything ever actually
 * calls it, that should be a link error, not a silent wrong answer. */
void busy_wait_us(uint64_t delay_us);
uint32_t time_us_32(void);

#endif
