#!/usr/bin/env python3
"""Validate structural GBC header; not emulator or Chromatic verification."""
import sys
from pathlib import Path
assert len(sys.argv)==2
data=Path(sys.argv[1]).read_bytes()
assert len(data) in (16*16384,32*16384,64*16384,128*16384,256*16384), "Expected supported MBC5 ROM size"
logo=bytes.fromhex("ce ed 66 66 cc 0d 00 0b 03 73 00 83 00 0c 00 0d 00 08 11 1f 88 89 00 0e dc cc 6e e6 dd dd d9 99 bb bb 67 63 6e 0e ec cc dd dc 99 9f bb b9 33 3e")
assert data[0x104:0x134]==logo, "Bad Nintendo logo"
assert data[0x143] in (0x80,0xC0), "Not GBC-compatible"
assert data[0x147]==0x1B, "Not MBC5+RAM+battery"
assert 3<=data[0x148]<=7 and len(data)==(32768 << data[0x148]), "ROM header/size mismatch"
assert data[0x149]==0x03, "Expected 32 KiB cart SRAM (four -Wm-ya4 banks)"
check=0
for byte in data[0x134:0x14D]:check=(check-byte-1)&255
assert data[0x14D]==check, "Header checksum"
print(f"PASS: {len(data)//1024} KiB GBC ROM, logo, checksum, MBC5 and 32 KiB cart SRAM. Gameplay not tested.")
