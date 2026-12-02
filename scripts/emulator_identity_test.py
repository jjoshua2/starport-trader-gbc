#!/usr/bin/env python3
"""Controller-only commander naming, stats, ranking and cold-boot regression."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory
from emulator_defeat_test import open_title_menu
from emulator_defeat_test import boot, open_hub_option, press, screen_lines

def main(build_rom):
    with TemporaryDirectory(prefix="starport-identity-") as temp:
        rom=Path(temp)/"identity.gbc"
        shutil.copyfile(build_rom,rom)
        emulator=boot(rom)
        open_title_menu(emulator)
        press(emulator,"select")
        assert "NEW COMMANDER" in screen_lines(emulator)
        # Holding direction edits skills without ever committing setup.
        emulator.button_press("left")
        emulator.tick(180,render=False)
        emulator.button_release("left")
        emulator.tick(30,render=False)
        assert screen_lines(emulator)[5] == ">PILOT: 1", screen_lines(emulator)
        assert screen_lines(emulator)[3] == "Left: 4"
        emulator.button_press("right")
        emulator.tick(180,render=False)
        emulator.button_release("right")
        emulator.tick(30,render=False)
        assert screen_lines(emulator)[5] == ">PILOT: 5" and screen_lines(emulator)[3] == "Left: 0"
        press(emulator,"select")
        assert "CHOOSE CAPTAIN" in screen_lines(emulator)
        press(emulator,"select")
        assert "COMMANDER NAME" in screen_lines(emulator)
        press(emulator,"down")
        press(emulator,"b")
        assert "CHOOSE CAPTAIN" in screen_lines(emulator)
        press(emulator,"b")
        assert "AUTO NAME" in screen_lines(emulator)
        press(emulator,"select")
        press(emulator,"select")
        press(emulator,"down")
        assert "BOMMANDER" in screen_lines(emulator)
        press(emulator,"a")
        assert "BOMMANDER" in screen_lines(emulator)
        press(emulator,"a",settle=6000)
        assert "Credits: 1000" in screen_lines(emulator)
        open_hub_option(emulator,"CAREER")
        assert "BOMMANDER" in screen_lines(emulator)
        press(emulator,"right")
        rows=screen_lines(emulator)
        assert "COMMANDER STATS" in rows and "BOMMANDER" in rows
        assert "Kills: 0" in rows and "Record: Clean" in rows and "Rep: Harmless" in rows
        assert any("PILOT" in row and "5 / 5" in row for row in rows)
        press(emulator,"b")
        press(emulator,"a")
        assert "CONFIRM RETIREMENT" in screen_lines(emulator)
        press(emulator,"a")
        ending=screen_lines(emulator)
        assert "BOMMANDER" in ending
        press(emulator,"a")
        rankings=screen_lines(emulator)
        assert "1. RETIRED" in rankings and "BOMMANDER" in rankings
        emulator.stop()
        emulator=boot(rom)
        press(emulator,"a",settle=1200)
        assert screen_lines(emulator)==ending
        press(emulator,"a")
        assert screen_lines(emulator)==rankings
        emulator.stop()
    print("PASS: named commander, effective skills, kills, cancellation, named ranking and cold resume")

if __name__=="__main__":
    main(Path(sys.argv[1]))
