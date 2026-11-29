#!/usr/bin/env python3
"""Use the return beacon and purchase a habitat through the GBC interface."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_career_replay import Playthrough


def choose_service(replay, label):
    rows = replay.wait_until(lambda rows: "DOCK SERVICES" in rows)
    menu = [row for row in rows[6:17:2] if row]
    choices = [row.removeprefix("> ") for row in menu]
    current = next(i for i, row in enumerate(menu) if row.startswith("> "))
    replay.choose(len(choices), current, choices.index(label))
    assert f"> {label}" in replay.rows(), replay.rows()
    replay.press("a")


def open_service(replay, label):
    replay.wait_until(replay.is_hub)
    replay.press("select")
    replay.wait_until(lambda rows: "PORT REPORT" in rows)
    replay.press("a")
    choose_service(replay, label)


def check_beacon(replay):
    replay.start_career()
    origin = replay.rows()[1]
    open_service(replay, "NAV BEACON")
    assert "No port registered" in replay.rows(), replay.rows()
    replay.press("a", settle=120)
    assert "Beacon is here" in replay.rows() and replay.rows()[8] == origin, replay.rows()
    for _ in range(3):
        replay.press("b")

    _, _, _, route = replay.plan()
    _, index, count, _ = map(int, route[0].split())
    replay.warp(route[1], index, count)
    replay.emulator.stop()
    replay.boot()
    replay.press("a", settle=900)
    rows = replay.wait_until(replay.is_hub)
    credits = int(rows[3].removeprefix("Credits: "))
    day, before_fuel = rows[4].removeprefix("Day ").split(" Fuel ")

    open_service(replay, "NAV BEACON")
    assert replay.rows()[8] == origin and "A: JUMP TO BEACON" in replay.rows(), replay.rows()
    replay.press("a", settle=200)
    for _ in range(120):
        rows = replay.wait_until(
            lambda screen: replay.is_hub(screen) or "SPACE ENCOUNTER" in screen
        )
        assert rows[1] == origin, rows
        if replay.is_hub(rows):
            break
        replay.press("b" if rows[4] == "PIRATE SHIP" else "a", settle=100)
    else:
        raise AssertionError(f"Beacon arrival encounter did not resolve: {replay.rows()}")

    assert replay.rows()[3] == f"Credits: {credits - 750}", replay.rows()
    assert replay.rows()[4] == f"Day {int(day) + 1} Fuel {before_fuel}", replay.rows()
    open_service(replay, "NAV BEACON")
    assert "No port registered" in replay.rows(), replay.rows()
    replay.press("b")
    choose_service(replay, "NEWS")
    assert "Beacon jump logged" in replay.rows(), replay.rows()


def check_habitat(replay):
    replay.start_career()
    replay.hub_option("CAREER")
    replay.press("right")
    assert "HABITAT REGISTRY" in replay.rows() and "NOT ENOUGH CREDITS" in replay.rows(), replay.rows()
    replay.press("a")
    assert "HABITAT REGISTRY" in replay.rows(), replay.rows()
    replay.press("b")
    replay.press("b")

    voyage, credits = replay.earn_retirement()
    replay.hub_option("CAREER")
    replay.press("right")
    assert "A: SIGN THE DEED" in replay.rows(), replay.rows()
    replay.press("a", settle=450)
    ending = replay.rows()
    assert "SETTLEMENT FOUNDED" in ending and f"Credits: {credits - 500_000}" in ending, ending
    replay.press("a")
    ranking = replay.rows()
    assert "1. CHARTERED" in ranking and "2. EMPTY" in ranking, ranking
    replay.emulator.stop()
    replay.boot()
    replay.press("a", settle=900)
    assert replay.rows() == ending, replay.rows()
    replay.press("a")
    assert replay.rows() == ranking, replay.rows()
    print(f"PASS: funded a habitat with {credits:,} credits over {voyage} voyages and restored its rank")


def main(build_rom, planner):
    with TemporaryDirectory(prefix="starport-beacon-habitat-") as temp:
        for name, check in (("beacon", check_beacon), ("habitat", check_habitat)):
            rom = Path(temp) / f"{name}.gbc"
            shutil.copyfile(build_rom, rom)
            replay = Playthrough(rom, Path(planner).resolve())
            try:
                check(replay)
            finally:
                replay.emulator.stop(save=False)
    print("PASS: return beacon survived restart, charged once, preserved fuel and logged arrival")


if __name__ == "__main__":
    main(*sys.argv[1:])
