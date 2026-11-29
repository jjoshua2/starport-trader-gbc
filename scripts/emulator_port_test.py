#!/usr/bin/env python3
"""Verify controller navigation, live port data, and reduced motion in the GBC ROM."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines


def check_port_report(emulator):
    hub = screen_lines(emulator)
    press(emulator, "select")
    report = screen_lines(emulator)
    assert report[:2] == hub[:2] and "PORT REPORT" in report, report
    assert report[4] == "Government" and report[5], report
    assert report[6] in {f"Tech level: {level}/7" for level in range(8)}, report
    assert report[8] in {"Market: Steady", "Market: Conflict", "Market: Drought",
                         "Market: Disrupted"}, report
    assert report[9] in {f"Goods in stock: {count}" for count in range(11)}, report
    assert report[11] in {f"Police patrols: {rating}/7" for rating in range(8)}, report
    assert report[12] in {f"Pirate activity: {rating}/7" for rating in range(8)}, report
    assert report[14] in {"OK: Blasters", "Ban: Blasters"}, report
    assert report[15] in {"OK: Alien Crystals", "Ban: Alien Crystals"}, report
    emulator.screen.image.save("build/smoke/port-report.png")
    press(emulator, "b")
    assert screen_lines(emulator) == hub, "Port Report changed the active hub"


def check_reduced_warp(emulator):
    open_hub_option(emulator, "GALAXY MAP")
    origin = screen_lines(emulator)[1]
    press(emulator, "a")
    assert screen_lines(emulator)[3].startswith("Target: "), "Warp confirmation missing"
    emulator.button_press("a")
    emulator.tick(2)
    emulator.button_release("a")
    for _ in range(150):
        emulator.tick(4)
        rows = screen_lines(emulator)
        assert "ARRIVING AT" not in rows, "Reduced motion still played the arrival cinematic"
        if rows[0] == "STARPORT TRADER" and rows[1] not in ("", origin):
            return
    raise AssertionError("Warp did not reach a new system with reduced motion")


def check_saved_preferences(rom):
    emulator = boot(rom)
    try:
        press(emulator, "right")
        press(emulator, "a")
        press(emulator, "select")
        press(emulator, "b")
        press(emulator, "b")
    finally:
        emulator.stop()

    emulator = boot(rom)
    try:
        title = screen_lines(emulator)
        assert "B: SOUND OFF" in title and "A: CONTINUE" not in title, title
        press(emulator, "right")
        rows = screen_lines(emulator)
        assert "Reduced motion: ON" in rows and "SEL: MUSIC OFF" in rows, rows
    finally:
        emulator.stop(save=False)


def main(build_rom):
    Path("build/smoke").mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-port-") as temp:
        rom = Path(temp) / "port.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        try:
            press(emulator, "right")
            rows = screen_lines(emulator)
            assert "FLIGHT CONTROLS" in rows and "Reduced motion: OFF" in rows, rows
            press(emulator, "a")
            assert "Reduced motion: ON" in screen_lines(emulator)
            emulator.screen.image.save("build/smoke/flight-controls.png")
            press(emulator, "b")
            title = emulator.screen.image.tobytes()
            emulator.tick(36)
            assert title == emulator.screen.image.tobytes(), "Reduced-motion title drifted"
            press(emulator, "start", settle=6000)
            check_port_report(emulator)
            check_reduced_warp(emulator)
        finally:
            emulator.stop(save=False)
        preferences_rom = Path(temp) / "preferences.gbc"
        shutil.copyfile(build_rom, preferences_rom)
        check_saved_preferences(preferences_rom)
    print("PASS: Flight Controls, local Port Report, reduced motion and cartridge preferences")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
