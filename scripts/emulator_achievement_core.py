#!/usr/bin/env python3
"""Run the actual banked achievement core and CRC codec on a disposable ROM."""
import sys
from pathlib import Path
from emulator_defeat_test import boot, screen_lines

p = boot(Path(sys.argv[1]))
try:
    for _ in range(40):
        rows = screen_lines(p)
        assert not any(row.startswith("FAIL:") for row in rows), rows
        if "ACH CORE PASS" in rows:
            assert "4 PROFILES / 2 COPIES" in rows and "165 BYTE EXTENSION" in rows, rows
            print("PASS: actual GBDK game commands, banked achievement codec, four SRAM profiles and torn commit recovery")
            break
        p.tick(120)
    else:
        raise AssertionError(rows)
finally:
    p.stop(save=False)
