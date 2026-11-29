#!/usr/bin/env python3
"""Recycle cargo through port services and verify it after a cold start."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines


def open_recycling(emulator):
    press(emulator, "select")
    assert "PORT REPORT" in screen_lines(emulator)
    press(emulator, "a")
    for _ in range(4):
        if "> CARGO RECYCLE" in screen_lines(emulator):
            press(emulator, "a")
            return screen_lines(emulator)
        press(emulator, "down")
    raise AssertionError(f"Cargo recycling is missing from port services: {screen_lines(emulator)}")


def check_recycling(emulator):
    press(emulator, "start", settle=6000)
    open_hub_option(emulator, "MARKET")
    press(emulator, "a")
    press(emulator, "up")
    press(emulator, "a", settle=520)
    press(emulator, "b")
    credits = screen_lines(emulator)[3]
    assert credits.startswith("Credits: "), credits

    rows = open_recycling(emulator)
    assert rows[2] == "CARGO RECYCLE" and rows[15].startswith("Used bays: 2/"), rows
    assert int(rows[4].split()[-1]) == 2, rows
    press(emulator, "a")
    press(emulator, "up")
    assert "Quantity: 2 / 2" in screen_lines(emulator)
    press(emulator, "b")
    assert screen_lines(emulator) == rows, "Canceling recycling changed the hold"

    press(emulator, "a")
    assert "Quantity: 1 / 2" in screen_lines(emulator)
    press(emulator, "a", settle=520)
    rows = screen_lines(emulator)
    assert rows[15].startswith("Used bays: 1/") and int(rows[4].split()[-1]) == 1, rows
    for _ in range(3):
        press(emulator, "b")
    assert screen_lines(emulator)[3] == credits, "Recycling changed the cash balance"


def main(build_rom):
    with TemporaryDirectory(prefix="starport-recycle-") as directory:
        rom = Path(directory) / "recycle.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        try:
            check_recycling(emulator)
        finally:
            emulator.stop()

        emulator = boot(rom)
        try:
            assert "A: CONTINUE" in screen_lines(emulator)
            press(emulator, "a", settle=520)
            rows = open_recycling(emulator)
            assert rows[15].startswith("Used bays: 1/") and int(rows[4].split()[-1]) == 1, rows
        finally:
            emulator.stop(save=False)
    print("PASS: cargo recycling quantity, cancellation, unchanged cash, and persistence")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
