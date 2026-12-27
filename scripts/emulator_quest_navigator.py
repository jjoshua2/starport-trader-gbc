#!/usr/bin/env python3
"""Real Quest Log -> Navigator controls, return context and passive saves.

The matching planner uses the production codec and generated geometry. Right
only opens the existing map; tracking, voyage eligibility and confirmation
remain independent. --expect-baseline requires Right to do nothing and records
the former four-press route (or three presses with an explicit START save).
No live memory writes, synthetic map coordinates or injected failures.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
from contextlib import contextmanager
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (boot, press, screen_lines, packed_quest_span,
                                 quest_page_summary, title_state, open_hub_option,
                                 glyph_address, graphical_footer)
from emulator_encounter_actions import wait_encounter_or_hub, safe_handle
from emulator_interrupted_save import BANK, cartridge
from emulator_local_chart_latency import local_rows
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
HUB, MAP, WARP, REPORT, LOG, AVERAGE, TRACK, LEGACY = 1, 4, 5, 30, 34, 37, 46, 48


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


class Navigator:
    def __init__(self, args, rom, local, p, raw, output, baseline):
        self.args, self.rom, self.local, self.p = args, rom, local, p
        self.names = symbols(rom.with_suffix(".noi"))
        self.original = self.saved = raw
        self.game = self.api("game", raw)
        self.state = json.loads(self.api("state", raw))
        self.output, self.baseline = output, baseline
        self.record = {"fixture_sha256": hashlib.sha256(raw).hexdigest(), "fixture": self.state,
                       "captures": [], "metrics": {}, "checkpoints": [], "checks": []}

    def api(self, command, raw):
        return subprocess.check_output([str(self.args.planner), "--quest-nav-" + command], input=raw[:BANK])

    def value(self, name):
        address = self.names["st_main_" + name][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def flag(self, expected):
        if not self.baseline:
            assert self.value("quest_map_return") == expected

    def live(self):
        address = self.names["st_main_game"][1]
        return game_bytes(self.p, address, len(self.game))

    def unchanged(self):
        assert self.live() == self.game, "Navigation changed game/RNG or tracking"
        assert cartridge(self.p) == self.saved, "Passive navigation wrote SRAM"
        assert_speed(self.p)

    def tap(self, key, settle=40):
        press(self.p, key, settle=settle)
        assert_speed(self.p)

    def display(self):
        return planes(self.p), pixels(self.p)

    def measure(self, key, label):
        seen = [self.display()]
        self.p.button_press(key)
        try:
            for frame in range(1, 81):
                self.p.tick(1, render=True)
                if frame == 2:
                    self.p.button_release(key)
                seen.append(self.display())
        finally:
            self.p.button_release(key)
        final = seen[-1]
        assert seen[0] != final, (label, "no transition")
        elapsed = max(i + 1 for i, state in enumerate(seen) if state != final)
        assert elapsed < 80, (label, "screen never settled")
        self.record["metrics"][label] = elapsed
        assert_speed(self.p)
        return elapsed

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.output / (label + ".png")
        assert path.name not in {item["file"] for item in self.record["captures"]}
        self.p.screen.image.save(path)
        rows = local_rows(self.p) if self.value("page") == MAP and self.value("map_local") else screen_lines(self.p)
        self.record["captures"].append({"file": path.name, "sha256": sha256(path), "screen": rows})

    def open_log(self, held=False):
        assert self.value("page") == HUB
        self.tap("select")
        assert self.value("page") == REPORT
        if held:
            self.p.button_press("right"); self.p.tick(80)
            assert self.value("page") == LOG, "Held report Right leaked through Quest Log"
            self.p.button_release("right"); self.p.tick(40)
        else:
            self.tap("right")
        self.log()
        self.unchanged()

    def goal(self):
        identity = self.value("quest_id")
        return next((g for g in self.state["goals"] if g["id"] == identity), {"world": 120})

    def empty_log(self, rows):
        assert self.value("quest_cursor") == self.value("quest_id") == 0
        assert rows[1] == self.state["world"] + " Nav:All", rows
        expected = {7: "No open quests", 9: "Check port reports",
                    10: "and read the news.", 12: "Explore new worlds.", 17: "B: Back"}
        for y in range(2, 18):
            assert rows[y] == expected.get(y, ""), (y, rows)
        # Verify the declared search emblem independently of the decoder's
        # art-cell mask, including its actual patterns and BG0 palette.
        header = (ROOT / "src/quest_log_tiles.h").read_text()
        match = re.search(r"quest_log_tiles\[13\]\[192\]=\{(.*?)\};", header, re.S)
        patterns = bytes(int(v, 16) for v in re.findall(r"0x[0-9a-fA-F]+", match[1]))
        assert len(patterns) == 13 * 192
        for y in range(3):
            off = 0x9800 + 32 * (3 + y)
            assert bytes(self.p.memory[0, off:off + 20]) == bytes(8) + bytes(range(192 + 4 * y, 196 + 4 * y)) + bytes(8)
            assert bytes(self.p.memory[1, off:off + 20]) == bytes(8) + bytes([7]) * 4 + bytes(8)
        for tile in range(12):
            address = glyph_address(self.p, 192 + tile)
            assert bytes(self.p.memory[0, address:address + 16]) == patterns[2 * 192 + tile * 16:2 * 192 + (tile + 1) * 16]
        # Empty logs have no pager, route legend/cue or unavailable action.
        for y in (2, 15, 16):
            off = 0x9800 + 32 * y
            assert bytes(self.p.memory[0, off:off + 20]) == bytes(20)
            assert bytes(self.p.memory[1, off:off + 20]) == bytes([2 if y == 16 else 0]) * 20
        assert graphical_footer(self.p) == "B: Back"
        assert bytes(self.p.memory[1, 0x9a20:0x9a34]) == bytes([6]) * 20

    def log(self):
        assert self.value("page") == LOG, screen_lines(self.p)
        rows = screen_lines(self.p)
        count, cursor = self.value("quest_count"), self.value("quest_cursor")
        assert rows[0] == "QUEST LOG"
        if not count and not self.baseline:
            self.empty_log(rows)
            self.flag(0)
            return False
        assert quest_page_summary(rows) == f"Page {1 + cursor // 4}/{max(1, (count + 3) // 4)}  {count} " + ("quest" if count == 1 else "quests")
        goal = self.goal()
        eligible = bool(self.value("quest_id") and goal.get("reachable") and goal["world"] != self.state["current"])
        cue = packed_quest_span(self.p, 15, 7, 5, 227)
        assert cue == ("R:Map" if eligible and not self.baseline else ""), (goal, rows)
        attrs = bytes(self.p.memory[1, 0x99e0:0x99f4])
        assert attrs == (bytes([9]) * 20 if self.baseline else bytes([9]) * 7 + bytes([10]) * 5 + bytes([9]) * 8)
        self.flag(0)
        return eligible

    def empty_controls(self):
        assert not self.baseline and self.value("quest_count") == 0
        before = self.display()
        for key in ("up", "down", "left", "right", "a", "select"):
            self.tap(key)
            assert self.display() == before, (key, screen_lines(self.p))
            self.log(); self.unchanged()
        self.tap("b"); assert self.value("page") == REPORT
        self.unchanged()
        self.tap("right"); self.log(); self.unchanged()
        assert self.display() == before, "Empty log Back/reopen changed its composition"
        self.record["checks"].append("Composed empty log has exact search art and discovery text, only Back, no pager/map cue or inactive controls; all passive inputs and Back/reopen preserve game/RNG/SRAM")

    def select(self, cursor):
        assert cursor < self.value("quest_count")
        while self.value("quest_cursor") != cursor:
            self.tap("down" if self.value("quest_cursor") < cursor else "up")
            self.log(); self.unchanged()
        self.log()

    def pin(self):
        identity = self.value("quest_id")
        assert identity
        offset = self.state["pin_offset"]
        expected = bytearray(self.game)
        expected[offset] = 0 if expected[offset] == identity else identity
        self.tap("a")
        self.game = bytes(expected)
        self.log(); self.unchanged()
        assert screen_lines(self.p)[17] == ("A: Untrack B: Back" if expected[offset] else "A: Track B: Back")

    def shortcut(self, label, held=False):
        eligible = self.log()
        before = self.display()
        cursor = self.value("quest_cursor")
        if not eligible or self.baseline:
            self.tap("right")
            assert self.display() == before and self.value("quest_cursor") == cursor
            self.log(); self.unchanged()
            return None
        goal = self.goal()
        if held:
            self.p.button_press("right"); self.p.tick(100)
            assert self.value("target") == goal["world"], "Held shortcut Right skipped the selected destination"
            self.p.button_release("right"); self.p.tick(40)
        else:
            elapsed = self.measure("right", label + "_entry_frames")
            assert not EXPECT_FAST or elapsed <= 12, (label, "Quest map entry exceeded 12 frames", elapsed)
        assert self.value("page") == MAP and self.value("target") == goal["world"]
        assert self.value("map_local") == self.value("jump_mode") == 0
        rows = screen_lines(self.p)
        assert rows[2] == "GALAXY MAP SEL: View" and rows[14] == goal["name"], rows
        self.flag(1); self.unchanged()
        self.capture(label + "-map")
        return before

    def back_to_log(self, before):
        self.tap("b")
        self.log()
        assert self.display() == before, "Map Back lost the selected card/page or changed its pixels"
        self.unchanged()

    def ordinary_map(self):
        assert self.value("page") == HUB
        self.tap("right"); self.flag(0)
        assert self.value("page") == MAP
        self.tap("b"); self.flag(0)
        assert self.value("page") == HUB
        self.unchanged()

    def checkpoint(self, label, changed=False):
        assert self.value("page") == HUB
        self.tap("start", 1200)
        raw = cartridge(self.p)
        assert raw[BANK:] == self.original[BANK:]
        game = self.api("game", raw)
        assert game == self.live()
        if not changed:
            assert game == self.game
        self.saved, self.game = raw, game
        self.state = json.loads(self.api("state", raw))
        self.p.tick(360, render=False); self.unchanged()
        self.record["checkpoints"].append({"label": label, "state": self.state,
            "cartridge_sha256": hashlib.sha256(raw).hexdigest(),
            "other_banks_sha256": hashlib.sha256(raw[BANK:]).hexdigest()})


@contextmanager
def session(args, rom, kind, output, baseline):
    output.mkdir(parents=True, exist_ok=True)
    flag = "--quest-identity-survey" if kind == "legacy" else "--quest-nav-" + kind
    raw = subprocess.check_output([str(args.planner), flag])
    assert len(raw) == 4 * BANK and all(any(raw[b * BANK:(b + 1) * BANK]) for b in range(4))
    with TemporaryDirectory(prefix="starport-quest-navigator-") as temp:
        local = Path(temp) / "navigator.gbc"
        shutil.copyfile(rom, local); local.with_suffix(".gbc.ram").write_bytes(raw)
        test = Navigator(args, rom, local, boot(local), raw, output, baseline)
        try:
            test.tap("a", 1200)
            assert test.value("page") == HUB
            test.unchanged()
            yield test
        except BaseException:
            test.p.screen.image.save(output / "failure.png")
            raise
        else:
            (output / "failure.png").unlink(missing_ok=True)
        finally:
            test.p.stop(save=False)


def detour(test, before):
    test.tap("select")
    assert screen_lines(test.p)[2] == "TECH LEVEL SEL: View"
    test.tap("start"); assert test.value("map_local") == 1
    test.flag(1); test.capture("shortcut-local")
    test.tap("start")
    for _ in range(4):
        if screen_lines(test.p)[2] == "GALAXY MAP SEL: View":
            break
        test.tap("select")
    assert screen_lines(test.p)[2] == "GALAXY MAP SEL: View"
    test.tap("a"); assert test.value("page") == WARP
    assert screen_lines(test.p)[3] == "Target: " + test.goal()["name"]
    test.flag(1); test.capture("shortcut-voyage")
    target = test.value("target")
    test.tap("select"); assert test.value("page") == AVERAGE
    test.tap("down")
    assert test.value("target") != target
    test.flag(1); test.capture("shortcut-average")
    test.tap("b"); assert test.value("page") == WARP
    test.flag(1)
    test.tap("b"); assert test.value("page") == MAP
    test.flag(1); test.unchanged()
    test.back_to_log(before)


def lifecycle(test):
    test.open_log(); test.select(1)
    assert test.shortcut("title-exit") is not None
    test.p.button_press("start"); test.p.tick(150, render=False)
    test.p.button_release("start"); test.p.tick(300)
    assert title_state(test.p) == "active"
    test.flag(0)
    raw = cartridge(test.p)
    assert raw[BANK:] == test.original[BANK:]
    assert test.api("game", raw) == test.game
    test.p.stop(save=False)
    test.local.with_suffix(".gbc.ram").write_bytes(raw)
    test.p = boot(test.local); test.saved = raw
    test.flag(0); test.tap("a", 1200)
    assert test.value("page") == HUB
    test.ordinary_map(); test.capture("cold-resume-hub")
    test.open_log(); test.select(1)
    assert test.shortcut("travel") is not None
    goal = test.goal()["world"]
    test.tap("a"); test.tap("a", 1200)
    for _ in range(80):
        if "Deliver the medicine" in screen_lines(test.p):
            assert screen_lines(test.p)[17] == "A: Accept B: Back"
            test.tap("b")
        stage, kind = wait_encounter_or_hub(test.p)
        assert stage != "ending", "Fixture voyage ended the career"
        test.flag(0)
        if stage == "hub":
            break
        safe_handle(test.p, kind)
    else:
        raise AssertionError("Actual voyage did not finish")
    test.checkpoint("travel", changed=True)
    assert test.state["current"] == goal and test.state["days"] == 1
    test.ordinary_map(); test.capture("travel-return-hub")
    # Replacement uses the existing title/menu confirmation path.
    test.p.button_press("start"); test.p.tick(150, render=False)
    test.p.button_release("start"); test.p.tick(300)
    assert title_state(test.p) == "active"
    test.tap("select"); test.tap("start")
    if "st_begin_commander" in test.names:
        assert "NEW COMMANDER" in screen_lines(test.p)
        test.tap("a")
    assert "career in slot 1?" in screen_lines(test.p), screen_lines(test.p)
    test.tap("a", 1800)
    assert test.value("page") == HUB
    test.flag(0); test.checkpoint("replacement", changed=True)
    assert test.state["days"] == 0 and test.state["pin"] == 0
    test.ordinary_map(); test.open_log()
    assert test.value("quest_count") == 0
    test.shortcut("new-empty"); test.empty_controls(); test.capture("new-career-empty-log")
    test.record["checks"].append("Actual voyage, held-START title exit, cold resume and confirmed replacement clear context; ordinary map Back returns to hub")


def route(test):
    test.open_log(held=True); test.select(1)
    assert test.value("quest_id") == 2 and test.goal()["name"] == "Japori"
    test.capture("selected-medicine")
    before = test.shortcut("direct")
    test.record["metrics"]["shortcut_presses"] = None if test.baseline else 1
    if before is not None:
        test.p.tick(360, render=False); test.unchanged()
        test.back_to_log(before)
        test.select(0); test.pin(); test.select(1)
        pin = test.game[test.state["pin_offset"]]
        assert pin == 1
        before = test.shortcut("different-pin", held=True)
        assert test.game[test.state["pin_offset"]] == pin
        detour(test, before)
        test.pin(); assert test.game[test.state["pin_offset"]] == 2
        test.pin(); assert test.game[test.state["pin_offset"]] == 0
    # The independent destination picker and B priority retain their roles.
    before = test.display()
    test.tap("select"); assert test.value("page") == TRACK
    test.tap("b"); test.log(); assert test.display() == before
    test.p.button_press("right"); test.p.button_press("b"); test.p.tick(80)
    test.p.button_release("right"); test.p.button_release("b"); test.p.tick(40)
    assert test.value("page") == REPORT
    test.tap("right"); test.select(1); test.unchanged()
    # Establish the same remembered ordinary target through real controls,
    # after prior detours may have changed it. This is comparison setup.
    test.tap("b"); test.tap("b"); test.tap("right")
    for _ in range(5):
        if test.value("target") == 27:
            break
        test.tap("up")
    assert test.value("target") == 27
    test.tap("b"); test.open_log(); test.select(1)
    # Four ordinary presses, with no tracking mutation or save shortcut.
    for index, key in enumerate(("b", "b", "right", "right")):
        test.measure(key, f"ordinary_step_{index + 1}_frames")
    assert test.value("page") == MAP and test.value("target") == 41
    assert screen_lines(test.p)[14] == "Japori"
    test.flag(0); test.unchanged(); test.capture("four-press-map")
    test.record["metrics"]["ordinary_presses"] = 4
    test.tap("up"); assert test.value("target") == 27
    test.tap("b"); assert test.value("page") == HUB
    test.open_log(); test.select(1)
    old = test.saved
    test.tap("start", 1200)
    assert test.value("page") == HUB and test.live() == test.game
    test.saved = cartridge(test.p)
    assert test.saved != old and test.saved[BANK:] == old[BANK:]
    assert test.api("game", test.saved) == test.game
    test.tap("right"); test.tap("right")
    assert test.value("page") == MAP and test.value("target") == 41
    assert screen_lines(test.p)[14] == "Japori"
    test.flag(0); test.unchanged(); test.capture("three-press-save-map")
    test.record["metrics"].update(save_path_presses=3, save_path_wrote_selected_bank=True)
    test.tap("b"); assert test.value("page") == HUB
    open_hub_option(test.p, "CAREER")
    assert test.value("page") == 17
    test.tap("select"); test.select(1)
    before = test.shortcut("career-origin")
    if before is not None:
        test.back_to_log(before)
    test.tap("b"); assert test.value("page") == 17
    test.tap("b"); assert test.value("page") == HUB
    test.unchanged()
    test.record["checks"].append("Baseline four ordinary presses or three with explicit save versus one passive Right; held entry/shortcut and B priority; A tracking and SELECT picker independent")
    if not test.baseline:
        lifecycle(test)


def pages(test):
    test.open_log()
    assert test.value("quest_count") == 10
    categories = set()
    for cursor in range(10):
        test.select(cursor)
        goal, title = test.goal(), screen_lines(test.p)[3 + 3 * (cursor % 4)]
        if title == "Find Prof. Berger":
            assert test.value("quest_id") == 0; categories.add("undisclosed")
        if goal["world"] == test.state["current"]:
            categories.add("current")
        if goal["world"] < 120 and not goal.get("reachable") and goal["world"] != test.state["current"]:
            categories.add("far")
        if title == "Singularity ready":
            categories.add("earned-singularity")
        if cursor in (0, 2, 5, 7, 9):
            test.capture(f"card-{cursor + 1}")
        before = test.shortcut(f"card-{cursor + 1}")
        if before is not None:
            if cursor >= 4:
                categories.add("later-page")
            test.back_to_log(before)
    assert {"undisclosed", "current", "far", "earned-singularity"} <= categories
    if not test.baseline:
        assert "later-page" in categories
    test.record["checks"].append("Ten genuine-codec quest boundaries: disclosed eligibility only, current/unrevealed/far no-op even with singularity earned, exact later-page return")


def wormhole(test, network):
    test.open_log()
    goal = test.goal()
    assert goal["name"] == "Utopia" and goal["reachable"] and goal["wormhole"] and test.state["fuel"] == 0
    if network:
        assert test.state["scenario"] == 8 and test.state["debt"] == 100001
    test.capture("eligible-wormhole-card")
    before = test.shortcut("wormhole")
    if before is None:
        test.tap("b"); test.tap("b"); test.tap("right")
        for _ in range(3):
            if test.value("target") == goal["world"]:
                break
            test.tap("right")
    assert test.value("target") == goal["world"]
    test.tap("a")
    rows = screen_lines(test.p)
    assert rows[3] == "Target: " + goal["name"]
    assert rows[13] == ("DEBT LIMIT: NO WARP" if network else "CANT PAY TRIP COSTS")
    assert rows[15] == "Voyage blocked" and rows[17] == ("A: Bank B: Back" if network else "B: Back"), rows
    assert rows[11] == f"Need cash: {goal['required_cash']}"
    test.capture("blocked-voyage")
    unchanged = test.display(); test.tap("a")
    if network:
        assert screen_lines(test.p)[0].endswith(" Bank"), screen_lines(test.p)
        test.tap("b")
    assert test.display() == unchanged
    test.tap("select"); assert test.value("page") == AVERAGE
    test.tap("b"); assert screen_lines(test.p) == rows
    test.tap("b"); assert test.value("page") == MAP
    if before is not None:
        test.flag(1); test.back_to_log(before)
    else:
        test.tap("b"); assert test.value("page") == HUB
    test.unchanged()
    test.record["checks"].append("Real zero-fuel wormhole is map-eligible while existing toll/debt confirmation remains blocked; Average/Back preserves return context")


def legacy(test):
    test.open_log(); test.select(2)
    assert test.value("quest_id") == 10 and screen_lines(test.p)[16] == "L:Legacy SEL: Track"
    before = test.display()
    test.tap("left"); assert test.value("page") == LEGACY
    test.capture("legacy-letter")
    test.tap("b"); test.log(); assert test.display() == before
    test.tap("select"); assert test.value("page") == TRACK
    test.tap("b"); test.log(); assert test.display() == before
    before = test.shortcut("survey")
    if before is not None:
        test.back_to_log(before)
    test.select(1)
    assert test.value("quest_id") == 7 and test.game[test.state["pin_offset"]] == 10
    before = test.shortcut("monster")
    if before is not None:
        test.back_to_log(before)
    test.unchanged()
    test.record["checks"].append("Real prior-captain survey: Left legacy and Select picker unchanged; same-world Monster shortcut preserves saved survey identity")


def run_case(args, rom, kind, output, baseline):
    with session(args, rom, kind, output, baseline) as test:
        if kind == "route": route(test)
        elif kind == "pages": pages(test)
        elif kind in ("wormhole", "network"): wormhole(test, kind == "network")
        elif kind == "legacy": legacy(test)
        else:
            test.open_log(); assert test.value("quest_count") == 0
            test.shortcut("empty")
            if not baseline:
                test.empty_controls()
            test.capture("empty-log")
            test.record["checks"].append("Empty log exposes no map hint and ignores Right")
        test.unchanged()
        test.record["result"] = "pass"
        return test.record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path); parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/quest-navigator"))
    parser.add_argument("--baseline", type=Path)
    parser.add_argument("--expect-baseline", action="store_true")
    parser.add_argument("--rom-source-revision")
    args = parser.parse_args(); args.planner = args.planner.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    names = symbols(args.rom.with_suffix(".noi"))
    integrated = "st_ach_live_load" in names
    if not args.expect_baseline:
        assert "st_main_quest_map_return" in names, "Candidate lacks the shortcut context symbol"
    files = ("scripts/emulator_quest_navigator.py", "tests/quest_navigator_fixture.h",
             "tests/average_prices_fixture.h", "tests/quest_log_fixture.h", "tests/quest_identity_fixture.h",
             "tests/emulator_career_planner.c", "tests/emulator_quest_planner.c",
             "scripts/emulator_defeat_test.py", "scripts/emulator_campaign_test.py",
             "scripts/emulator_quest_identity.py", "src/main.c", "src/main_screen.h",
             "src/main_render.c", "src/quest_navigation.c", "src/quest_log_ui.c", "src/quest_log_tiles.h", "src/campaign_ui.h")
    summary = {"rom_sha256": sha256(args.rom), "symbols_sha256": sha256(args.rom.with_suffix(".noi")),
        "planner_sha256": sha256(args.planner), "rom_source_revision": args.rom_source_revision,
        "test_checkout_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
        "test_checkout_files_sha256": {f: sha256(ROOT / f) for f in files},
        "clock": "always-double" if EXPECT_FAST else "loading-only", "integrated": integrated,
        "mode": "baseline-negative-control" if args.expect_baseline else "acceptance", "cases": {}}
    cases = ["route", "pages", "empty", "wormhole"] + (["network", "legacy"] if integrated else [])
    for kind in cases:
        summary["cases"][kind] = run_case(args, args.rom, kind, args.output / kind, args.expect_baseline)
        print("PASS quest navigator:", kind, flush=True)
    if args.baseline:
        summary["baseline_rom_sha256"] = sha256(args.baseline)
        summary["baseline_symbols_sha256"] = sha256(args.baseline.with_suffix(".noi"))
        summary["baseline_route"] = run_case(args, args.baseline, "route", args.output / "baseline-route", True)
    summary["result"] = "pass"
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PASS: baseline Right no-op, four ordinary presses or three with explicit save, preserved eligibility and passive game/SRAM"
          if args.expect_baseline else
          "PASS: one-press disclosed quest map, independent tracking, exact card/page return, real eligibility and passive game/SRAM",
          flush=True)


if __name__ == "__main__":
    main()
