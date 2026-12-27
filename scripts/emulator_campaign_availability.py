#!/usr/bin/env python3
"""Check disclosed campaign offer prerequisites using real ROM controls.

The existing twelve offer recipes are encoded by each production save codec.
The host transaction is the expected state; no live memory writes or injected
failures are used. A blocked offer remains inspectable and refuses without
spending, consuming a reward, changing RNG, or saving any family career.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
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
from emulator_interrupted_save import BANK, cartridge, newest, stride
from emulator_menu_clear_latency import planes, pixels
from emulator_quest_offers_review import configure, REVIEWS
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
HUB, MARKET, TRADE, SHIP, SELL, SELL_CONFIRM, REPORT, SPECIAL = 1, 2, 3, 6, 11, 12, 30, 33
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
    ("moon", "MOON FOR SALE", None),
    ("moon-poor", "MOON FOR SALE", "Not enough credits"),
    ("moon-reserved", "MOON FOR SALE", "Not enough credits"),
    ("skill-offer", "SKILL INCREASE", None),
    ("skill-poor", "SKILL INCREASE", "Not enough credits"),
    ("record-offer", "ERASE RECORD", None),
    ("record-poor", "ERASE RECORD", "Not enough credits"),
    ("sealed-cargo", "SEALED CARGO", None),
    ("sealed-cargo-poor", "SEALED CARGO", "Not enough credits"),
    ("tribbles", "MERCHANT PRINCE", None),
    ("tribbles-poor", "MERCHANT PRINCE", "Not enough credits"),
    ("reactor", "MORGAN'S REACTOR", None),
    ("reactor-no-space", "MORGAN'S REACTOR", "Not enough free bays"),
    ("compactor", "FUEL COMPACTOR", None),
    ("compactor-no-slot", "FUEL COMPACTOR", "No free gadget slot"),
    ("lightning-shield", "LIGHTNING SHIELD", None),
    ("lightning-shield-no-slot", "LIGHTNING SHIELD", "No free shield slot"),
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
        return game_bytes(self.p, address, len(self.game))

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
            dynamic={"wild_leaves": ""} if title=="MORGAN'S REACTOR" else None
            check_quest_offer(self.p, title, warning=shown, accept=available, dynamic=dynamic)
        else:
            for row in QUEST_SCENES[title]["rows"]:
                assert rows[row[0]] == row[1], rows

    def accept(self, from_landing=False):
        expected = self.api("accept", self.game)
        before = self.saved
        self.p.button_press("a")
        self.p.tick(100)
        self.p.button_release("a")
        self.p.tick(1200)
        assert self.live() == expected, "Acceptance differs from the existing transaction"
        self.game = expected
        self.saved = cartridge(self.p)
        assert newest(self.saved[:BANK],stride(self.saved[:BANK]))[1] == \
            (newest(before[:BANK],stride(before[:BANK]))[1]+1) % (1 << 32), "Acceptance must publish once"
        assert self.saved[BANK:] == self.original[BANK:], "Acceptance changed another family career"
        assert self.api("game", self.saved[:BANK]) == self.game
        assert "Event completed" in screen_lines(self.p)
        assert screen_lines(self.p)[17] == "B: Back"
        self.capture("completed")
        self.tap("a"); self.unchanged()  # One reward even after another A.
        self.record["checkpoints"].append({"state": self.state(), "game_sha256": digest(self.game),
            "cartridge_sha256": digest(self.saved), "other_banks_sha256": digest(self.saved[BANK:])})
        # Integrated trade/profit notices wait for Hub. Compare that real
        # acknowledgement to the exact production codec, independently of
        # the one-checkpoint transaction and unchanged completed page above.
        settled=self.api("settled",self.saved[:BANK])+self.saved[BANK:]
        if not from_landing:
            self.tap("b"); assert self.value("page")==REPORT
        self.tap("b",settle=1200); assert self.value("page")==HUB
        assert self.live()==self.game
        assert cartridge(self.p)==settled,"Unexpected state write while acknowledging an earned award"
        self.record["notice_checkpoint"]=settled!=self.saved
        self.saved=settled
        self.p.stop(save=False)
        self.local.with_suffix(".gbc.ram").write_bytes(self.saved)
        self.p = boot(self.local)
        self.tap("a", settle=1200)
        assert self.value("page") == HUB
        self.unchanged()
        self.capture("cold-resume")

    def resolve_offer(self, kind, title):
        # Return to port and make an actual sale. This either releases the
        # occupied slot/bay or supplies cash; no memory patch changes the offer.
        self.tap("b"); assert self.value("page") == REPORT
        self.tap("b"); assert self.value("page") == HUB
        if kind=="reactor-no-space":
            open_hub_option(self.p, "MARKET")
            assert self.value("page")==MARKET and self.value("good")==0
            assert self.value("tab_sell")==0
            self.tap("right"); self.tap("a")
            if "st_loop_key" in self.names and self.value("quantity") > 1:
                self.tap("select")
            assert self.value("page")==TRADE and self.value("quantity")==1
            expected=self.api("sell-water",self.game)
        else:
            category=1 if kind=="lightning-shield-no-slot" else 2 if kind=="compactor-no-slot" else 0
            command=("sell-laser","sell-shield","sell-gadget")[category]
            open_hub_option(self.p, "SHIPYARD")
            select_shipyard(self.p, "SELL EQUIPMENT")
            assert self.value("page") == SELL
            for _ in range(category):self.tap("right")
            self.tap("a"); assert self.value("page") == SELL_CONFIRM
            expected = self.api(command, self.game)
        self.tap("a", settle=1200)
        assert self.live() == expected, "Unblocking sale differs from the existing transaction"
        self.game = expected; self.saved = cartridge(self.p)
        assert self.saved[BANK:] == self.original[BANK:]
        assert self.api("game",self.saved[:BANK])==self.game
        if kind!="reactor-no-space":
            self.tap("b"); assert self.value("page") == SHIP
        self.tap("b"); assert self.value("page") == HUB
        self.tap("select"); self.tap("a")
        self.offer(title, None)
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
                if kind in ("morgan-laser-no-slot", "moon-poor", "moon-reserved", "skill-poor",
                            "record-poor", "sealed-cargo-poor", "tribbles-poor", "reactor-no-space",
                            "compactor-no-slot", "lightning-shield-no-slot"):
                    test.resolve_offer(kind,title)
            else:
                if kind=="moon":
                    for _ in range(160):
                        test.p.tick(1,render=True)
                        assert test.display()==original_display,"Moon offer gained an idle effect"
                    test.unchanged()
                test.accept()
            test.record["result"] = "pass"
            (out / "failure.png").unlink(missing_ok=True)
            return test.record
        except BaseException:
            test.p.screen.image.save(out / "failure.png")
            raise
        finally:
            test.p.stop(save=False)


def landing(args, full=False, dismiss=False):
    kind = "flight-full" if full else "flight"
    out = args.output / ("flight-dismiss" if dismiss else kind)
    out.mkdir(parents=True, exist_ok=True)
    raw = subprocess.check_output([str(args.planner), "--campaign-available-" + kind])
    with TemporaryDirectory(prefix="starport-offer-route-") as temporary:
        local = Path(temporary) / "flight.gbc"
        shutil.copyfile(args.rom, local)
        local.with_suffix(".gbc.ram").write_bytes(raw)
        test = Offer(args, local, raw, out)
        try:
            test.tap("a", settle=1200)
            test.tap("right"); test.tap("a")
            assert "A: Warp B: Back" in screen_lines(test.p)
            # Holding the launch button never accepts an offer.
            test.p.button_press("a"); test.p.tick(450)
            test.p.button_release("a"); test.p.tick(200)
            test.saved = cartridge(test.p)
            test.game = test.api("game", test.saved[:BANK])
            assert test.saved[BANK:] == raw[BANK:]
            assert test.state()["world"] != test.record["initial"]["world"]
            assert test.state()["medicine"] == 0
            test.unchanged(); test.capture("landing")
            if not full:
                test.offer("JAPORI DISEASE", None)
                if not dismiss:
                    test.accept(from_landing=True)
                    return test.record
                test.tap("b")
            assert test.value("page") == HUB
            test.unchanged()
            test.tap("select"); test.tap("a")
            test.offer("JAPORI DISEASE", "Not enough free bays" if full else None)
            test.tap("b"); assert test.value("page") == REPORT
            test.tap("b"); assert test.value("page") == HUB
            test.unchanged()
            return test.record
        finally:
            test.p.stop(save=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path); parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/campaign-availability"))
    parser.add_argument("--fallback", action="store_true")
    parser.add_argument("--expect-baseline", action="store_true")
    parser.add_argument("--case", action="append", choices=[case[0] for case in CASES],
                        help="Run only this fixture (repeatable); default is every offer")
    args = parser.parse_args()
    args.rom = args.rom.resolve(); args.planner = args.planner.resolve()
    if args.fallback:
        for key in (*REVIEWS.values(), "STORY_WIDE_REVIEW", "STORY_JAREK_REVIEW", "STORY_EXPERIMENT_REVIEW", "STORY_FONT_REVIEW"):
            os.environ[key] = "0"
    else: configure(10, True)
    files = ("src/campaign.c", "src/campaign.h", "src/cargo_quests.c", "src/cargo_quests.h",
             "src/boss_quests.c", "src/boss_quests.h", "src/moon_offer_art.c", "src/moon_offer_tiles.h",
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
        if args.case and kind not in args.case:continue
        summary["cases"][kind] = run_case(args, kind, title, warning)
        print("PASS campaign availability:", kind, flush=True)
    if "st_arrival_page" in symbols(args.rom.with_suffix(".noi")) and (not args.case or "medicine-offer" in args.case):
        summary["landings"] = [landing(args), landing(args, dismiss=True), landing(args, full=True)]
        print("PASS: landing prompt, held launch, accept, dismiss, reopen, full hold and cold resume", flush=True)
    summary["result"] = "pass"
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PASS: campaign blockers, exact native controls/art, passive family saves, actual rewards and cold resume", flush=True)


if __name__ == "__main__":
    main()
