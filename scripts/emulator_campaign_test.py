#!/usr/bin/env python3
"""Buy the original moon, power-cycle, fly to Utopia, win and restore ranking."""
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines


def main(build_rom, planner):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-campaign-") as temp:
        rom = Path(temp) / "campaign.gbc"
        shutil.copyfile(build_rom, rom)
        ram = rom.with_suffix(".gbc.ram")
        saved = subprocess.check_output([Path(planner).resolve(), "--campaign-moon"])
        assert len(saved) == 8192
        ram.write_bytes(saved)

        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Credits: 600000" in screen_lines(emulator)
        press(emulator, "select")
        assert "A SPECIAL R QUESTS" in screen_lines(emulator)
        press(emulator, "a")
        assert "MOON FOR SALE" in screen_lines(emulator)
        assert "Price: 500000 cr" in screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-moon-offer.png")
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "right")
        assert "Claim moon at Utopia" in screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-quest-log.png")
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Credits: 100000" in screen_lines(emulator)
        press(emulator, "select")
        press(emulator, "right")
        assert "Claim moon at Utopia" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "b")
        open_hub_option(emulator, "GALAXY MAP")
        for _ in range(120):
            if screen_lines(emulator)[14] == "Utopia":
                break
            press(emulator, "down", settle=100)
        else:
            raise AssertionError("Utopia missing from reachable routes")
        press(emulator, "a")
        assert "Target: Utopia" in screen_lines(emulator)
        press(emulator, "a", settle=1500)
        for _ in range(200):
            rows = screen_lines(emulator)
            assert rows[1] == "Utopia", rows
            if "START: SAVE" in rows:
                break
            assert rows[3] == "SPACE ENCOUNTER", rows
            hostile = rows[4] == "PIRATE SHIP" or any(
                line.startswith("> ATTACK") for line in rows[13:17]
            )
            press(emulator, "b" if hostile else "a", settle=150)
        else:
            raise AssertionError("Encounter did not resolve at Utopia")
        press(emulator, "select")
        press(emulator, "a")
        assert "YOUR MOON" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        ending = screen_lines(emulator)
        assert "MOON CLAIMED" in ending, ending
        emulator.screen.image.save(out / "campaign-moon-ending.png")
        press(emulator, "a")
        rankings = screen_lines(emulator)
        assert "1. CHARTERED" in rankings, rankings
        assert next(x for x in ending if x.startswith("Score: ")) in rankings
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert screen_lines(emulator) == ending
        press(emulator, "a")
        assert screen_lines(emulator) == rankings
        emulator.stop()
    print("PASS: original moon offer, quest persistence, controller warp, Utopia victory and ranked restart")


if __name__ == "__main__":
    main(*sys.argv[1:])
