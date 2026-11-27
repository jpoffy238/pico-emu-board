/* Stand-in for the Pico SDK's CMake-generated pico/version.h (built from
 * pico/version.h.in at configure time in a real SDK build - not checked in,
 * and not reproducible without running that CMake step). Nothing vendored
 * here uses these values for anything functional; they exist only so any
 * stray #include "pico/version.h" has something to find. */
#ifndef _PICO_VERSION_H
#define _PICO_VERSION_H
#define PICO_SDK_VERSION_STRING "pico-emu-board (no real pico-sdk version)"
#endif
