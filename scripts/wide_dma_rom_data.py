#!/usr/bin/env python3
"""Build diagnostic-only aligned ROM bank from the exact editable raw hulls.

The bank-1 module has a single 4480-byte data object and no routines.
The probe explicitly verifies its linked address, alignment, payload,
selected bank and resulting VRAM bytes before accepting any measurements.
"""
from pathlib import Path
import re
import sys

source=Path("src/wide_battle_tiles.h").read_text()
section=source.split("wide_hulls[10][448u]={",1)[1].split("};",1)[0]
values=re.findall(r"0x[0-9a-fA-F]{2}",section)
assert len(values)==4480
lines=["/* Generated standalone probe data; GPL-2.0-or-later. */",
       "#pragma bank 1", "#include <stdint.h>",
       "const uint8_t wide_direct_rom[10][448u]={"+section+"};"]
Path(sys.argv[1]).write_text("\n".join(lines)+"\n")
