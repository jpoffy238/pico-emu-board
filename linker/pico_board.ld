/* Minimal, self-contained RP2040 linker script - written from scratch
 * against the real RP2040 memory map (not mechanically stitched from the
 * Pico SDK's own linker script, which is decomposed into ~25 tiny
 * memmap_default.ld/*.incl fragments assembled by its CMake build; that
 * decomposition buys flexibility this project doesn't need). Covers only
 * the single flash-XIP layout every real Pico uses - no PSRAM, no
 * copy-to-RAM/no-flash variants, no cyw43 firmware blob region.
 *
 * Boot sequence this encodes (RP2040 datasheet, section 2.8 "Bootrom"):
 *   1. On reset, the bootrom finds the second-stage bootloader (boot2) at
 *      the very start of flash (0x10000000) and copies/runs it from there.
 *      It MUST be exactly 256 bytes - pad_checksum enforces this by
 *      padding+checksumming to exactly that size (see boot2/pad_checksum).
 *   2. boot2 (asminclude/boot2_helpers/exit_from_boot2.S) jumps to a fixed
 *      offset of flash + 0x100 expecting the real vector table to start
 *      there - so .vectors must immediately follow .boot2, with no gap.
 *   3. The vector table's reset entry points at Reset_Handler (crt0.S),
 *      which copies .data from flash to RAM, zeroes .bss, then calls
 *      main().
 */

MEMORY
{
    FLASH (rx) : ORIGIN = 0x10000000, LENGTH = 2048k   /* standard Pico QSPI flash size */
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 256k    /* RP2040 SRAM */
}

ENTRY(Reset_Handler)

SECTIONS
{
    /* Must be first in flash and exactly 256 bytes - see boot2/pad_checksum
     * (its generated .section .boot2 is what lands here) and the comment
     * above. */
    .boot2 : {
        KEEP(*(.boot2))
    } > FLASH

    ASSERT(SIZEOF(.boot2) == 256, "boot2 image must be exactly 256 bytes - check pad_checksum ran")

    /* Must start at flash + 0x100 exactly - exit_from_boot2.S jumps here
     * unconditionally after boot2 finishes. */
    .vectors : {
        __vectors_start = .;
        KEEP(*(.vectors))
    } > FLASH

    ASSERT(__vectors_start == ORIGIN(FLASH) + 0x100, "vector table must start at flash + 0x100")

    .text : {
        *(.text*)
        *(.rodata*)
        /* libgcc's helpers (64-bit division etc.) carry unwind tables. Left
         * unplaced, ld puts them at __etext, on top of .data's load image. */
        *(.ARM.extab*)
        *(.ARM.exidx*)
        . = ALIGN(4);
        __etext = .;   /* end of the flash-resident image; .data's load source */
    } > FLASH

    /* .data lives in RAM at runtime (VMA), but its initial contents are
     * stored in flash right after .text (LMA = __etext) - crt0.S copies
     * __etext..__etext+(__data_end__-__data_start__) to __data_start__. */
    .data : AT (__etext) {
        __data_start__ = .;
        /* Code to run from RAM rather than through the flash cache: an object
         * file opts in with objcopy --prefix-alloc-sections=.time_critical */
        *(.time_critical*)
        *(.data*)
        . = ALIGN(4);
        __data_end__ = .;
    } > RAM

    .bss (NOLOAD) : {
        __bss_start__ = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
    } > RAM

    /* Stack grows down from the top of RAM. No heap is defined - nothing
     * in this project uses malloc. */
    __StackTop = ORIGIN(RAM) + LENGTH(RAM);
    __StackLimit = __bss_end__;

    ASSERT(__StackTop > __StackLimit, "no room left for the stack - RAM overflow")
}
