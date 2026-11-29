#!/usr/bin/env python3
"""Play the three frontier contracts with a controller and cartridge saves."""
from pathlib import Path
import re
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_campaign_test import dock_at, open_contracts, start_career, warp_to
from emulator_defeat_test import boot, open_hub_option, press, screen_lines


CONVOY = "Glasswater Convoy"
RELAYS = "Echo Relay Array"
DISPATCH = "Lantern Dispatch"
FRONTIER_CONTRACTS = (CONVOY, RELAYS, DISPATCH)


def select_contract(emulator, contract):
    open_contracts(emulator)
    for _ in range(3 + FRONTIER_CONTRACTS.index(contract)):
        press(emulator, "down", settle=90)
    rows = screen_lines(emulator)
    assert f"> {contract}" in rows, rows
    return rows


def back_to_port(emulator):
    for _ in range(3):
        press(emulator, "b", settle=90)
    assert screen_lines(emulator)[17] == "START: SAVE", screen_lines(emulator)


def fuel_up(emulator):
    open_hub_option(emulator, "SHIPYARD")
    assert ">FILL FUEL" in screen_lines(emulator), screen_lines(emulator)
    press(emulator, "a", settle=520)
    press(emulator, "b")


def depart_on_contract(emulator, contract):
    fuel_up(emulator)
    rows = select_contract(emulator, contract)
    target = rows[12]
    assert rows[9] == "Status: ACTIVE" and "SEL: PLOT ON CHART" in rows, rows
    press(emulator, "select")
    chart = screen_lines(emulator)
    assert chart[2] == "GALAXY NAVIGATOR" and chart[14] == target, chart
    press(emulator, "b")
    assert screen_lines(emulator) == rows, "Canceling the chart changed the selected contract"
    press(emulator, "select")
    press(emulator, "a")
    assert screen_lines(emulator)[3] == f"Target: {target}", screen_lines(emulator)
    press(emulator, "a", settle=900)
    dock_at(emulator, target)
    return target


def buy_water(emulator, amount):
    open_hub_option(emulator, "MARKET")
    press(emulator, "a")
    assert screen_lines(emulator)[3] == "Buy: Water", screen_lines(emulator)
    for _ in range(amount - 1):
        press(emulator, "up", settle=70)
    assert screen_lines(emulator)[10].startswith(f"Quantity: {amount} /"), screen_lines(emulator)
    press(emulator, "a", settle=520)
    press(emulator, "b")


def held_units(emulator):
    rows = screen_lines(emulator)
    match = re.search(r" (\d+)/\d+ bays$", rows[5])
    assert match is not None, rows
    return int(match[1])


def credits(emulator):
    return int(screen_lines(emulator)[3].removeprefix("Credits: "))


def accept(emulator, contract, home):
    rows = select_contract(emulator, contract)
    assert rows[9] == "Status: OFFER" and rows[12] == home, rows
    press(emulator, "a", settle=520)
    active = screen_lines(emulator)
    assert active[9] == "Status: ACTIVE" and active[12] != home, active
    back_to_port(emulator)
    return active


def return_home(emulator, locations):
    # Returning by the same stops works even when the final stop is beyond
    # the starting ship's tank range from the contract office.
    for previous in reversed(locations[:-1]):
        fuel_up(emulator)
        warp_to(emulator, previous)


def claim_reward(emulator, contract, home, amount):
    before = credits(emulator)
    rows = select_contract(emulator, contract)
    assert rows[9] == "Status: REPORT" and rows[12] == home, rows
    press(emulator, "a", settle=520)
    assert screen_lines(emulator)[9] == "Status: DONE", screen_lines(emulator)
    press(emulator, "a")
    back_to_port(emulator)
    assert credits(emulator) == before + amount, screen_lines(emulator)


def check_convoy(rom):
    emulator = boot(rom)
    try:
        start_career(emulator)
        home = screen_lines(emulator)[1]
        buy_water(emulator, 4)
        assert held_units(emulator) == 4
        accept(emulator, CONVOY, home)
        first = depart_on_contract(emulator, CONVOY)
        rows = select_contract(emulator, CONVOY)
        assert rows[14:16] == ["Stops:0/2 Water:4", "A: UNLOAD 4 WATER"], rows
        press(emulator, "a", settle=520)
        checkpoint = screen_lines(emulator)
        assert checkpoint[14] == "Stops:1/2 Water:0" and checkpoint[12] != first, checkpoint
    finally:
        emulator.stop()

    emulator = boot(rom)
    try:
        press(emulator, "a", settle=900)
        assert screen_lines(emulator)[1] == first and held_units(emulator) == 0, screen_lines(emulator)
        assert select_contract(emulator, CONVOY) == checkpoint, "Convoy checkpoint was lost on restart"
        back_to_port(emulator)
        buy_water(emulator, 4)
        second = depart_on_contract(emulator, CONVOY)
        select_contract(emulator, CONVOY)
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert rows[9] == "Status: REPORT" and rows[14] == "Stops: 2/2", rows
        back_to_port(emulator)
        assert held_units(emulator) == 0
        return_home(emulator, [home, first, second])
        claim_reward(emulator, CONVOY, home, 550)
    finally:
        emulator.stop(save=False)


def check_relays(rom):
    emulator = boot(rom)
    try:
        start_career(emulator)
        home = screen_lines(emulator)[1]
        locations = [home]
        accept(emulator, RELAYS, home)
        for step in range(3):
            locations.append(depart_on_contract(emulator, RELAYS))
            rows = select_contract(emulator, RELAYS)
            assert rows[14:16] == [f"Relays: {step}/3", "A: CALIBRATE RELAY"], rows
            press(emulator, "a", settle=520)
            rows = screen_lines(emulator)
            assert rows[14] == f"Relays: {step + 1}/3", rows
            back_to_port(emulator)
        return_home(emulator, locations)
        claim_reward(emulator, RELAYS, home, 400)
    finally:
        emulator.stop(save=False)


def check_dispatch(rom):
    emulator = boot(rom)
    try:
        start_career(emulator)
        home = screen_lines(emulator)[1]
        active = accept(emulator, DISPATCH, home)
        assert active[10] == "Pickup: 5 days left", active
        pickup = active[12]
        # Six committed voyages without launching expire the offer at home.
        for day in range(6):
            fuel_up(emulator)
            warp_to(emulator, home if day % 2 else pickup)
        rows = select_contract(emulator, DISPATCH)
        assert rows[9] == "Status: EXPIRED" and rows[15] == "A: RESET DISPATCH", rows
        press(emulator, "a", settle=520)
        assert screen_lines(emulator)[9] == "Status: OFFER", screen_lines(emulator)
        back_to_port(emulator)
        accept(emulator, DISPATCH, home)
        assert depart_on_contract(emulator, DISPATCH) == pickup
        rows = select_contract(emulator, DISPATCH)
        assert rows[15] == "A: LAUNCH SHUTTLE", rows
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert rows[10] == "Escort to safe port" and rows[14] == "Stops: 1/2", rows
        back_to_port(emulator)
        safe_port = depart_on_contract(emulator, DISPATCH)
        rows = select_contract(emulator, DISPATCH)
        assert rows[15] == "A: CONFIRM ARRIVAL", rows
        press(emulator, "a", settle=520)
        assert screen_lines(emulator)[9] == "Status: REPORT", screen_lines(emulator)
        back_to_port(emulator)
        return_home(emulator, [home, pickup, safe_port])
        claim_reward(emulator, DISPATCH, home, 650)
    finally:
        emulator.stop(save=False)


def main(build_rom):
    with TemporaryDirectory(prefix="starport-frontier-") as temp:
        for name, check in (("convoy", check_convoy), ("relays", check_relays), ("dispatch", check_dispatch)):
            rom = Path(temp) / f"{name}.gbc"
            shutil.copyfile(build_rom, rom)
            check(rom)
    print("PASS: convoy deliveries and save, relay chain, dispatch expiry and rescue, one-time rewards")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
