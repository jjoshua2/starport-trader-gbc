#!/usr/bin/env python3
"""Fail the ROM build if any direct-address lookup page is misplaced."""
import sys
from pathlib import Path
from binascii import crc_hqx

rom = Path(sys.argv[1]).read_bytes()

def verify(label, data, start, end):
    offset = rom.find(data, start, end)
    if offset < 0 or offset % 256:
        raise SystemExit(f"{label}: missing or unaligned lookup table at {offset:#x}")
    print(f"PASS: {label} table at ROM offset {offset:#x}")

squares = [x*x for x in range(256)]
masks = [((1 << x.bit_length()) - 1) for x in range(256)]
verify("square/range mask", bytes(x & 255 for x in squares) + bytes(x >> 8 for x in squares) + bytes(masks), 0x200, 0x4000)
verify("map projection", bytes(1+min(17,x*18//150) for x in range(256)) + bytes(4+min(8,y*9//110) for y in range(256)), 3*0x4000, 4*0x4000)
crc = [crc_hqx(bytes([x]),0) for x in range(256)]
verify("CRC-16", bytes(x & 255 for x in crc) + bytes(x >> 8 for x in crc), 7*0x4000, 8*0x4000)
