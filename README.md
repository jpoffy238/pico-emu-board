# pico-emu-board

Real RP2040 hardware bring-up: boot2, linker script, startup code, minimal clock init, and
a real I2C-backed LCD driver. Pure C/assembly, built with plain Makefiles - no CMake, no
Pico SDK build system - consumed as a git submodule by `pico-emu-z80`/`pico-emu-6502`
exactly like `pico-emu-common` is.

## Why this is a separate repo from `pico-emu-common`

`pico-emu-common` is deliberately Pico-SDK-free and cross-toolchain-free, which is what
lets its own `make test` run with plain host `gcc` and zero hardware involvement. Everything
here needs `arm-none-eabi-gcc` and real RP2040 register layouts, so it lives on its own -
nothing in this repo is host-testable, and nothing in `pico-emu-common` needs the cross
toolchain.

## What's here

- `boot2/` - the RP2040 second-stage flash bootloader (vendored from the Pico SDK,
  `boot2_w25q080.S` - the standard original-Pico QSPI flash chip), checksummed to exactly
  256 bytes as the silicon requires.
- `linker/pico_board.ld` - a single, self-contained linker script (boot2 at flash offset 0,
  vector table + code in flash/XIP, `.data`/`.bss`/stack in RAM), adapted and trimmed from
  the Pico SDK's own `memmap_default.ld`.
- `crt0.S` - the Cortex-M0+ vector table and reset handler (stack init, `.data` copy,
  `.bss` zero, call `main()`), adapted and trimmed from the Pico SDK's own `pico_crt0/crt0.S`.
- `include/board.h` + `src/clock_init.c` - a deliberately minimal stand-in for the Pico
  SDK's own `runtime_init_clocks()`: brings up just `clk_ref` (from the 12MHz crystal) and
  `clk_sys` (via `PLL_SYS`, to the standard 125MHz) - no USB/ADC/RTC/ticks, since nothing
  here needs them yet. This is what makes `clock_get_hz(clk_sys)` - and therefore
  `hardware_i2c`'s own baud-rate math - correct.
- `include/board.h` + `src/delay.c` - `delay_us`/`delay_ms`, a calibrated busy-wait rather
  than a real `hardware_timer`-backed sleep. Deliberate: everything that needs a delay here
  (the LCD's real HD44780 datasheet timing minimums) only ever needs "wait at least this
  long," never a precise duration, and a busy-wait sized at one loop iteration per `clk_sys`
  cycle always overshoots on real Cortex-M0+ hardware, never undershoots - the only
  direction of timing error that matters. Pulling in the real TIMER peripheral (its own
  reset-deassert and 64-bit counter read) would buy nothing yet.
- `vendor/` - `hardware_i2c`, `hardware_resets`, `hardware_xosc`, `hardware_pll`,
  `hardware_gpio`, `hardware_base`, `hardware_clocks`, and the register/struct headers they
  need, copied as-is from the Pico SDK (BSD-3-Clause) - not reimplemented. See each
  subdirectory for exactly what was vendored and why.
- `include/lcd_i2c.h` + `src/lcd_i2c.c` - the real `hardware_i2c`-backed LCD driver: a
  direct C port of the already hardware-validated MicroPython driver
  (`pico-emu-common/pico_lcd_test.py`) - same PCF8574-over-HD44780 protocol, same real
  datasheet timing minimums. Implements `pico-emu-common`'s `LcdBackend` vtable, so it plugs
  straight into that repo's `LcdDevice`.
- `tools/bin2uf2.py` - converts a flat `.bin` firmware image into a `.uf2` file for
  BOOTSEL drag-and-drop flashing (no debug probe needed). Written from scratch against the
  documented UF2 block format rather than vendoring the Pico SDK's own `elf2uf2` host tool,
  which isn't available as plain source in this SDK checkout.

## What's NOT here

The actual `main()` that ties a specific CPU core (6502 or Z80) + bus + devices + a test
program together lives in that CPU's own repo (e.g. `pico-emu-z80/firmware/main.c`), not
here - this repo is generic hardware bring-up only, the same way `pico-emu-common` doesn't
know about any specific CPU either.

## Building

There's no standalone build target here - a consumer repo compiles these `.c`/`.S` files
directly into its own cross-compiled firmware build (see `pico-emu-z80/Makefile`'s
`firmware` target). Requires `arm-none-eabi-gcc` on `$PATH`.
