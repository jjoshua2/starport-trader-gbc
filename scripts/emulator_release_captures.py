#!/usr/bin/env python3
"""Supplement the regression atlas with real-ROM decision and editor screens."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import open_title_menu
from emulator_defeat_test import boot, open_hub_option, press, screen_lines
from emulator_interrupted_save import cartridge

OUT = Path("build/smoke")


def capture(p, filename, *labels):
    rows = screen_lines(p)
    assert all(label in rows for label in labels), (filename, rows)
    p.tick(1, render=True)
    assert p.screen.image.size == (160, 144)
    p.screen.image.save(OUT / filename)


def editors(rom):
    p = boot(rom)
    try:
        initial = cartridge(p)
        if open_title_menu(p):
            capture(p, "release-career-menu.png", "CAREER MENU", "START: NEW GAME")
        press(p, "right")
        press(p, "start")
        capture(p, "release-credits.png", "CREDITS & LICENSE", "Pieter Spronck",
                "GPL-2.0-or-later", "Left: Back", "B: Back")
        press(p, "b")
        press(p, "b")
        press(p, "select")
        press(p, "select")
        capture(p, "release-captain-picker.png", "CHOOSE CAPTAIN",
                "FIRST     SURNAME", "Select: Custom")
        press(p, "select")
        capture(p, "release-custom-name.png", "COMMANDER NAME", "U/D: Change letter",
                "A: Accept B: Cancel")
        press(p, "down")
        press(p, "b")
        press(p, "b")
        assert cartridge(p) == initial, "Read-only help or canceled name editor wrote SRAM"
    finally:
        p.stop(save=False)


def fixture(rom, planner, directory, name):
    local = directory / (name + ".gbc")
    shutil.copyfile(rom, local)
    data = subprocess.check_output([str(planner.resolve()), "--" + name])
    assert len(data) == 32768
    local.with_suffix(".gbc.ram").write_bytes(data)
    return local


def service_and_bank(rom):
    p = boot(rom)
    try:
        press(p, "a", settle=1200)
        initial = cartridge(p)
        open_hub_option(p, "SERVICE SHIP")
        capture(p, "release-manual-service.png", "SERVICE SHIP", "Fuel +5: 10 cr",
                "Hull +15: 15 cr", "Total: 25 cr", "A: Confirm B: Back")
        press(p, "b")
        open_hub_option(p, "BANK")
        press(p, "up")
        capture(p, "release-bank-borrow.png", "BORROW CREDITS", "Amount: 500",
                "Step: 100", "A: Confirm B: Cancel")
        press(p, "b")
        assert cartridge(p) == initial, "Canceled quotes or editor wrote SRAM"
        press(p, "a")
        assert screen_lines(p)[9]==f"Debt:{500:>13}"
        press(p, "down")
        capture(p, "release-bank-repay.png", "REPAY DEBT", "Amount: 500",
                "A: Confirm B: Cancel")
        press(p, "b")
    finally:
        p.stop(save=False)


def tracking(rom):
    p = boot(rom)
    try:
        press(p, "a", settle=1200)
        initial = cartridge(p)
        for button in ("select", "right", "select"):
            press(p, button)
        capture(p, "release-tracking.png", "TRACK DESTINATION", "KNOWN OBJECTIVES",
                "> Utopia", "Japori", "Daled")
        scene = p.screen.image.crop((0, 80, 160, 120)).tobytes()
        for button in ("down", "down"):
            press(p, button)
        assert "> Daled" in screen_lines(p)
        assert p.screen.image.crop((0, 80, 160, 120)).tobytes() == scene
        for button in ("b", "b", "b"):
            press(p, button)
        assert cartridge(p) == initial
    finally:
        p.stop(save=False)


def blocked_market(rom):
    p = boot(rom)
    try:
        press(p, "a", settle=1200)
        before = cartridge(p)
        open_hub_option(p, "MARKET")
        for i, (suffix, message) in enumerate((
            ("reserved", "Cargo bays reserved"),
            ("stock", "Out of stock"),
            ("unquoted", "No local quote"),
        )):
            if i:
                press(p, "down")
            capture(p, "release-market-" + suffix + ".png", message)
            press(p, "a")
            assert screen_lines(p)[16] == message
        press(p, "right")
        press(p, "up")
        capture(p, "release-market-empty.png", "None aboard")
        assert cartridge(p) == before, "Blocked transactions wrote SRAM"
    finally:
        p.stop(save=False)


def main(rom, planner):
    OUT.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-release-captures-") as tmp:
        root = Path(tmp)
        local = root / "editors.gbc"
        shutil.copyfile(rom, local)
        editors(local)
        service_and_bank(fixture(rom, planner, root, "quick-service"))
        tracking(fixture(rom, planner, root, "quest-navigator"))
        blocked_market(fixture(rom, planner, root, "market-restrictions"))
    print("PASS: supplemental native captures; ordinary editor and decision controls")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
