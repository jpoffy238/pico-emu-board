/* Minimal stand-in for the Pico SDK's CMake-generated pico/config.h.
 * Every vendored file that needs a PICO_* default already guards its own
 * fallback with #ifndef (confirmed e.g. in boot2_w25q080.S's
 * PICO_FLASH_SPI_CLKDIV), so nothing needs to be defined here yet - this
 * exists only so pico.h's `#include "pico/config.h"` has something to
 * find, via -DPICO_CONFIG_HEADER="pico/our_config.h" (see Makefile). */
#ifndef _PICO_OUR_CONFIG_H
#define _PICO_OUR_CONFIG_H
#endif
