#ifndef PICO_BOARD_UART_CONSOLE_H
#define PICO_BOARD_UART_CONSOLE_H

#include <stdbool.h>
#include <stdint.h>

#include "hardware/uart.h"

/* Real hardware_uart-backed implementation of pico_emu's UartBackend
 * (pico-emu-common/include/pico_emu/console_uart.h) - mirrors lcd_i2c.h's
 * own role for LcdBackend exactly. ConsoleUart's own dispatch/register
 * logic stays host-testable without any Pico SDK dependency; this is the
 * one piece that's genuinely hardware-specific. */
typedef struct {
	uart_inst_t *uart;
} UartConsole;

/* Configures tx_gpio/rx_gpio for UART, brings up the UART peripheral at
 * baudrate (8N1, no flow control - all we need for a plain text
 * console). Call clock_init() first (UART_CLOCK_NUM is clk_peri, which
 * clock_init() must have already configured, or uart_init() silently
 * returns 0 and initializes nothing). */
void uart_console_init(UartConsole *console, uart_inst_t *uart, uint tx_gpio, uint rx_gpio, uint baudrate);

/* UartBackend.tx_byte/rx_ready/rx_byte signatures (see
 * pico_emu/console_uart.h) - ctx must be a pointer to an already-
 * initialized UartConsole. */
void uart_console_tx_byte(void *ctx, uint8_t byte);
bool uart_console_rx_ready(void *ctx);
uint8_t uart_console_rx_byte(void *ctx);

#endif
