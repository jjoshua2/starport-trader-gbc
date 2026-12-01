#!/usr/bin/env python3
"""Populate diagnostic-only upper-bank signatures and update global checksum."""
from pathlib import Path
import sys

BANK = 16384
path = Path(sys.argv[1])
data = bytearray(path.read_bytes())
assert len(data) == 256 * BANK
assert data[0x147:0x14a] == bytes((0x1b, 7, 3))
# The diagnostic code must not occupy the signature region in any bank.
for bank in range(2, 256):
    start = (bank + 1) * BANK - 16
    if any(v not in (0, 255) for v in data[start:start+16]):
        raise ValueError(f"bank {bank} signature overlaps linked data")
    data[start:start+16] = bytes(((bank * 13) ^ i ^ 0xa5) & 255
                                 for i in range(16))
data[0x14e:0x150] = b"\x00\x00"
data[0x14e:0x150] = (sum(data) & 65535).to_bytes(2, "big")
path.write_bytes(data)
