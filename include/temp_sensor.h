#ifndef PICO_BOARD_TEMP_SENSOR_H
#define PICO_BOARD_TEMP_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

/* RP2040 internal temperature sensor (ADC input 4). Raw 12-bit readings
 * only - converting to degrees is pure arithmetic and lives, host-tested,
 * in pico-emu-common (status_temp_c_from_adc). */

/* Brings the ADC out of reset, gives it a clock (clock_init() leaves
 * clk_adc off - it runs it straight from the 12MHz crystal, well within
 * the ADC's limits), and enables the sensor bias. Call clock_init() first.
 * Returns false if the ADC never became ready (nothing else to do about
 * it - temp_sensor_read_raw() will keep failing). */
bool temp_sensor_init(void);

/* Averages 16 conversions (a single reading of this sensor jitters by a
 * degree or two). Returns false if a conversion did not finish in a
 * bounded time, instead of ever spinning forever. */
bool temp_sensor_read_raw(uint16_t *raw);

#endif
