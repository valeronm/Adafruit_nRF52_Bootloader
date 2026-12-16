#!/usr/bin/env python3
"""Cuts an address window out of a hex file into a binary to embed, an assembly file that
embeds it and a header holding its address, size and CRC32."""

import argparse
import sys
import zlib

from intelhex import IntelHex

FLASH_END = 0x100000
UICR_NRFFW0 = 0x10001014
UICR_NRFFW1 = 0x10001018


def word(hexfile, addr):
    return int.from_bytes(bytes(hexfile.tobinarray(start=addr, size=4)), "little")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("name")
    parser.add_argument("hex")
    parser.add_argument("outdir")
    parser.add_argument("--start", type=lambda v: int(v, 0), required=True)
    parser.add_argument("--end", type=lambda v: int(v, 0))
    parser.add_argument("--uicr", type=lambda v: int(v, 0), nargs=2, metavar=("NRFFW0", "NRFFW1"),
                        help="refuse a hex whose UICR words differ")
    parser.add_argument("--ignore-below", type=lambda v: int(v, 0), default=0,
                        help="flash below this address is not part of the payload, as the MBR in a SoftDevice hex")
    args = parser.parse_args()

    hexfile = IntelHex(args.hex)
    hexfile.padding = 0xFF
    flash = [(a, b) for a, b in hexfile.segments() if args.ignore_below <= a < FLASH_END]
    end = args.end if args.end is not None else max(b for _, b in flash)
    end = (end + 3) & ~3
    outside = [(hex(a), hex(b)) for a, b in flash if a < args.start or b > end]
    if outside:
        sys.exit(f"{args.hex}: flash data outside {args.start:#x}..{end:#x}: {outside}")
    if args.uicr is not None:
        found = (word(hexfile, UICR_NRFFW0), word(hexfile, UICR_NRFFW1))
        if found != tuple(args.uicr):
            sys.exit(f"{args.hex}: UICR holds {found[0]:#x}, {found[1]:#x}, not {args.uicr[0]:#x}, {args.uicr[1]:#x}")

    data = bytes(hexfile.tobinarray(start=args.start, end=end - 1))
    symbol = f"payload_{args.name}"
    macro = symbol.upper()
    with open(f"{args.outdir}/{symbol}.bin", "wb") as out:
        out.write(data)
    with open(f"{args.outdir}/{symbol}.S", "w") as out:
        out.write(f'  .section .rodata.{symbol}, "a"\n  .balign 4\n  .global {symbol}\n'
                  f'{symbol}:\n  .incbin "{args.outdir}/{symbol}.bin"\n')
    with open(f"{args.outdir}/{symbol}.h", "w") as out:
        out.write(f"#ifndef {macro}_H\n#define {macro}_H\n\n#include <stdint.h>\n\n"
                  f"#define {macro}_ADDR  0x{args.start:08X}u\n"
                  f"#define {macro}_SIZE  0x{len(data):08X}u\n"
                  f"#define {macro}_CRC32 0x{zlib.crc32(data):08X}u\n"
                  + (f"#define {macro}_NRFFW0 0x{args.uicr[0]:08X}u\n"
                     f"#define {macro}_NRFFW1 0x{args.uicr[1]:08X}u\n" if args.uicr is not None else "")
                  + "\n"
                  f"extern const uint8_t {symbol}[];\n\n#endif\n")


if __name__ == "__main__":
    main()
