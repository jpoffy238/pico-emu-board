#include "uart_console.h"

#include "hardware/gpio.h"

void uart_console_init(UartConsole *console, uart_inst_t *uart, uint tx_gpio, uint rx_gpio, uint baudrate) {
	console->uart = uart;

	gpio_set_function(tx_gpio, GPIO_FUNC_UART);
	gpio_set_function(rx_gpio, GPIO_FUNC_UART);

	uart_init(uart, baudrate);
}

void uart_console_tx_byte(void *ctx, uint8_t byte) {
	UartConsole *console = (UartConsole *) ctx;
	uart_putc_raw(console->uart, (char) byte);
}

bool uart_console_rx_ready(void *ctx) {
	UartConsole *console = (UartConsole *) ctx;
	return uart_is_readable(console->uart);
}

uint8_t uart_console_rx_byte(void *ctx) {
	UartConsole *console = (UartConsole *) ctx;
	return (uint8_t) uart_getc(console->uart);
}
