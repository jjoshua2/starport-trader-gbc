#!/usr/bin/env python3
"""Fly real routes, commit reminder choices and watch a combat rescue.
SPDX-License-Identifier: GPL-2.0-or-later
"""
from pathlib import Path
import subprocess
import sys

from emulator_defeat_test import press, screen_lines, open_hub_option, open_title_menu
from emulator_interrupted_save import BANK, cartridge
from emulator_title_slots import loaded
from emulator_quest_offers_review import configure


def run(rom, planner):
    configure(10, True)
    def fixture(key):
        return subprocess.check_output([planner, "--campaign-available-pod-" + key])

    def state(save):
        return tuple(map(int, subprocess.check_output(
            [planner, "--voyage-risk-reminder"], input=save[:BANK]).split()))

    def has(p, text):
        rows = screen_lines(p)
        assert text in rows, (text, rows)

    def fly(p):
        press(p, "a", 800)
        press(p, "right", 90)
        press(p, "a", 60)
        p.button_press("a")
        p.tick(240, False)
        p.button_release("a")
        p.tick(10, True)

    for case, wait in (("below", 0), ("low", 0), ("ready", 0),
                       ("wait", 1), ("muted", 255), ("last", 0)):
        raw = fixture(case)
        with loaded(rom, raw) as p:
            fly(p)
            has(p, "Survive one wreck." if case == "last" else "SELECT: PORT INFO")
            assert state(cartridge(p))[0] == wait
            assert cartridge(p)[BANK:] == raw[BANK:]
    for choice, target in (("b", (10, 20000, 0)), ("select", (255, 20000, 0)),
                           ("a", (0, 18000, 1))):
        raw = fixture("first")
        with loaded(rom, raw) as p:
            fly(p)
            has(p, "Survive one wreck.")
            arrived = cartridge(p)
            assert state(arrived) == (0, 20000, 0)
            for key in ("select", "a"):
                p.button_press(key)
                p.tick(75, True)
                has(p, "Mute pod reminders" if key == "select" else "Install for 2000?")
                p.button_release(key)
                p.tick(5)
                press(p, "b", 30)
                has(p, "Survive one wreck.")
                assert cartridge(p) == arrived
            press(p, choice, 35)
            if choice != "b":
                press(p, "a", 45)
            has(p, {"b": "REMINDER PAUSED", "select": "REMINDERS OFF",
                    "a": "POD INSTALLED"}[choice])
            save = cartridge(p)
            assert state(save) == target, state(save)
            assert save[BANK:] == raw[BANK:]
            press(p, "a", 55)
            has(p, "SELECT: PORT INFO")
        with loaded(rom, save) as p:
            press(p, "a", 800)
            has(p, "SELECT: PORT INFO")
            assert state(cartridge(p)) == target
            open_hub_option(p, "BANK")
            press(p, "right", 80)
            has(p, "Escape pod: READY" if target[2] else "Escape pod: NONE")
            if not target[2]:
                press(p, "a", 80)
                has(p, "Escape pod: READY")
                assert state(cartridge(p))[1:] == (18000, 1)
    print("PASS landing eligibility, snooze boundary, held input, cancel, mute, install, reboot, Bank and sibling saves")

    raw = subprocess.check_output([planner, "--terminal-rescue"])
    for skip in (False, True):
        with loaded(rom, raw) as p:
            press(p, "a", 900)
            has(p, "Battle round: 0")
            press(p, "a", 50)
            has(p, "POD EJECTED")
            saved = cartridge(p)
            assert state(saved)[2] == 0 and saved[BANK:] == raw[BANK:]
            if skip:
                press(p, "b", 70)
            else:
                p.tick(60, True)
                has(p, "POD EJECTED")
                p.tick(130, True)
            has(p, "Escape pod recovered")
            assert cartridge(p) == saved
        with loaded(rom, saved) as p:
            press(p, "a", 800)
            has(p, "SELECT: PORT INFO")
            assert state(cartridge(p))[2] == 0
    print("PASS rescue saved before ejection, timed and skipped return, consumed pod on reboot")
    with loaded(rom, raw) as p:
        open_title_menu(p)
        press(p, "right")
        has(p, "Reduced motion: OFF")
        press(p, "a")
        has(p, "Reduced motion: ON")
        press(p, "b")
        press(p, "a", 900)
        has(p, "Battle round: 0")
        press(p, "a", 65)
        has(p, "Escape pod recovered")
        assert state(cartridge(p))[2] == 0
    print("PASS reduced motion returns directly to port")


if __name__ == "__main__":
    run(*map(Path, sys.argv[1:]))
