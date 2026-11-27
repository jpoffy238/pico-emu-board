#include "board.h"

static void delay_cycles(unsigned int cycles) {
	volatile unsigned int count = cycles;
	while (count--) {
		/* intentionally empty - see board.h's comment on delay_us/delay_ms */
	}
}

void delay_us(unsigned int us) {
	delay_cycles(us * (SYS_CLK_HZ / MHZ));
}

void delay_ms(unsigned int ms) {
	delay_cycles(ms * (SYS_CLK_HZ / KHZ));
}
