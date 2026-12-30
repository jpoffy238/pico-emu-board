#include "temp_sensor.h"

#include "board.h"
#include "hardware/clocks.h"
#include "hardware/regs/addressmap.h"
#include "hardware/resets.h"

/* The vendored hardware/ tree doesn't include the ADC's own register
 * header, and this only needs three bits of two registers - spelled out
 * here, from the RP2040 datasheet's ADC chapter, instead of vendoring
 * a whole driver. */
#define ADC_CS (*(volatile uint32_t *) (ADC_BASE + 0x00))
#define ADC_RESULT (*(volatile uint32_t *) (ADC_BASE + 0x04))
#define ADC_CS_EN (1u << 0)
#define ADC_CS_TS_EN (1u << 1) /* temperature sensor bias */
#define ADC_CS_START_ONCE (1u << 2)
#define ADC_CS_READY (1u << 8)
#define ADC_CS_AINSEL_LSB 12
#define ADC_INPUT_TEMP_SENSOR 4

#define SAMPLES 16
#define READY_POLL_LIMIT 100000u

static bool wait_ready(void) {
	for (unsigned i = 0; i < READY_POLL_LIMIT; i++) {
		if (ADC_CS & ADC_CS_READY) {
			return true;
		}
	}
	return false;
}

bool temp_sensor_init(void) {
	clock_configure_undivided(clk_adc, 0, CLOCKS_CLK_ADC_CTRL_AUXSRC_VALUE_XOSC_CLKSRC, XOSC_HZ);
	unreset_block_wait(RESETS_RESET_ADC_BITS);
	ADC_CS = ADC_CS_EN | ADC_CS_TS_EN | (ADC_INPUT_TEMP_SENSOR << ADC_CS_AINSEL_LSB);
	return wait_ready();
}

bool temp_sensor_read_raw(uint16_t *raw) {
	uint32_t sum = 0;
	for (int i = 0; i < SAMPLES; i++) {
		ADC_CS |= ADC_CS_START_ONCE;
		if (!wait_ready()) {
			return false;
		}
		sum += ADC_RESULT & 0xFFFu;
	}
	*raw = (uint16_t) (sum / SAMPLES);
	return true;
}
