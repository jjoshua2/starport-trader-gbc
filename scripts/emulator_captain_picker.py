#!/usr/bin/env python3
"""Independent name lists, cancellation, duplicate guard and cold resume."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_defeat_test import boot, press, screen_lines, open_hub_option


def options(p):
    rows = screen_lines(p)
    assert rows[0] == "CHOOSE CAPTAIN", rows
    parts = [row.replace(">", "").replace("*", "").split() for row in rows[5:10]]
    assert all(len(row) == 2 for row in parts), rows
    first, last = map(list, zip(*parts))
    assert len(set(first)) == len(set(last)) == 5, rows
    return first, last


def main(build_rom):
    with TemporaryDirectory(prefix="starport-captain-picker-") as temp:
        rom = Path(temp) / "picker.gbc"
        shutil.copyfile(build_rom, rom)
        p = boot(rom)
        press(p, "select")
        assert "AUTO NAME" in screen_lines(p)
        press(p, "select")
        f, l = options(p)
        press(p, "down")
        press(p, "right")
        press(p, "down")
        assert screen_lines(p)[2] == f"{f[1]} {l[1]}"
        press(p, "start")
        f2, l2 = options(p)
        assert f2 == f and l2 != l
        assert screen_lines(p)[2] == f"{f[1]} {l2[0]}"
        press(p, "left")
        press(p, "start")
        f3, l3 = options(p)
        assert f3 != f2 and l3 == l2
        press(p, "b")
        assert "AUTO NAME" in screen_lines(p)
        # Custom names remain possible, and known names are rejected.
        press(p, "select")
        press(p, "select")
        press(p, "a")
        assert "COMMANDER" in screen_lines(p)
        press(p, "a", settle=6000)
        assert "Credits: 1000" in screen_lines(p)
        press(p, "b")
        p.stop()
        ram = rom.with_suffix(".gbc.ram")
        before = ram.read_bytes()
        p = boot(rom)
        press(p, "select")
        press(p, "select")
        press(p, "select")
        press(p, "a", settle=1200)
        assert "NAME ALREADY USED" in screen_lines(p), screen_lines(p)
        press(p, "b")
        press(p, "b")
        press(p, "b")
        p.stop()
        assert ram.read_bytes() == before, "Cancelled picker changed saved state"
        p = boot(rom)
        press(p, "select")
        press(p, "select")
        options(p)
        chosen = screen_lines(p)[2]
        press(p, "a", settle=1200)
        assert chosen in screen_lines(p)
        press(p, "a")
        assert "START A NEW CAREER" in screen_lines(p)
        press(p, "a", settle=6000)
        assert "Credits: 1000" in screen_lines(p)
        open_hub_option(p, "CAREER")
        assert chosen in screen_lines(p)
        press(p, "b")
        press(p, "b")
        p.stop()
        p = boot(rom)
        press(p, "a", settle=1200)
        open_hub_option(p, "CAREER")
        assert chosen in screen_lines(p)
        p.stop()
    print("PASS: five first and surname choices, independent refresh, custom collision, cancel, persisted captain")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
