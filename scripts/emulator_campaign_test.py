#!/usr/bin/env python3
"""Play campaign contracts on a fresh cartridge and cold-restore progress."""
from pathlib import Path
import re
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_career_replay import Playthrough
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


def close_contracts(emulator):
    for _ in range(3):
        press(emulator, "b")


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
    warp_from_chart(emulator, destination, contact=contact)


def warp_from_chart(emulator, destination, *, contact=None):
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


def open_shipyard_action(emulator, label):
    open_hub_option(emulator, "SHIPYARD")
    for _ in range(6):
        if f">{label}" in screen_lines(emulator):
            press(emulator, "a")
            return
        press(emulator, "down")
    raise AssertionError(f"Missing shipyard action {label!r}: {screen_lines(emulator)}")


def refuel(emulator):
    open_shipyard_action(emulator, "FILL FUEL")
    press(emulator, "b")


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

        refuel(emulator)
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


def plot_from_contract(emulator, destination):
    rows = screen_lines(emulator)
    assert "SEL: PLOT ON CHART" in rows and rows[12] == destination, rows
    press(emulator, "select", settle=80)
    rows = screen_lines(emulator)
    assert rows[2] == "GALAXY NAVIGATOR" and rows[14] == destination, rows


def select_corsair(emulator):
    open_contracts(emulator)
    press(emulator, "down")
    press(emulator, "down")
    rows = screen_lines(emulator)
    assert rows[7] == "> Rust Corsair", rows
    return rows


def buy_firefly(replay):
    open_shipyard_action(replay.emulator, "BUY SHIP")
    rows = replay.rows()
    assert rows[4].startswith("Firefly") and rows[10].startswith("W:1 S:1 G:1"), rows
    if "NOT SOLD HERE" in rows:
        replay.press("b")
        replay.press("up")
        replay.press("up")
        replay.press("b")
        return False
    replay.press("a")
    assert "A: CONFIRM TRADE" in replay.rows(), replay.rows()
    replay.press("a", settle=520)
    assert "Firefly SHIPYARD" in replay.rows(), replay.rows()
    replay.press("b")
    return True


def upgrade_ship_by_trading(replay):
    for voyage in range(100):
        credits, _, goods, route = replay.plan()
        if credits >= 25_750 and buy_firefly(replay):
            return voyage
        assert route, "Could not find a Firefly for sale"
        good, index, count, expected = map(int, route[0].split())
        if good < goods:
            replay.trade("BUY", good, goods)
        replay.warp(route[1], index, count)
        if good < goods:
            replay.trade("SELL", good, goods)
        replay.service_ship()
        assert f"Credits: {expected}" in replay.rows(), replay.rows()
    raise AssertionError("Ship upgrade could not be funded and purchased within 100 voyages")


def open_beacon(emulator):
    open_services(emulator)
    for _ in range(8):
        if "> NAV BEACON" in screen_lines(emulator):
            press(emulator, "a")
            return
        press(emulator, "down")
    raise AssertionError(f"Missing beacon service: {screen_lines(emulator)}")


def check_courier(build_rom, rom, out, planner):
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

        plot_from_contract(emulator, site)
        press(emulator, "b")
        assert screen_lines(emulator) == rows, "Chart cancel did not restore the selected contract"
        plot_from_contract(emulator, site)
        warp_from_chart(emulator, site, contact="DISTRESS BEACON")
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
        plot_from_contract(emulator, home)
        chart = screen_lines(emulator)
        assert chart[15].startswith("Fuel needed:") and chart[16] == "OUT OF RANGE", chart
        press(emulator, "a")
        assert screen_lines(emulator) == chart, "An unreachable pinned route opened warp confirmation"
        press(emulator, "b")
        assert screen_lines(emulator) == rows, "Chart cancel did not restore the report"
        close_contracts(emulator)
        refuel(emulator)
        warp_to(emulator, home)

        select_courier(emulator)
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert rows[9] == "Status: REPORT" and "Free a gear slot" in rows, rows
        close_contracts(emulator)
        refuel(emulator)
        open_beacon(emulator)
        assert "A: SET BEACON" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert rows[8] == home and "Beacon is here" in rows, rows
    finally:
        emulator.stop()

    replay = Playthrough(rom, planner)
    emulator = replay.emulator
    try:
        press(emulator, "a", settle=900)
        assert screen_lines(emulator)[1] == home, screen_lines(emulator)
        voyages = upgrade_ship_by_trading(replay)
        if screen_lines(emulator)[1] != home:
            open_beacon(emulator)
            rows = screen_lines(emulator)
            assert rows[8] == home and "A: JUMP TO BEACON" in rows, rows
            press(emulator, "a", settle=900)
            dock_at(emulator, home)

        select_courier(emulator)
        press(emulator, "a", settle=520)
        assert screen_lines(emulator)[9] == "Status: DONE", screen_lines(emulator)
        emulator.screen.image.save(out / "cold-courier-complete.png")
    finally:
        emulator.stop()

    emulator = boot(rom)
    try:
        press(emulator, "a", settle=900)
        rows = select_courier(emulator)
        assert rows[9] == "Status: DONE", rows
        close_contracts(emulator)
        open_shipyard_action(emulator, "SELL EQUIPMENT")
        press(emulator, "right")
        rows = screen_lines(emulator)
        assert rows[3:5] == ["EQUIPMENT SELL", "SHIELDS SLOT 1"] and rows[6] == "Lightning shield", rows
    finally:
        emulator.stop(save=False)
    return voyages


def open_laser_slot(emulator, weapon):
    open_shipyard_action(emulator, "SELL EQUIPMENT")
    rows = screen_lines(emulator)
    assert rows[3:5] == ["EQUIPMENT SELL", "LASERS SLOT 1"] and rows[6] == weapon, rows


def check_corsair(build_rom, rom, out):
    shutil.copyfile(build_rom, rom)
    emulator = boot(rom)
    try:
        start_career(emulator)
        home = screen_lines(emulator)[1]
        select_corsair(emulator)
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        site = rows[12]
        assert rows[9] == "Status: ACTIVE" and site and site != home, rows
        close_contracts(emulator)

        warp_to(emulator, site, contact="RUST CORSAIR")
        emulator.screen.image.save(out / "rust-corsair-contact.png")
        for _ in range(100):
            rows = screen_lines(emulator)
            assert "SHIP DESTROYED" not in rows, rows
            if rows[4] != "RUST CORSAIR":
                break
            press(emulator, "select")  # Attack using the installed Pulse laser.
        else:
            raise AssertionError(f"Corsair battle did not resolve: {rows}")
        dock_at(emulator, site)
        rows = select_corsair(emulator)
        assert rows[9] == "Status: REPORT" and rows[12] == home, rows
        close_contracts(emulator)

        refuel(emulator)
        open_shipyard_action(emulator, "REPAIR HULL")
        press(emulator, "b")
        warp_to(emulator, home)

        rows = select_corsair(emulator)
        assert rows[9] == "Status: REPORT" and rows[12] == home, rows
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert rows[9] == "Status: REPORT" and "Free a gear slot" in rows, rows
        close_contracts(emulator)

        open_laser_slot(emulator, "Pulse laser")
        press(emulator, "a")
        assert "A: CONFIRM SELL" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "a", settle=520)
        assert screen_lines(emulator)[6] == "(empty slot)", screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "b")
        select_corsair(emulator)
        press(emulator, "a", settle=520)
        assert screen_lines(emulator)[9] == "Status: DONE", screen_lines(emulator)
        emulator.screen.image.save(out / "rust-corsair-complete.png")
    finally:
        emulator.stop()

    emulator = boot(rom)
    try:
        press(emulator, "a", settle=900)
        assert screen_lines(emulator)[1] == home, screen_lines(emulator)
        rows = select_corsair(emulator)
        assert rows[9] == "Status: DONE", rows
        close_contracts(emulator)
        open_laser_slot(emulator, "Morgan's laser")
    finally:
        emulator.stop(save=False)


def main(build_rom, planner):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-campaign-") as temp:
        check_contract(build_rom, Path(temp) / "campaign.gbc", out)
        voyages = check_courier(build_rom, Path(temp) / "courier.gbc", out, planner)
        check_corsair(build_rom, Path(temp) / "corsair.gbc", out)
    print("PASS: Relay Survey acceptance, round trip, lasting news, and saved Fuel Compactor")
    print("PASS: Cold Courier chart pin and return, travel contact, dock retry and cold recorder recovery")
    print(f"PASS: traded for a Firefly in {voyages} voyages, claimed Courier shield and cold-restored it")
    print("PASS: Rust Corsair battle, blocked and successful laser claim, and cold restore")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]).resolve())
