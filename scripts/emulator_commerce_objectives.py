#!/usr/bin/env python3
"""Actual bank reasons, pod reserves, Market caps and contextual objectives.

ROM PLANNER --output DIR [--integrated] [--legacy-fixture SRAM] uses the
current save codec and real controls. No live game, ROM or SRAM patching.
The optional integrated Legacy input is the existing core-review fixture.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from contextlib import contextmanager
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (boot, glyph_address, graphical_footer,
                                 open_hub_option, press, read_console_span,
                                 screen_lines, trade_panel_data)
from emulator_interrupted_save import BANK, cartridge
from emulator_quest_offers_review import configure
from emulator_service_availability import run as service_case
from profile_startup import symbols

HUB, MARKET, TRADE, BANK_PAGE, LOG, PICKER = 1, 2, 3, 16, 34, 46
GOODS = ("Water", "Furs", "Food", "Ore", "Games", "Blasters", "Medicine",
         "Machines", "Alien Crystals", "Robots")


def digest(data):
    return hashlib.sha256(data).hexdigest()


class Session:
    def __init__(self, args, local, fixture, out):
        self.args, self.local, self.out = args, local, out
        self.names = symbols(args.rom.with_suffix(".noi"))
        self.sram = fixture
        self.game = self.api("--departure-game", fixture[:BANK])
        self.address = self.names["st_main_game"][1]
        assert 0xc000 <= self.address < self.address + len(self.game) <= 0xd000
        self.p = boot(local)
        self.record = {"fixture_sha256": digest(fixture), "captures": [], "metrics": {}, "checks": []}
        self.calls = []
        self.hook()
        self.tap("a", 1200)

    def hook(self):
        bank, address = self.names["st_ui_action_footer"]
        self.p.hook_register(bank, address, self.calls.append, "footer")

    def api(self, flag, data=None):
        return subprocess.check_output([str(self.args.planner), flag], input=data)

    def state(self, game=None):
        return json.loads(self.api("--departure-state", self.game if game is None else game))

    def value(self, name):
        address = self.names["st_main_" + name][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def live(self):
        return bytes(self.p.memory[self.address:self.address + len(self.game)])

    def check(self):
        assert self.live() == self.game, "Passive input changed complete game/RNG"
        assert cartridge(self.p) == self.sram, "Passive input changed a cartridge SRAM bank"
        assert_speed(self.p)

    def rows(self):
        return screen_lines(self.p)

    def tap(self, key, settle=40, passive=True):
        press(self.p, key, settle=settle)
        if passive:
            self.check()

    def measure(self, key, label, predicate, budget=12):
        self.p.button_press(key)
        try:
            for frame in range(1, 81):
                self.p.tick(1, render=True)
                if frame == 2:
                    self.p.button_release(key)
                if frame >= 2 and predicate():
                    break
            else:
                raise AssertionError((label, "No complete expected display", self.rows()))
        finally:
            self.p.button_release(key)
        self.p.tick(8, render=True)
        assert predicate(), (label, "Display changed after completion", self.rows())
        self.check()
        ceiling = budget if EXPECT_FAST else budget * 2
        assert frame <= ceiling, (label, frame, ceiling)
        self.record["metrics"][label] = frame

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.out / (label + ".png")
        self.p.screen.image.save(path)
        self.record["captures"].append({"file": path.name, "sha256": digest(path.read_bytes()),
            "rows": self.rows(), "game_sha256": digest(self.live()),
            "sram_sha256": digest(cartridge(self.p))})

    def open(self, label):
        open_hub_option(self.p, label)
        self.check()

    def log(self):
        self.tap("select")
        self.tap("right")
        assert self.value("page") == LOG and self.rows()[0] == "QUEST LOG", self.rows()

    def commit(self, key, expected):
        self.tap(key, 40, passive=False)
        assert self.live() == expected, "ROM transaction differs from packed backend outcome"
        self.game = expected
        assert cartridge(self.p) == self.sram, "Bank transaction stopped being deferred"

    def save_resume(self, label):
        original = self.sram
        self.tap("start", 1200, passive=False)
        assert self.value("page") == HUB and self.live() == self.game
        self.sram = cartridge(self.p)
        assert self.sram[BANK:] == original[BANK:], "Save touched another player's career"
        assert self.api("--departure-game", self.sram[:BANK]) == self.game
        self.p.stop(save=False)
        self.local.with_suffix(".gbc.ram").write_bytes(self.sram)
        self.p = boot(self.local)
        self.hook()
        self.tap("a", 1200)
        assert self.value("page") == HUB
        self.capture(label)


@contextmanager
def session(args, name, fixture):
    out = args.output / name
    out.mkdir(parents=True, exist_ok=True)
    raw = fixture.read_bytes() if isinstance(fixture, Path) else subprocess.check_output([str(args.planner), fixture])
    assert len(raw) == 4 * BANK
    with TemporaryDirectory(prefix="commerce-objectives-") as temp:
        local = Path(temp) / "review.gbc"
        shutil.copyfile(args.rom, local)
        local.with_suffix(".gbc.ram").write_bytes(raw)
        t = Session(args, local, raw, out)
        try:
            yield t
        except BaseException:
            t.capture("failure")
            raise
        finally:
            t.p.stop(save=False)
            (out / "report.json").write_text(json.dumps(t.record, indent=2) + "\n")


def bank_refusals(args):
    records = {}
    cases = (("no-debt", "--commerce-bank-open", "No debt to repay", ("select", "down")),
             ("no-cash", "--commerce-bank-no-cash", "No cash to repay", ("select", "down")),
             ("credit-cap", "--commerce-bank-cap", "Credit cap reached", ("a", "up")),
             ("loan-limit", "--departure-debt", "Loan limit reached", ("a", "up")))
    for name, fixture, reason, keys in cases:
        with session(args, "bank-" + name, fixture) as t:
            t.open("BANK")
            if name == "no-cash":
                before = t.state()
                assert (before["credits"], before["debt"]) == (49, 100)
                t.commit("select", t.api("--departure-apply-repay", t.game))
                assert (t.state()["credits"], t.state()["debt"]) == (0, 51)
                t.p.tick(700)
                t.sram = cartridge(t.p)
            elif name == "credit-cap":
                assert (t.state()["credits"], t.state()["debt"]) == (99999999, 0)
            elif name == "loan-limit":
                assert (t.state()["credits"], t.state()["debt"], t.state()["loan"]) == (20000, 100501, 0)
            t.capture("entry")
            scene = t.p.screen.image.convert("RGB").crop((0, 0, 160, 136)).tobytes()
            for key in keys:
                t.measure(key, key + "_frames", lambda: t.rows()[17] == reason)
                assert t.value("page") == BANK_PAGE
                assert t.p.screen.image.convert("RGB").crop((0, 0, 160, 136)).tobytes() == scene
                t.capture("refused-" + key)
            if name == "credit-cap":
                t.tap("select")
                assert t.rows()[17] == "No debt to repay", t.rows()
                t.capture("repay-has-own-reason")
            if name == "no-debt":
                initial = t.state()
                t.commit("a", t.api("--departure-apply-borrow", t.game))
                assert (t.state()["credits"], t.state()["debt"]) == (initial["credits"] + 500, 500)
                t.capture("borrowed")
                t.tap("down")
                assert t.rows()[3] == "REPAY DEBT" and t.rows()[10] == "Amount: 500"
                t.capture("repay-editor")
                t.tap("select"); assert t.rows()[10] == "Amount: 0"
                t.tap("right"); assert t.rows()[12] == "Step: 1000"
                t.tap("left"); assert t.rows()[12] == "Step: 100"
                t.capture("zero-and-step")
                t.tap("a"); assert t.value("page") == BANK_PAGE
                t.tap("down"); t.tap("b"); assert t.value("page") == BANK_PAGE
                t.tap("down")
                t.commit("a", t.api("--departure-apply-repay", t.game))
                assert (t.state()["credits"], t.state()["debt"]) == (initial["credits"], 0)
                t.capture("editor-commit")
                t.save_resume("cold-resume")
                t.open("BANK"); t.capture("cold-bank")
            t.record["checks"].append("Exact attempted-action reason; full game/RNG and four SRAM banks unchanged on refusal; hall art/ledger untouched")
            records[name] = t.record
    return records


def assert_caps(t, available):
    assert graphical_footer(t.p) == ("A: Quantity B: Back" if available else "B: Back"), t.rows()
    _, caps = trade_panel_data()
    for tile in (95, 96):
        a = glyph_address(t.p, tile)
        assert bytes(t.p.memory[0, a:a + 16]) == caps[(tile - 95) * 16:(tile - 94) * 16]
    assert bytes(t.p.memory[1, 0x9800 + 17 * 32:0x9800 + 17 * 32 + 20]) == bytes(20)


def market(args):
    records = {}
    with session(args, "market", "--commerce-market") as t:
        t.open("MARKET")
        assert_caps(t, True); assert not t.rows()[16]
        t.capture("buy")
        t.tap("a"); assert t.value("page") == TRADE
        t.capture("quantity")
        t.tap("b"); assert t.value("page") == MARKET
        t.tap("right"); assert_caps(t, True)
        t.capture("sell")
        calls = len(t.calls)
        for i in range(1, 10):
            ready = i < 8
            reason = "" if ready else "None aboard" if i == 8 else "No local quote"
            t.measure("down", "cursor_" + str(i), lambda i=i, reason=reason:
                t.value("good") == i and t.rows()[14] == GOODS[i] and t.rows()[16] == reason)
            assert_caps(t, ready)
            if i in (1, 8, 9):
                t.capture("sell-good-" + str(i))
        assert len(t.calls) == calls, "Cursor updates reloaded the graphical footer"
        t.tap("a"); assert t.value("page") == MARKET
        # No sale quote does not prevent deliberate disposal of owned cargo.
        t.tap("select"); assert t.value("page") == TRADE
        assert t.rows()[3] == "Dump: Robots" and t.rows()[17] == "A: Dump B: Cancel"
        t.capture("unquoted-dump"); t.tap("b")
        t.tap("down"); assert_caps(t, True)
        t.tap("select"); assert t.value("page") == TRADE
        assert t.rows()[17] == "A: Dump B: Cancel"
        t.capture("dump"); t.tap("b")
        t.p.button_press("select"); t.p.tick(32); t.p.button_release("select"); t.p.tick(80)
        t.check(); assert t.value("market_profit") == 1
        assert t.rows()[17] == "A: Sell B: Back"
        t.capture("profit")
        t.tap("b"); assert not t.value("market_profit"); assert_caps(t, True)
        t.capture("profit-return")
        calls = len(t.calls)
        t.tap("left"); assert not t.value("tab_sell"); assert_caps(t, True)
        assert len(t.calls) == calls, "Tab update reloaded unchanged footer patterns"
        t.capture("buy-return")
        t.record["checks"].append("Paired exact cap glyphs/spacing; row16 status only; unchanged transactions, tabs, Dump, Profit and cancellations; no cap upload on cursor or same-action tab changes")
        records["market"] = t.record
    with session(args, "market-event", "--commerce-market-event") as t:
        t.open("MARKET"); t.tap("down"); t.tap("down")
        assert t.rows()[14] == "Food!Crop failure", t.rows()
        assert bytes(t.p.memory[1, 0x9800 + 32 * 6 + 10:0x9800 + 32 * 6 + 15]) == bytes([7]) * 5
        assert_caps(t, True); t.capture("buy-event")
        before = t.p.screen.image.tobytes()
        t.tap("b"); t.open("MARKET")
        assert t.p.screen.image.tobytes() == before, "Partial and full market render differ"
        t.tap("right"); assert_caps(t, False)
        assert t.rows()[16] == "None aboard"
        t.capture("sell-event")
        t.record["checks"].append("Event marker, price palette and ordinary footer coexist; full/cursor rendering agrees")
        records["event"] = t.record
    return records


def objectives(args):
    records = {}
    for name, fixture in (("empty", "--commerce-empty"), ("undisclosed", "--commerce-undisclosed")):
        with session(args, "objectives-" + name, fixture) as t:
            t.log()
            if name == "empty":
                assert "No open quests" in t.rows() and not t.rows()[15] and not t.rows()[16]
                assert t.rows()[9:11] == ["Check port reports", "and read the news."]
                assert t.rows()[12] == "Explore new worlds."
            else:
                assert any("Find Prof. Berger" in row for row in t.rows()), t.rows()
                assert t.rows()[16] == "Explore for clues", t.rows()
            assert t.rows()[17] == "B: Back"
            t.capture("entry")
            before = t.p.screen.image.tobytes()
            for key in ("up", "down", "a", "select", "right"):
                t.tap(key)
                assert t.value("page") == LOG and t.p.screen.image.tobytes() == before, (name, key, t.rows())
            t.capture("passive-inputs")
            t.save_resume("start-save-and-resume")
            t.log(); t.capture("cold-log")
            t.record["checks"].append("No empty picker detour or unavailable move/clear hint; complete game/RNG and SRAM unchanged during browsing; Start still saves and returns to port; cold resume retains exact career")
            records[name] = t.record
    for name, fixture in (("revealed", "--commerce-revealed"), ("multiple", "--campaign-quest-overflow")):
        with session(args, "objectives-" + name, fixture) as t:
            t.log(); t.capture("log")
            assert t.rows()[16] == ("Select: Track" if name == "revealed" else "U/D Move SEL: Track"), t.rows()
            t.tap("select"); assert t.value("page") == PICKER
            assert not t.rows()[16] and not any("Start on map" in row for row in t.rows())
            t.capture("untracked-picker")
            t.tap("select"); assert t.value("page") == PICKER, "Untracked Select cleared/closed the picker"
            t.tap("down"); t.tap("up"); t.capture("browsed-picker")
            t.tap("a", passive=False)
            assert t.value("page") == LOG and t.value("tracked_world") < 120
            assert cartridge(t.p) == t.sram
            t.game = t.live(); t.capture("tracked-log")
            t.tap("select"); assert t.rows()[16] == "Select: Clear"
            t.capture("tracked-picker")
            t.tap("b"); assert t.value("page") == LOG
            t.tap("select"); t.tap("select", passive=False)
            assert t.value("page") == LOG and t.value("tracked_world") == 120
            assert cartridge(t.p) == t.sram
            t.game = t.live(); t.capture("cleared-log")
            t.record["checks"].append("Revealed choices remain trackable, only tracked picker advertises Clear; actual pin/clear retain identity rules; passive browsing and Back do not write SRAM")
            records[name] = t.record
    if args.integrated and args.legacy_fixture:
        with session(args, "objectives-legacy", args.legacy_fixture) as t:
            # Core-review's genuine previous-career record is published by
            # the existing paid newspaper action, not an injected objective.
            # The log learns of it only after the dispatch's deliberate read.
            t.tap("select"); t.tap("select")
            t.tap("a", 800, passive=False)
            t.game = t.live(); t.sram = cartridge(t.p)
            t.tap("b"); t.tap("b"); assert t.value("page") == HUB
            t.log(); assert "No open quests" in t.rows() and not t.rows()[16], t.rows()
            t.capture("unread-legacy-log")
            t.tap("left"); assert t.value("page") == LOG
            t.tap("b"); t.tap("b"); assert t.value("page") == HUB
            t.tap("select"); t.tap("select")
            assert "SEL: LEGACY STORY" in t.rows(), t.rows()
            t.tap("select", 800, passive=False)
            assert t.value("page") == 48
            t.game = t.live(); t.sram = cartridge(t.p)
            t.capture("first-deliberate-read")
            t.tap("b"); t.tap("b"); t.tap("b")
            assert t.value("page") == HUB
            t.log(); assert "No open quests" in t.rows() and t.rows()[16] == "Left: Legacy", t.rows()
            t.capture("empty-legacy-log")
            t.tap("select"); assert t.value("page") == LOG
            t.tap("left"); assert t.value("page") == 48
            t.capture("legacy-dispatch")
            t.tap("b"); assert t.value("page") == LOG
            t.capture("legacy-return")
            t.tap("left"); t.tap("a", 800, passive=False)
            t.game = t.live(); t.sram = cartridge(t.p)
            t.tap("b"); assert t.value("page") == LOG
            assert t.rows()[16] == "L:Legacy SEL: Track", t.rows()
            t.capture("accepted-legacy-log")
            t.tap("select"); assert t.value("page") == PICKER
            assert not t.rows()[16], t.rows()
            t.capture("legacy-target-picker"); t.tap("b")
            t.record["checks"].append("Unread Legacy stays undisclosed; deliberate read enables Left Legacy on the empty log; acceptance retains both Legacy and Track; Select never opens an empty picker; browsing and Back preserve game/save")
            records["legacy"] = t.record
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path); parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--integrated", action="store_true")
    parser.add_argument("--legacy-fixture", type=Path)
    parser.add_argument("--family", choices=("bank", "pod", "market", "objectives"))
    args = parser.parse_args()
    args.rom, args.planner, args.output = args.rom.resolve(), args.planner.resolve(), args.output.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    configure(10, True)
    report = {"rom_sha256": digest(args.rom.read_bytes()), "always_double_speed": EXPECT_FAST,
              "integrated": args.integrated, "legacy_fixture": bool(args.legacy_fixture), "families": {}}
    for name, check in (("bank", bank_refusals), ("market", market), ("objectives", objectives)):
        if not args.family or args.family == name:
            report["families"][name] = check(args)
            print("PASS", name, len(report["families"][name]), "sessions", flush=True)
    if not args.family or args.family == "pod":
        report["families"]["pod"] = {}
        for name, status in (("pod-below", 2), ("pod-exact", 0), ("pod-reserve-below", 2),
                             ("pod-reserve-exact", 0), ("pod-reserve-zero", 2), ("pod-low-tech", 8)):
            report["families"]["pod"][name] = service_case(args, name, status)
    report["session_count"] = sum(len(family) for family in report["families"].values())
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print("PASS commerce/objectives", report["session_count"], "native sessions", report["rom_sha256"], flush=True)


if __name__ == "__main__":
    main()
