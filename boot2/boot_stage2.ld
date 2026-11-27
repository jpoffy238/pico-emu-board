/* Vendored from the Pico SDK (src/rp2040/boot_stage2/boot_stage2.ld,
 * BSD-3-Clause) verbatim - links boot2 standalone, before pad_checksum
 * pads/checksums it to the real 256-byte image that pico_board.ld's
 * .boot2 section expects. Not used for anything else; boot2 itself runs
 * from SRAM briefly during boot before jumping into flash, which is why
 * this targets SRAM instead of FLASH. */
MEMORY {
    /* We are loaded to the top 256 bytes of SRAM, which is above the bootrom
       stack. Note 4 bytes occupied by checksum. */
    SRAM(rx) : ORIGIN = 0x20041f00, LENGTH = 252
}

SECTIONS {
    . = ORIGIN(SRAM);
    .text : {
        _start = .; /* make LLVM happy */
        *(.entry)
        *(.text)
    } >SRAM
}
