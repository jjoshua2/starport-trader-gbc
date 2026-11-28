#!/usr/bin/env python3
"""Buy a ship, hire a specialist, and verify the crew after power cycling."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_charter_test import fund_career
from emulator_defeat_test import boot, open_hub_option, press, screen_lines


def select_shipyard(emulator, action):
    for _ in range(6):
        if f">{action}" in screen_lines(emulator):
            press(emulator, "a")
            return
        press(emulator, "down")
    raise AssertionError(f"Shipyard action {action!r} missing: {screen_lines(emulator)}")


def browse_bumblebee(emulator):
    select_shipyard(emulator, "BUY SHIP")
    press(emulator, "down")
    press(emulator, "down")
    rows = screen_lines(emulator)
    assert "Bumblebee" in rows and "Crew berths: 1" in rows, rows
    return "NOT SOLD HERE" not in rows


def start_at_crew_shipyard(rom):
    for delay in range(0, 64, 2):
        emulator = boot(rom)
        emulator.tick(delay)
        press(emulator, "start", settle=2500)
        open_hub_option(emulator, "SHIPYARD")
        if browse_bumblebee(emulator):
            press(emulator, "b")
            return emulator
        emulator.stop(save=False)
    raise AssertionError("No tested starting galaxy had a Bumblebee for sale")


def assert_hired(emulator):
    rows = screen_lines(emulator)
    assert "Berths: 1/1" in rows and "Wages: 22 cr/warp" in rows, rows
    assert ">TRADER    ABOARD" in rows and "Current skill: 7" in rows, rows


def main(build_rom):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-crew-") as temp:
        rom = Path(temp) / "crew.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = start_at_crew_shipyard(rom)
        select_shipyard(emulator, "CREW")
        press(emulator, "a")
        rows = screen_lines(emulator)
        assert "Berths: 0/0" in rows and "NO FREE CREW BERTH" in rows, rows
        press(emulator, "b")
        press(emulator, "b")
        fund_career(emulator)
        open_hub_option(emulator, "SHIPYARD")
        assert browse_bumblebee(emulator)
        press(emulator, "a")
        press(emulator, "a", settle=500)
        shipyard = screen_lines(emulator)
        assert "Bumblebee SHIPYARD" in shipyard, shipyard
        cash = int(shipyard[3].removeprefix("Credits: "))
        select_shipyard(emulator, "CREW")
        press(emulator, "down")
        press(emulator, "down")
        assert "Sign-on: 22 cr" in screen_lines(emulator)
        press(emulator, "a", settle=450)
        assert_hired(emulator)
        emulator.screen.image.save(out / "crew-contract.png")
        press(emulator, "b")
        assert f"Credits: {cash - 22}" in screen_lines(emulator)
        press(emulator, "b")
        open_hub_option(emulator, "GALAXY MAP")
        press(emulator, "a")
        assert "Crew/cover: 22" in screen_lines(emulator)
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=900)
        open_hub_option(emulator, "SHIPYARD")
        select_shipyard(emulator, "CREW")
        press(emulator, "down")
        press(emulator, "down")
        assert_hired(emulator)
        press(emulator, "a", settle=450)
        rows = screen_lines(emulator)
        assert "Berths: 0/1" in rows and "Wages: 0 cr/warp" in rows, rows
        assert "Current skill: 5" in rows, rows
        press(emulator, "b")
        assert f"Credits: {cash - 22}" in screen_lines(emulator)
        emulator.stop()
    print("PASS: shipyard berth limits, crew contracts, wages, skill and cartridge restart")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
