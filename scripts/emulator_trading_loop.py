"""Real button paths for the integrated market, destination, and Quick Play.
Only read .noi addresses for cursor state and timing. Check committed cargo,
credits, settings and quest state with the production host save decoder.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from collections import namedtuple
from pathlib import Path
import subprocess
import sys

from emulator_defeat_test import open_hub_option, press, screen_lines
from emulator_interrupted_save import BANK, cartridge
from emulator_quest_offers_review import configure
from emulator_title_slots import loaded
from profile_startup import symbols

Career = namedtuple("Career", "world credits water food prefs combat flags pin medicine laser fuel days")


def buttons(p, keys):
    for key in keys.split():
        press(p, key, 90 if key != "a" else 230)
    return screen_lines(p)


def run(rom, planner):
    configure(10, True)
    names = symbols(rom.with_suffix(".noi"))

    def value(p, field):
        address = names["st_main_" + field][1]
        return p.memory[1, address] if address >= 0xd000 else p.memory[address]

    def fixture(kind):
        raw = subprocess.check_output([planner, "--campaign-available-loop-" + kind])
        assert len(raw) == 4 * BANK
        return raw

    def career(p, raw):
        save = cartridge(p)
        assert save[BANK:] == raw[BANK:], "Changed a neighboring career"
        result = subprocess.check_output([planner, "--campaign-available-loop-info"], input=save[:BANK])
        return Career(*map(int, result.split()))

    def launch(p):
        p.button_press("a")
        p.tick(2)
        p.button_release("a")
        for _ in range(300):
            p.tick(1)
            remaining = value(p, "arrival_frames")
            if remaining:
                break
        assert remaining
        p.tick(400)
        return remaining

    raw = fixture("trade")
    for preset in (False, True):
        with loaded(rom, raw) as p:
            press(p, "a", 1000)
            home = career(p, raw)
            if preset:
                assert buttons(p, "select up")[1] == "START: Quick Play"
                assert buttons(p, "start")[0] == "QUICK PLAY"
                buttons(p, "b")
                assert career(p, raw) == home
                buttons(p, "start down down a")
                assert career(p, raw).flags == 2  # Sell one
                buttons(p, "down a b b")
                quick = career(p, raw)
                assert quick.flags == 1 and quick.prefs == (home.prefs | 0x41f) and not quick.combat
            rows = buttons(p, "left select")
            assert rows[2] == "AVG: Pollux" and rows[17] == "A: Route B: Back", rows
            rows = buttons(p, "select a right a down down a select a")
            assert rows[17] == "A: Sell B: Back", rows
            p.tick(450)  # Allow the normal idle market autosave.
            order = career(p, raw)
            assert (order.water, order.food, order.credits) == (6, 9, 1962), (order, rows)
            if not preset:
                assert buttons(p, "a")[2].startswith("SELL")
                buttons(p, "left")
            rows = buttons(p, "select a")
            assert rows[3] == "Target: Pollux" and rows[17] == "A: Warp B: Back", rows
            assert career(p, raw) == order
            assert launch(p) > 12, "First visit was shortened"
            landed = career(p, raw)
            assert landed.days == 1 and landed.credits == 1936
            rows = buttons(p, "left")
            assert rows[2].startswith("SELL") and rows[14] == "Water", rows
            assert buttons(p, "a")[17] == "A: Sell B: Cancel" and value(p, "quantity") == 6
            buttons(p, "select")
            assert value(p, "quantity") == 1
            rows = buttons(p, "b start")
            assert rows[0] == "SELL ALL / REVIEW" and rows[1].split() == ["Proceeds", "1218"], rows
            assert rows[2].split() == ["Net", "profit", "180"] and rows[3].endswith("3154"), rows
            buttons(p, "b")
            assert career(p, raw) == landed
            if preset:
                buttons(p, "start a")
            else:
                assert buttons(p, "a a")[14] == "Food"
                buttons(p, "a")
                assert value(p, "quantity") == 9
                buttons(p, "a")
            p.tick(450)
            sold = career(p, raw)
            assert sold == landed._replace(water=0, food=0, credits=3154), (sold,landed)
            rows = screen_lines(p)
            assert rows[2].startswith("BUY") and rows[14] == "Food", rows
            assert buttons(p, "select")[2] == "AVG: Orias"
            assert buttons(p, "a")[3] == "Target: Orias"
            duration = launch(p)
            assert (duration <= 12) == preset, duration
            returned = career(p, raw)
            assert (returned.world, returned.credits, returned.days, returned.fuel) == (home.world, 3128, 2, 14)
            saved = cartridge(p)
        with loaded(rom, saved) as p:
            press(p, "a", 1000)
            assert career(p, raw) == returned
            assert "Credits: 3128" in screen_lines(p)
        print("PASS Orias round trip, 128 credits after refuels, return frames", duration, flush=True)

    raw = fixture("loss")
    with loaded(rom, raw) as p:
        press(p, "a", 1000)
        before = career(p, raw)
        rows = buttons(p, "left right start")
        assert rows[2].startswith("Net loss") and rows[16].split() == ["Losing", "stacks", "1"], rows
        assert rows[6].endswith("KEEP") and career(p, raw) == before
        rows = buttons(p, "a")
        assert rows[2].startswith("SELL") and rows[14] == "Robots" and rows[16] == "No local quote", rows
        assert career(p, raw).water == 0 and career(p, raw).credits == int(screen_lines(p)[2].split(":")[1])
    raw = fixture("debt")
    with loaded(rom, raw) as p:
        press(p, "a", 1000)
        before = career(p, raw)
        rows = buttons(p, "left")
        assert rows[17] == "A: Bank B: Back", rows
        assert buttons(p, "a")[0].endswith(" Bank")
        assert buttons(p, "b") == rows and career(p, raw) == before

    raw = fixture("gear")
    with loaded(rom, raw) as p:
        press(p, "a", 1000)
        home = career(p, raw)
        open_hub_option(p, "SHIPYARD")
        assert buttons(p, "down down down a down")[16] == "START: Trade in"
        rows = buttons(p, "start")
        assert rows[0] == "EQUIPMENT TRADE-IN" and rows[8].endswith("7750"), rows
        buttons(p, "b")
        assert career(p, raw) == home
        buttons(p, "start a")
        assert career(p, raw) == home._replace(credits=7750, laser=1)

    raw = fixture("delivery")
    for action in ("b", "a"):
        with loaded(rom, raw) as p:
            press(p, "a", 1000)
            assert buttons(p, "right a")[3] == "Target: Japori"
            p.button_press("a")
            p.tick(400)
            p.button_release("a")
            p.tick(10)
            assert screen_lines(p)[17] == "A: Accept B: Back"
            arrived = career(p, raw)
            assert arrived.pin == 2 and arrived.medicine == 1
            buttons(p, action)
            if action == "b":
                assert career(p, raw) == arrived
            else:
                done = career(p, raw)
                assert not done.pin and done.medicine == 2
                buttons(p, "a b")
                assert career(p, raw) == done
    print("PASS losses, retained cargo, Bank, trade-in, quest priority, held input and one-time delivery")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
