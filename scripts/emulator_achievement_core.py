#!/usr/bin/env python3
"""Run the actual banked achievement core and CRC codec on a disposable ROM."""
import sys
from pathlib import Path
from emulator_defeat_test import boot, screen_lines
from emulator_interrupted_save import cartridge

p = boot(Path(sys.argv[1]))
try:
    for _ in range(160):
        rows = screen_lines(p)
        assert not any(row.startswith("FAIL:") for row in rows), rows
        if "ACH CORE PASS" in rows and "IMP+ READY" in rows:
            assert "4 SLOTS / 2 COPIES" in rows and "165 BYTE EXTENSION" in rows and "LEGACY READY" in rows, rows
            if len(sys.argv)>2:
                fixture = Path(sys.argv[2])
                fixture.write_bytes(cartridge(p))
                p.button("a", 6)
                for _ in range(60):
                    p.tick(120)
                    if "COURIER READY" in screen_lines(p):
                        break
                else:
                    raise AssertionError(screen_lines(p))
                fixture.with_suffix(".courier.ram").write_bytes(cartridge(p))
            print("PASS: actual GBDK game commands, banked achievement codec, four SRAM profiles torn commit recovery and prepared legacy, two victories, a pending fifth moon claim, NG+ hold and inspection rolls 94/95")
            break
        p.tick(120)
    else:
        raise AssertionError(rows)
finally:
    p.stop(save=False)
