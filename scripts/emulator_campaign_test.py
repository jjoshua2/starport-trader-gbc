#!/usr/bin/env python3
"""Complete a fresh campaign contract and verify its progress in cartridge SRAM."""
from pathlib import Path
import re
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines


def open_services(emulator):
    press(emulator, "select")
    assert "PORT REPORT" in screen_lines(emulator), screen_lines(emulator)
    press(emulator, "a")
    rows = screen_lines(emulator)
    assert any(row == "> CONTRACTS" for row in rows), rows


def open_contracts(emulator):
    open_services(emulator)
    press(emulator, "a")
    rows = screen_lines(emulator)
    assert "FLIGHT CONTRACTS" in rows and rows[5] == "> Relay Survey", rows
    assert rows[6:8] == ["Cold Courier", "Rust Corsair"], rows
    return rows


def verify_news(emulator, headline):
    press(emulator, "b")  # Contracts to Services.
    press(emulator, "down")
    rows = screen_lines(emulator)
    assert "> NEWS" in rows, rows
    press(emulator, "a")
    rows = screen_lines(emulator)
    assert "PORT NEWS" in rows and rows[9] == headline, rows
    # News -> Services -> Port Report -> hub.
    for _ in range(3):
        press(emulator, "b")


def warp_to(emulator, destination, *, contact=None):
    open_hub_option(emulator, "GALAXY MAP")
    rows = screen_lines(emulator)
    match = re.match(r"Routes:(\d+)", rows[13])
    assert match is not None, rows
    for _ in range(int(match[1])):
        if rows[14] == destination:
            break
        press(emulator, "down", settle=72)
        rows = screen_lines(emulator)
    else:
        raise AssertionError(f"Survey route to {destination} was out of range: {rows}")
    press(emulator, "a")
    assert screen_lines(emulator)[3] == f"Target: {destination}", screen_lines(emulator)
    press(emulator, "a", settle=900)
    if contact is not None:
        rows = screen_lines(emulator)
        assert rows[1] == destination and rows[4] == contact, rows
        return
    dock_at(emulator, destination)


def dock_at(emulator, destination):
    for _ in range(100):
        rows = screen_lines(emulator)
        assert rows[1] == destination, rows
        if rows[17] == "START: SAVE":
            return
        assert "SPACE ENCOUNTER" in rows, rows
        hostile = rows[4] == "PIRATE SHIP" or any(
            row.startswith("> ATTACK") for row in rows[13:17]
        )
        press(emulator, "b" if hostile else "a")
    raise AssertionError(f"Voyage to {destination} could not dock: {rows}")


def start_career(emulator):
    # Use the normal options to keep test travel short and battles forgiving.
    press(emulator, "right")
    press(emulator, "a")
    press(emulator, "b")
    press(emulator, "select")
    press(emulator, "up")
    press(emulator, "left")
    press(emulator, "left")
    assert any("BEGINNER" in row for row in screen_lines(emulator)), screen_lines(emulator)
    press(emulator, "a", settle=6000)


def check_contract(build_rom, rom, out):
    shutil.copyfile(build_rom, rom)
    emulator = boot(rom)
    try:
        start_career(emulator)
        home = screen_lines(emulator)[1]
        rows = open_contracts(emulator)
        assert rows[9] == "Status: OFFER" and rows[12] == home, rows
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        site = rows[12]
        assert rows[9] == "Status: ACTIVE" and site and site != home, rows
        emulator.screen.image.save(out / "relay-survey-active.png")
    finally:
        emulator.stop()

    emulator = boot(rom)
    try:
        press(emulator, "a", settle=900)
        rows = open_contracts(emulator)
        assert rows[9] == "Status: ACTIVE" and rows[12] == site, rows
        verify_news(emulator, "Relay survey active")

        warp_to(emulator, site)
        rows = open_contracts(emulator)
        assert rows[9] == "Status: ACTIVE" and rows[12] == site, rows
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert rows[9] == "Status: REPORT" and rows[12] == home, rows
        verify_news(emulator, "Relay survey logged")

        open_hub_option(emulator, "SHIPYARD")
        assert ">FILL FUEL" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "a", settle=520)
        press(emulator, "b")
        warp_to(emulator, home)

        rows = open_contracts(emulator)
        assert rows[9] == "Status: REPORT" and rows[12] == home, rows
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert rows[9] == "Status: DONE", rows
        verify_news(emulator, "Relay survey paid")
        assert re.search(r"Fuel \d+/18$", screen_lines(emulator)[4]), screen_lines(emulator)
    finally:
        emulator.stop()

    emulator = boot(rom)
    try:
        press(emulator, "a", settle=900)
        assert re.search(r"Fuel \d+/18$", screen_lines(emulator)[4]), screen_lines(emulator)
        rows = open_contracts(emulator)
        assert rows[9] == "Status: DONE", rows
        press(emulator, "a")
        assert screen_lines(emulator)[9] == "Status: DONE", "Contract could be claimed twice"
        verify_news(emulator, "Relay survey paid")
    finally:
        emulator.stop(save=False)


def select_courier(emulator):
    open_contracts(emulator)
    press(emulator, "down")
    rows = screen_lines(emulator)
    assert rows[6] == "> Cold Courier", rows
    return rows


def check_courier(build_rom, rom, out):
    shutil.copyfile(build_rom, rom)
    emulator = boot(rom)
    try:
        start_career(emulator)
        home = screen_lines(emulator)[1]
        select_courier(emulator)
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert rows[9] == "Status: ACTIVE" and rows[12] != home, rows
        site = rows[12]
        for _ in range(3):
            press(emulator, "b")

        warp_to(emulator, site, contact="DISTRESS BEACON")
        press(emulator, "b")  # Skip the contact on arrival.
        dock_at(emulator, site)
        rows = select_courier(emulator)
        assert rows[9] == "Status: ACTIVE" and rows[15] == "A: ANSWER BEACON", rows

        press(emulator, "a", settle=520)
        contact = screen_lines(emulator)
        assert contact[4:6] == ["DISTRESS BEACON", "MORNING TERN"], contact
        assert "> RECOVER RECORDER" in contact, contact
        emulator.screen.image.save(out / "cold-courier-contact.png")
    finally:
        emulator.stop()

    emulator = boot(rom)
    try:
        press(emulator, "a", settle=900)
        assert screen_lines(emulator) == contact, "Could not resume the saved distress contact"
        press(emulator, "a", settle=520)
        assert "Recorder recovered" in screen_lines(emulator), screen_lines(emulator)
        dock_at(emulator, site)
        rows = select_courier(emulator)
        assert rows[9] == "Status: REPORT" and rows[12] == home, rows
    finally:
        emulator.stop(save=False)


def main(build_rom):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-campaign-") as temp:
        check_contract(build_rom, Path(temp) / "campaign.gbc", out)
        check_courier(build_rom, Path(temp) / "courier.gbc", out)
    print("PASS: Relay Survey acceptance, round trip, lasting news, and saved Fuel Compactor")
    print("PASS: Cold Courier travel contact, dock retry, cold restore and recorder recovery")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
