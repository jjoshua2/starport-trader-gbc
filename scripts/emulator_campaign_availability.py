#!/usr/bin/env python3
"""Check disclosed campaign pickup prerequisites using real ROM controls.

The existing four offer recipes are encoded by each production save codec.
The host transaction is the expected state; no live memory writes or injected
failures are used. A blocked offer remains inspectable and refuses without
spending, consuming a reward, changing RNG, or saving any family career.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_crew_test import select_shipyard
from emulator_defeat_test import (boot, press, screen_lines, open_hub_option,
    check_quest_offer, glyph_address, trade_panel_data, QUEST_SCENES)
from emulator_interrupted_save import BANK, cartridge
from emulator_menu_clear_latency import planes, pixels
from emulator_quest_offers_review import configure, REVIEWS
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
HUB, SHIP, SELL, SELL_CONFIRM, REPORT, SPECIAL = 1, 6, 11, 12, 30, 33
CASES = (
    ("jarek", "AMBASSADOR JAREK", None),
    ("jarek-no-berth", "AMBASSADOR JAREK", "No free berth"),
    ("jarek-passenger", "AMBASSADOR JAREK", "No free berth"),
    ("wild", "JONATHAN WILD", None),
    ("wild-unarmed", "JONATHAN WILD", "Needs beam laser"),
    ("wild-reactor", "JONATHAN WILD", "Reactor aboard"),
    ("wild-no-berth", "JONATHAN WILD", "No free berth"),
    ("medicine-offer", "JAPORI DISEASE", None),
    ("medicine-no-space", "JAPORI DISEASE", "Not enough free bays"),
    ("morgan-laser", "MORGAN'S LASER", None),
    ("morgan-laser-no-slot", "MORGAN'S LASER", "No free weapon slot"),
)


def digest(data):
    return hashlib.sha256(data).hexdigest()


class Offer:
    def __init__(self, args, local, raw, out):
        self.args, self.local, self.out = args, local, out
        self.names = symbols(args.rom.with_suffix(".noi"))
        self.p = boot(local)
        self.original = self.saved = raw
        self.game = self.api("game", raw[:BANK])
        self.record = {"fixture_sha256": digest(raw), "initial": self.state(),
                       "captures": [], "checkpoints": [], "metrics": {}}

    def api(self, command, data):
        return subprocess.check_output([str(self.args.planner), "--campaign-available-" + command], input=data)

    def state(self):
        return json.loads(self.api("state", self.game))

    def value(self, name):
        address = self.names["st_main_" + name][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def live(self):
        address = self.names["st_main_game"][1]
        assert 0xc000 <= address < address + len(self.game) <= 0xd000
        return bytes(self.p.memory[address:address + len(self.game)])

    def unchanged(self):
        assert self.live() == self.game, "Offer controls changed game, cargo, equipment or RNG"
        assert cartridge(self.p) == self.saved, "Passive offer controls wrote SRAM"
        assert_speed(self.p)

    def tap(self, key, settle=40):
        press(self.p, key, settle=settle)
        assert_speed(self.p)

    def chord(self, *keys):
        for key in keys: self.p.button_press(key)
        self.p.tick(2)
        for key in keys: self.p.button_release(key)
        self.p.tick(40)

    def display(self):
        return planes(self.p), pixels(self.p)

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.out / (label + ".png")
        self.p.screen.image.save(path)
        self.record["captures"].append({"file": path.name, "sha256": digest(path.read_bytes()),
                                        "screen": screen_lines(self.p)})

    def measure_entry(self):
        snapshots = [self.display()]
        self.p.button_press("a")
        try:
            for frame in range(1, 81):
                self.p.tick(1, render=True)
                if frame == 2: self.p.button_release("a")
                snapshots.append(self.display())
        finally:
            self.p.button_release("a")
        final = snapshots[-1]
        elapsed = max(i + 1 for i, snapshot in enumerate(snapshots) if snapshot != final)
        assert elapsed < 80
        if EXPECT_FAST: assert elapsed <= 12, ("campaign entry exceeded 12 frames", elapsed)
        self.record["metrics"]["entry_frames"] = elapsed

    def footer(self, available):
        expected = bytearray(20)
        if available:
            expected[0] = 95
            expected[2:8] = bytes(ord(c) - 32 for c in "Accept")
        expected[14] = 96
        expected[16:20] = bytes(ord(c) - 32 for c in "Back")
        assert bytes(self.p.memory[0, 0x9a20:0x9a34]) == expected
        assert bytes(self.p.memory[1, 0x9a20:0x9a34]) == bytes(20)
        _, caps = trade_panel_data()
        for tile in (95, 96):
            address = glyph_address(self.p, tile)
            assert bytes(self.p.memory[0, address:address+16]) == caps[(tile-95)*16:(tile-94)*16]

    def offer(self, title, warning, attempted=False):
        assert self.value("page") == SPECIAL
        shown = warning if warning and (attempted or not self.args.expect_baseline) else None
        available = not warning or self.args.expect_baseline
        rows = screen_lines(self.p)
        assert title in rows, rows
        assert rows[17] == ("A: Accept B: Back" if available else "B: Back"), rows
        self.footer(available)
        warning_row = 13 if self.args.fallback else 16
        assert rows[warning_row] == (shown or ""), rows
        if shown:
            off = 0x9800 + warning_row * 32
            assert bytes(self.p.memory[1, off:off+20]) == bytes([5]) * 20
        if not self.args.fallback:
            assert rows[0] == self.state()["world"]
            check_quest_offer(self.p, title, warning=shown, accept=available)
        else:
            for row in QUEST_SCENES[title]["rows"]:
                assert rows[row[0]] == row[1], rows

    def accept(self):
        expected = self.api("accept", self.game)
        self.p.button_press("a")
        self.p.tick(100)
        self.p.button_release("a")
        self.p.tick(1200)
        assert self.live() == expected, "Acceptance differs from the existing transaction"
        self.game = expected
        self.saved = cartridge(self.p)
        assert self.saved != self.original
        assert self.saved[BANK:] == self.original[BANK:], "Acceptance changed another family career"
        assert self.api("game", self.saved[:BANK]) == self.game
        assert "Event completed" in screen_lines(self.p)
        assert screen_lines(self.p)[17] == "B: Back"
        self.capture("completed")
        self.tap("a"); self.unchanged()  # One reward even after another A.
        self.record["checkpoints"].append({"state": self.state(), "game_sha256": digest(self.game),
            "cartridge_sha256": digest(self.saved), "other_banks_sha256": digest(self.saved[BANK:])})
        self.p.stop(save=False)
        self.local.with_suffix(".gbc.ram").write_bytes(self.saved)
        self.p = boot(self.local)
        self.tap("a", settle=1200)
        assert self.value("page") == HUB
        self.unchanged()
        self.capture("cold-resume")

    def free_morgan_slot(self):
        # Return to port, deliberately sell the fitted Pulse laser, then
        # revisit the very same reward. No fixture patch changes eligibility.
        self.tap("b"); assert self.value("page") == REPORT
        self.tap("b"); assert self.value("page") == HUB
        open_hub_option(self.p, "SHIPYARD")
        select_shipyard(self.p, "SELL EQUIPMENT")
        assert self.value("page") == SELL
        self.tap("a"); assert self.value("page") == SELL_CONFIRM
        expected = self.api("sell-laser", self.game)
        self.tap("a", settle=1200)
        assert self.live() == expected
        self.game = expected; self.saved = cartridge(self.p)
        assert self.saved[BANK:] == self.original[BANK:]
        self.tap("b"); assert self.value("page") == SHIP
        self.tap("b"); assert self.value("page") == HUB
        self.tap("select"); self.tap("a")
        self.offer("MORGAN'S LASER", None)
        self.unchanged(); self.capture("eligible-after-sale")
        self.accept()


def run_case(args, kind, title, warning):
    out = args.output / kind
    out.mkdir(parents=True, exist_ok=True)
    raw = subprocess.check_output([str(args.planner), "--campaign-available-" + kind])
    assert len(raw) == 4*BANK and all(any(raw[b*BANK:(b+1)*BANK]) for b in range(4))
    with TemporaryDirectory(prefix="starport-campaign-available-") as temporary:
        local = Path(temporary) / "campaign.gbc"
        shutil.copyfile(args.rom, local); local.with_suffix(".gbc.ram").write_bytes(raw)
        test = Offer(args, local, raw, out)
        try:
            test.tap("a", settle=1200)
            assert test.value("page") == HUB
            test.unchanged()
            test.tap("select"); assert test.value("page") == REPORT
            test.measure_entry(); test.offer(title, warning); test.unchanged(); test.capture("entry")
            original_display = test.display()
            test.chord("a", "b"); assert test.value("page") == REPORT
            test.unchanged()
            test.tap("a"); test.offer(title, warning); test.unchanged()
            if warning:
                test.tap("a"); test.offer(title, warning, attempted=True); test.unchanged()
                if not args.expect_baseline: assert test.display() == original_display
                test.capture("refused")
                test.p.button_press("a"); test.p.tick(100)
                test.p.button_release("a"); test.p.tick(40)
                test.offer(title, warning, attempted=True); test.unchanged()
                test.tap("b"); test.tap("a")
                test.offer(title, warning); test.unchanged()
                test.p.tick(360); test.unchanged()
                if kind == "morgan-laser-no-slot": test.free_morgan_slot()
            else:
                test.accept()
            test.record["result"] = "pass"
            (out / "failure.png").unlink(missing_ok=True)
            return test.record
        except BaseException:
            test.p.screen.image.save(out / "failure.png")
            raise
        finally:
            test.p.stop(save=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path); parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/campaign-availability"))
    parser.add_argument("--fallback", action="store_true")
    parser.add_argument("--expect-baseline", action="store_true")
    args = parser.parse_args()
    args.rom = args.rom.resolve(); args.planner = args.planner.resolve()
    if args.fallback:
        for key in (*REVIEWS.values(), "STORY_WIDE_REVIEW", "STORY_JAREK_REVIEW", "STORY_EXPERIMENT_REVIEW", "STORY_FONT_REVIEW"):
            os.environ[key] = "0"
    else: configure(10, True)
    files = ("src/campaign.c", "src/campaign.h", "src/cargo_quests.c", "src/cargo_quests.h",
             "src/campaign_ui.c", "src/main.c", "src/ui_controls.c", "src/ui_controls.h",
             "scripts/emulator_campaign_availability.py", "scripts/emulator_defeat_test.py",
             "tests/campaign_availability_fixture.h")
    summary = {"rom_sha256": digest(args.rom.read_bytes()),
        "symbols_sha256": digest(args.rom.with_suffix(".noi").read_bytes()),
        "planner_sha256": digest(args.planner.read_bytes()),
        "source_sha256": {f: digest((ROOT/f).read_bytes()) for f in files},
        "clock": "double" if EXPECT_FAST else "loading-only", "fallback": args.fallback,
        "baseline": args.expect_baseline, "cases": {}}
    for kind, title, warning in CASES:
        summary["cases"][kind] = run_case(args, kind, title, warning)
        print("PASS campaign availability:", kind, flush=True)
    summary["result"] = "pass"
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PASS: campaign blockers, exact native controls/art, passive family saves, actual rewards and cold resume", flush=True)


if __name__ == "__main__":
    main()
