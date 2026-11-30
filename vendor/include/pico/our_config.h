/* Minimal stand-in for the Pico SDK's CMake-generated pico/config.h.
 * Every vendored file that needs a PICO_* default already guards its own
 * fallback with #ifndef (confirmed e.g. in boot2_w25q080.S's
 * PICO_FLASH_SPI_CLKDIV), so nothing needs to be defined here yet - this
 * exists only so pico.h's `#include "pico/config.h"` has something to
 * find, via -DPICO_CONFIG_HEADER="pico/our_config.h" (see Makefile). */
#ifndef _PICO_OUR_CONFIG_H
#define _PICO_OUR_CONFIG_H

/* uart.c's CRLF-translation support (uart_putc/uart_puts) declares a
 * `short uart_char_to_line_feed[NUM_UARTS]` global we have no use for -
 * our own UartBackend.tx_byte sends one raw byte at a time (see
 * uart_console.c), never going through uart_putc/uart_puts at all. Off
 * to keep that global out of the build entirely. */
#define PICO_UART_ENABLE_CRLF_SUPPORT 0

#endif
