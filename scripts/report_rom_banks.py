#!/usr/bin/env python3
"""Exact per-bank linker budget for 16–256-bank GBDK MBC5 cartridges."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
from pathlib import Path
import re

BANK_SIZE = 0x4000
BANK_COUNT = 16
FIXED = ("_CODE", "_HOME", "_INITIALIZER", "_GSINIT", "_GSFINAL")
AREA = re.compile(r"(_[A-Za-z0-9_]+)\s+([0-9A-Fa-f]{8})\s+"
                  r"([0-9A-Fa-f]{8})\s+=\s+(\d+)\. bytes \(REL,CON\)")


def bank_budget(map_text, bank_count=BANK_COUNT):
    if bank_count not in (16, 32, 64, 128, 256):
        raise ValueError("Unsupported ROM bank count")
    areas = {}
    for line in map_text.splitlines():
        fields = line.split(maxsplit=1)
        if not fields:
            continue
        name = fields[0]
        # Identify ROM area records before parsing their fields. A malformed
        # extra record must not disappear before overlap/capacity validation.
        if name not in FIXED and not name.startswith("_CODE_"):
            continue
        match = AREA.fullmatch(line.strip())
        if match is None:
            raise ValueError(f"Malformed ROM area: {line.strip()}")
        name, addr, size, decimal = match.groups()
        start, length = int(addr, 16), int(size, 16)
        if length != int(decimal) or name in areas:
            raise ValueError(f"Invalid or duplicate area: {name}")
        areas[name] = (start, length)
    required = set(FIXED) | {f"_CODE_{b}" for b in range(1, BANK_COUNT)}
    allowed = set(FIXED) | {f"_CODE_{b}" for b in range(1, bank_count)}
    if not required.issubset(areas) or not areas.keys() <= allowed:
        raise ValueError(f"Unexpected ROM sections: missing {required-areas.keys()}, "
                         f"extra {areas.keys()-allowed}")
    fixed = sorted((start, start+length, name) for name,(start,length)
                   in areas.items() if name in FIXED)
    # Fixed bank header/vector area is reserved. Report contiguous free tail,
    # not the total holes in vectors/header or alignment padding.
    end = 0x200
    for start, stop, name in fixed:
        if start < end or stop > BANK_SIZE:
            raise ValueError(f"Fixed ROM overlap/overflow: {name} {start:#x}-{stop:#x}")
        end = stop
    rows = [{"bank": 0, "code_bytes": sum(areas[n][1] for n in FIXED),
             "free_tail_bytes": BANK_SIZE-end}]
    for b in range(1, bank_count):
        # The legacy occupied banks are required above. Newly available
        # banks need not have a linker section until they are used.
        start, length = areas.get(f"_CODE_{b}", ((b << 16) + 0x4000, 0))
        if start != (b << 16) + 0x4000 or length > BANK_SIZE:
            raise ValueError(f"Bank {b} address/size invalid: {start:#x}, {length} bytes")
        rows.append({"bank": b, "code_bytes": length, "free_tail_bytes": BANK_SIZE-length})
    return rows


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("map", type=Path)
    p.add_argument("rom", type=Path)
    p.add_argument("--commit", required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    rom = args.rom.read_bytes()
    if len(rom) % BANK_SIZE or len(rom)//BANK_SIZE not in (16,32,64,128,256):
        raise ValueError("Unexpected cartridge ROM length")
    if not 3 <= rom[0x148] <= 7 or len(rom) != (32768 << rom[0x148]):
        raise ValueError("ROM header/size mismatch")
    rows = bank_budget(args.map.read_text(), len(rom)//BANK_SIZE)
    # Linker overflow into a previously empty bank must not be hidden
    # by the expanded capacity. Only padding is permitted in empty banks.
    for row in rows[1:]:
        if not row["code_bytes"]:
            start = row["bank"] * BANK_SIZE
            if set(rom[start:start+BANK_SIZE]) - {0, 255}:
                raise ValueError(f"Unexpected data in empty bank {row['bank']}")
    report = {"source_commit": args.commit, "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "bank_size": BANK_SIZE, "banks": rows,
              "scope": "Linked REL,CON code sections; fixed bank excludes header/vector gaps."}
    args.output.write_text(json.dumps(report, indent=2)+"\n")
    print("ROM bank | Linked code bytes | Contiguous tail bytes")
    for row in rows:
        print(f"{row['bank']:8d} | {row['code_bytes']:17d} | {row['free_tail_bytes']:21d}")
    print("PASS: exact per-bank ROM placement and capacity")


if __name__ == "__main__":
    main()
