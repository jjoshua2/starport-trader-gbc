#!/usr/bin/env python3
"""Verify current-format charter results and rankings survive restart."""
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, press, screen_lines, title_state, open_title_menu


def main(build_rom, planner):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-preview-career-") as temp:
        rom = Path(temp) / "preview-career.gbc"
        shutil.copyfile(build_rom, rom)
        ram = rom.with_suffix(".gbc.ram")
        saved_result = subprocess.check_output([Path(planner).resolve(), "--preview-charter"])
        assert len(saved_result) == 32768
        ram.write_bytes(saved_result)

        emulator = boot(rom)
        assert title_state(emulator)=="result"
        press(emulator, "a", settle=900)
        ending = screen_lines(emulator)
        assert "SETTLEMENT FOUNDED" in ending and "Credits: 1234" in ending, ending
        emulator.screen.image.save(out / "preview-settlement-ending.png")
        press(emulator, "a")
        rankings = screen_lines(emulator)
        assert "1. MOON VICTORY" in rankings and "2. EMPTY" in rankings, rankings
        score = next(line for line in ending if line.startswith("Score: "))
        assert score in rankings, rankings
        emulator.screen.image.save(out / "preview-settlement-rankings.png")
        emulator.stop()
        assert ram.read_bytes() == saved_result, "Viewing the preview result changed SRAM"

        emulator = boot(rom)
        press(emulator, "a", settle=900)
        assert screen_lines(emulator) == ending, screen_lines(emulator)
        press(emulator, "a")
        assert screen_lines(emulator) == rankings, screen_lines(emulator)
        press(emulator, "b")
        open_title_menu(emulator)
        press(emulator, "start")
        assert "START A NEW CAREER" in screen_lines(emulator)
        press(emulator, "a", settle=2500)
        assert "Credits: 1000" in screen_lines(emulator)
        emulator.stop()

        emulator = boot(rom)
        open_title_menu(emulator)
        press(emulator, "down")
        assert screen_lines(emulator) == rankings, screen_lines(emulator)
        emulator.stop()
    print("PASS: preview charter result and exact ranking survive reboot and a new career")


if __name__ == "__main__":
    main(*sys.argv[1:])
