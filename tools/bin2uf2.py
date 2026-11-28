#!/usr/bin/env python3
"""Converts a flat firmware .bin into a .uf2 file for BOOTSEL drag-and-drop
flashing - no debug probe needed. Written from scratch against the
documented UF2 block format (see boot/uf2.h in the Pico SDK) rather than
vendoring the SDK's own elf2uf2 host tool, which isn't available as plain
source in this SDK checkout.

Usage: bin2uf2.py input.bin output.uf2 [flash_addr]
"""
import struct
import sys

UF2_MAGIC_START0 = 0x0A324655
UF2_MAGIC_START1 = 0x9E5D5157
UF2_MAGIC_END = 0x0AB16F30
UF2_FLAG_FAMILY_ID_PRESENT = 0x00002000
RP2040_FAMILY_ID = 0xE48BFF56

PAYLOAD_SIZE = 256  # conventional chunk size (block itself has room for 476)
DEFAULT_FLASH_ADDR = 0x10000000  # RP2040 XIP flash base


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(f"usage: {sys.argv[0]} input.bin output.uf2 [flash_addr]")
    in_path, out_path = sys.argv[1], sys.argv[2]
    flash_addr = int(sys.argv[3], 0) if len(sys.argv) == 4 else DEFAULT_FLASH_ADDR

    with open(in_path, "rb") as f:
        data = f.read()

    num_blocks = (len(data) + PAYLOAD_SIZE - 1) // PAYLOAD_SIZE
    # Zero-pad the whole image to a multiple of PAYLOAD_SIZE first, so every
    # block - including the last one - carries a full 256-byte payload with
    # payload_size == 256. The real RP2040 bootrom's flash-write handler
    # expects exactly that (confirmed against a known-working reference
    # .uf2, where every block - including its last, partial one - uses
    # payload_size=256); a short final payload_size there was the actual
    # cause of the board never leaving BOOTSEL mode, since that block was
    # the one whose receipt triggers the reboot.
    data += b"\x00" * (num_blocks * PAYLOAD_SIZE - len(data))

    with open(out_path, "wb") as out:
        for block_no in range(num_blocks):
            chunk = data[block_no * PAYLOAD_SIZE:(block_no + 1) * PAYLOAD_SIZE]
            padded = chunk + b"\x00" * (476 - len(chunk))
            block = struct.pack(
                "<IIIIIIII476sI",
                UF2_MAGIC_START0,
                UF2_MAGIC_START1,
                UF2_FLAG_FAMILY_ID_PRESENT,
                flash_addr + block_no * PAYLOAD_SIZE,
                PAYLOAD_SIZE,
                block_no,
                num_blocks,
                RP2040_FAMILY_ID,
                padded,
                UF2_MAGIC_END,
            )
            assert len(block) == 512
            out.write(block)

    print(f"{out_path}: {num_blocks} block(s), {len(data)} byte(s) of firmware")


if __name__ == "__main__":
    main()
