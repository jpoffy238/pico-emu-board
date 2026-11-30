#include "board.h"
#include "hardware/timer.h"

/* See hardware/timer.h's own comment: this is only here to satisfy
 * uart.c's link-time reference, on a code path never actually exercised
 * at runtime by how we use uart_init(). Routed to our own already-
 * calibrated delay_us() rather than duplicating that logic. */
void busy_wait_us(uint64_t us) {
	delay_us((unsigned int) us);
}
