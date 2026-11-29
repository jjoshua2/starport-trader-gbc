#!/usr/bin/env python3
"""Verify ship sprites, named crew hiring, and reserve crew dismissal."""
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines
from generate_hangar_tiles import HULLS, flight_sprite, tile_rows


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
    # The tilemap also contains the portrait to the right of the name.
    assert rows[4][:12].strip() == "Bumblebee" and "Crew berths: 1" in rows, rows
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


def fund_career(emulator):
    # Find the fresh balance followed by empty debt, cost basis and day count.
    # Change only fixture cash. The ROM writes SRAM through its usual save path.
    wram_base = 0xC000
    wram = bytes(emulator.memory[wram_base:0xD000])
    opening_balance = (1000).to_bytes(4, "little") + bytes(4 + 10 * 4 + 2)
    offset = wram.find(opening_balance)
    assert offset >= 0 and wram.find(opening_balance, offset + 1) == -1
    address = wram_base + offset
    emulator.memory[address:address + 4] = list((200000).to_bytes(4, "little"))
    press(emulator, "start", settle=450)


def assert_no_crew_menu(emulator):
    rows = screen_lines(emulator)
    assert rows[2].endswith("SHIPYARD"), rows
    assert not any(row.lstrip(">") == "CREW" for row in rows), rows


def recruit_named_crew(emulator):
    select_shipyard(emulator, "CREW")
    rows = screen_lines(emulator)
    assert "Berths: 0/1" in rows and "Wages: 0 cr/warp" in rows, rows
    name = rows[12]
    wages_and_bonuses = {
        "Sable Osei": (32, 3),
        "Niko Vale": (42, 4),
        "Mara Quill": (25, 2),
        "Tess Hadi": (30, 3),
    }
    assert name in wages_and_bonuses and "A HIRE    B BACK" in rows, rows
    wage, bonus = wages_and_bonuses[name]
    assert f"+{bonus} skill, {wage} cr/warp" in rows, rows
    press(emulator, "a", settle=450)
    assert_hired(emulator, name, wage, bonus)
    return name, wage, bonus


def assert_hired(emulator, name, wage, bonus):
    rows = screen_lines(emulator)
    assert "Berths: 1/1" in rows and f"Wages: {wage} cr/warp" in rows, rows
    assert name in rows and f"Current skill: {5 + bonus}" in rows, rows
    assert "A DISMISS  B BACK" in rows, rows


def verify_flight_sprite(emulator, out):
    hull = next(model for model in HULLS if model.name == "Bumblebee")
    expected = bytes(byte for tile in tile_rows(flight_sprite(hull)) for byte in tile)
    tile = 224
    start = 0x8000 + 16 * tile
    press(emulator, "b")
    open_hub_option(emulator, "GALAXY MAP")
    press(emulator, "a")
    press(emulator, "a", settle=1)
    for _ in range(125):
        emulator.tick(4)
        if (
            emulator.memory[0xFF40] & 2
            and emulator.memory[0xFE02] == tile
            and emulator.memory[0xFE03] & 8
            and bytes(emulator.memory[1, start : start + len(expected)]) == expected
            and "ARRIVING AT" in screen_lines(emulator)
        ):
            emulator.screen.image.save(out / "bumblebee-in-flight.png")
            return
    raise AssertionError("Purchased Bumblebee sprite did not appear in the arrival scene")


def main(build_rom, planner):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-crew-") as temp:
        rom = Path(temp) / "crew.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = start_at_crew_shipyard(rom)
        assert_no_crew_menu(emulator)
        press(emulator, "b")
        fund_career(emulator)
        open_hub_option(emulator, "SHIPYARD")
        assert browse_bumblebee(emulator)
        press(emulator, "a")
        press(emulator, "a", settle=500)
        assert "Bumblebee SHIPYARD" in screen_lines(emulator)
        hired = recruit_named_crew(emulator)
        emulator.screen.image.save(out / "named-crew-contract.png")
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=900)
        open_hub_option(emulator, "SHIPYARD")
        select_shipyard(emulator, "CREW")
        assert_hired(emulator, *hired)
        press(emulator, "a", settle=450)
        assert "Berths: 0/1" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "b")
        verify_flight_sprite(emulator, out)
        emulator.stop()

        ram_file = rom.with_suffix(".gbc.ram")
        saved_contract = subprocess.check_output([str(planner.resolve()), "--preview-crew"])
        assert len(saved_contract) == 8192
        ram_file.write_bytes(saved_contract)
        emulator = boot(rom)
        press(emulator, "a", settle=900)
        open_hub_option(emulator, "SHIPYARD")
        shipyard = screen_lines(emulator)
        assert "Bumblebee SHIPYARD" in shipyard, shipyard
        cash_line = shipyard[3]
        select_shipyard(emulator, "CREW")
        rows = screen_lines(emulator)
        assert "Berths: 1/1" in rows and "Wages: 24 cr/warp" in rows, rows
        assert ">PILOT     ABOARD" in rows and "Current skill: 7" in rows, rows
        assert "Reserve contract" in rows, rows
        assert "A DISMISS  B BACK" in rows, rows
        emulator.screen.image.save(out / "legacy-crew-contract.png")
        press(emulator, "down")
        press(emulator, "a")
        assert "NO FREE BERTH" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "up")
        press(emulator, "a", settle=450)
        assert "Berths: 0/1" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "b")
        assert cash_line in screen_lines(emulator)
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=900)
        open_hub_option(emulator, "SHIPYARD")
        assert cash_line in screen_lines(emulator)
        select_shipyard(emulator, "CREW")
        assert "Berths: 0/1" in screen_lines(emulator), screen_lines(emulator)
        emulator.stop()
    print("PASS: purchased sprites, named crew after restart and persistent reserve dismissal")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
