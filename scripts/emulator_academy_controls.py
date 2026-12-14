#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Read and play the optional Academy with actual production-ROM controls.

The independent copy oracle checks every 18-cell lesson line, native glyph,
frame, footer and the Controls page. Existing drill controls cover every
practice stage, real cadence and cancellations. Whole STGame/RNG and all four
SRAM banks remain unchanged, except the explicitly expected integrated Flight
School token. Fixtures use the matching current codec, never live RAM edits.
"""
import argparse
from contextlib import contextmanager
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (boot, press, screen_lines, open_title_menu,
                                 title_state, read_console_span, graphical_footer,
                                 font_preview_data, glyph_address)
from emulator_flight_practice import (attrs, check_guide_art,
                                     check_action_footer, check as play_drill)
from emulator_interrupted_save import cartridge, select_bank, BANK
from emulator_menu_clear_latency import planes, pixels
from emulator_quest_offers_review import configure
from emulator_service_test import check_tips
from profile_startup import symbols


# Gameplay wording is an explicit review oracle, not scraped from the C file.
LESSONS = (
    ("Port B: Navigator", "Pick in fuel range", "A: Route review",
     "Read govt & risks.", "Select: open", "Average Prices.",
     "* local Buy below", "target's average.", "Only an estimate;",
     "no arrival quote.", "B: Route; B: Map.", "Port Left: Market"),
    ("Buy legal cargo", "you can afford.", "Keep cash for fuel",
     "and voyage costs.", "A: Quantity, then", "A: Buy. B: Cancel",
     "A: Route on map;", "A again: Warp.", "Market Right: Sell",
     "Shipyard: Refuel", "Debt interest: 10%", "per ordinary warp."),
    ("Up/Down: Action", "A: One action", "Some actions ask",
     "A again; B cancels", "Select: Attack", "Requires a weapon.",
     "B: Pass or Retreat", "when shown.", "One hit may kill.",
     "Pass or Retreat is", "often safer.", "Retreat can fail."),
    ("Port Select, Up:", "Flight Options.", "Enable Auto combat",
     "Select/B repeat", "Attack/Retreat.", "Fast/Medium/Slow",
     ".25/.50/.75s/round", "Hold Right: Fast", "Release restores",
     "the chosen speed.", "New other key:", "Stop; no action."),
    ("Port: Tap Start", "to save.", "Landed: Hold Start",
     "2s: Save & Title", "Arrival saves too.", "Port edits save",
     "after 5s idle.", "Down: Practice", "pauses port saves.",
     "Unsaved space", "progress is lost", "at power-off."),
)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def text_row(p, row, text, x=0, width=20):
    """Check exact native cells, padding and thin glyphs, including final cell."""
    assert len(text) <= width, (row, x, width, text)
    expected = text.ljust(width)
    assert read_console_span(p, row, x, width) == expected, (
        row, expected, read_console_span(p, row, x, width), screen_lines(p))
    start = 0x9800 + 32 * row + x
    tiles = bytes(ord(c) - 32 for c in expected)
    assert bytes(p.memory[0, start:start + width]) == tiles
    assert all(not a & 8 for a in p.memory[1, start:start + width])
    body, _ = font_preview_data()
    for tile in set(tiles):
        address = glyph_address(p, tile)
        assert bytes(p.memory[0, address:address + 16]) == body[tile * 16:(tile + 1) * 16]


def display(p):
    return planes(p), pixels(p)


class Check:
    def __init__(self, args):
        self.rom, self.planner = args.rom.resolve(), args.planner.resolve()
        self.output, self.integrated = args.output, args.integrated
        self.output.mkdir(parents=True, exist_ok=True)
        self.names = symbols(self.rom.with_suffix(".noi"))
        self.address = self.names["st_main_game"][1]
        self.fixture = self.command("--ship-quote-clean")
        self.game_size = json.loads(self.command("--initial-state", self.fixture[:BANK]))["game_bytes"]
        assert len(self.fixture) == 4 * BANK
        assert 0xc000 <= self.address < self.address + self.game_size <= 0xd000
        self.results, self.timings = [], []
        self.scale = 1 if EXPECT_FAST else 2

    def command(self, arg, data=None):
        return subprocess.check_output([str(self.planner), arg], input=data)

    def game(self, p):
        return bytes(p.memory[self.address:self.address + self.game_size])

    @contextmanager
    def session(self, fixture):
        with TemporaryDirectory(prefix="starport-academy-") as temp:
            local = Path(temp) / "academy.gbc"
            shutil.copyfile(self.rom, local)
            local.with_suffix(".gbc.ram").write_bytes(fixture)
            p = boot(local)
            try:
                assert_speed(p)
                yield p
            finally:
                p.stop(save=False)

    def snap(self, p, name):
        p.tick(1, render=True)
        p.screen.image.save(self.output / f"{name}.png")

    def same(self, p, raw, game):
        assert cartridge(p) == raw, "Read-only Academy controls changed cartridge"
        assert self.game(p) == game, "Academy navigation changed live game/RNG"

    def controls(self, p):
        assert screen_lines(p)[0] == "FLIGHT CONTROLS"
        check_guide_art(p, 0)
        # The two-cell original button artwork owns columns 6 and 7.
        for row, key, action in ((2, "D-pad", "Move / Edit"),
                                 (3, None, "Open / Act"),
                                 (4, None, "Back/Cancel"),
                                 (5, "Start", "Port save"),
                                 (6, "Select", "See screen")):
            if key:
                text_row(p, row, key, width=6)
            text_row(p, row, action, x=8, width=12)
        assert p.memory[0, 0x9800 + 3 * 32] == 95
        assert p.memory[0, 0x9800 + 4 * 32] == 96
        for row, text in ((7, "Port Left: Market"), (8, "Port Right: Galaxy"),
                          (9, "Port B: Navigator"), (10, "Port Select: Report"),
                          (11, "Right: Lessons"), (12, "Start: Credits"),
                          (15, "A: Toggle motion"), (16, "Down: Practice")):
            text_row(p, row, text)

    def lesson(self, p, page):
        assert screen_lines(p)[0] == f"FLIGHT ACADEMY {page}/5"
        check_guide_art(p, page)
        text_row(p, 3, "Left/Right: Pages")
        for row, text in enumerate(LESSONS[page - 1], 4):
            text_row(p, row, text, x=1, width=18)
        assert attrs(p, 16) != bytes(20), "Lesson bottom frame was overwritten"

    def timed(self, p, key, expected, label):
        complete = None
        p.button_press(key)
        try:
            for frame in range(1, 41):
                p.tick(1)
                if frame == 2:
                    p.button_release(key)
                if complete is None and display(p) == expected:
                    complete = frame
                if complete is not None and frame >= 2:
                    break
            else:
                raise AssertionError((label, "Complete Academy display not reached", screen_lines(p)))
        finally:
            p.button_release(key)
        p.tick(24)
        assert display(p) == expected, (label, "Display changed after completion")
        assert complete <= 12, (label, "Menu response exceeded 12 frames", complete)
        self.timings.append({"transition": label, "key": key, "frames": complete})

    def browse(self):
        with self.session(bytes(4 * BANK)) as p:
            open_title_menu(p)
            text_row(p, 11, "RIGHT: HOW TO PLAY", x=1, width=18)
            self.snap(p, "title-how-to-play")
            press(p, "right")
            before, game = cartridge(p), self.game(p)
            self.controls(p)
            self.snap(p, "controls")
            controls = display(p)
            for key in ("left", "b"):
                press(p, "start")
                assert screen_lines(p)[0] == "CREDITS & LICENSE"
                check_action_footer(p, "B: Back", 3)
                press(p, key)
                self.controls(p)
                self.same(p, before, game)
            pages = []
            press(p, "right")
            for page in range(1, 6):
                self.lesson(p, page)
                self.snap(p, f"lesson-{page}")
                pages.append(display(p))
                press(p, "down")
                assert "TRAINING PORT A" in screen_lines(p)
                # Cancel from every entry preserves the exact originating page.
                press(p, "b")
                self.lesson(p, page)
                assert display(p) == pages[-1]
                self.same(p, before, game)
                if page != 5:
                    press(p, "a")
            # Independently captured complete maps/pixels are the timing oracle.
            for page in range(4, 0, -1):
                self.timed(p, "left", pages[page - 1], f"lesson-{page + 1}-to-{page}")
            self.timed(p, "left", controls, "lesson-1-to-controls")
            self.timed(p, "right", pages[0], "controls-to-lesson-1")
            for page in range(2, 6):
                self.timed(p, "a", pages[page - 1], f"lesson-{page - 1}-to-{page}")
            press(p, "a")
            assert title_state(p) == "empty", "Guide added a mandatory continuation"
            for page in range(1, 6):
                press(p, "right")
                for _ in range(page):
                    press(p, "right")
                self.lesson(p, page)
                press(p, "b")
                assert title_state(p) == "empty"
                self.same(p, before, game)
            self.results.append({"case": "all-lessons-and-controls", "sram_sha256": sha(before),
                                 "game_sha256": sha(game), "lessons": 5})
            print(f"PASS: all lessons/Controls, exact native glyphs/frames, passive state; "
                  f"complete navigation max {max(t['frames'] for t in self.timings)}f")

    def live_route(self, p):
        """The guide's first A reviews; Select compares; both Back steps are passive."""
        before, game = cartridge(p), self.game(p)
        press(p, "b")  # Port -> Navigator.
        press(p, "a")  # Destination -> actual voyage review, not departure.
        assert graphical_footer(p) == "A: Warp B: Back", screen_lines(p)
        self.same(p, before, game)
        self.snap(p, "real-route-review")
        press(p, "select")
        assert "* Buy below average" in screen_lines(p)
        assert graphical_footer(p).endswith("B: Back")
        self.snap(p, "real-average-prices")
        self.same(p, before, game)
        press(p, "b")
        assert graphical_footer(p) == "A: Warp B: Back"
        press(p, "b")
        press(p, "b")
        self.same(p, before, game)

    def practice(self, name, fixture, slot=0, live=False, token=False):
        with self.session(fixture) as p:
            if slot:
                select_bank(p, 0, slot)
            if live:
                press(p, "a", settle=1200 * self.scale)
                self.live_route(p)
                for key in ("select", "up", "select"):
                    press(p, key)
                for row, text in ((1, "Up/Down: Pick"), (2, "Left/Right: Change"),
                                  (11, "Heavy: 25% max hull"), (12, "A hit can kill you."),
                                  (13, "Hold Right: Fast"), (14, "Release: Your speed"),
                                  (15, "New other key: Stop"), (16, "Select: Guide")):
                    text_row(p, row, text)
                self.snap(p, f"{name}-combat-options")
                press(p, "select")
                self.lesson(p, 4)
            else:
                open_title_menu(p)
                press(p, "right")
                self.controls(p)
            before, game = cartridge(p), self.game(p)
            expected = bytearray(before)
            if token:
                assert self.integrated and before[slot * BANK + BANK - 3] == 0
                expected[slot * BANK + BANK - 3] = 0xa5

            def capture(p, stage):
                rows = screen_lines(p)
                assert self.game(p) == game, (stage, "Practice changed live game/RNG")
                assert cartridge(p) == (bytes(expected) if rows[2] == "DRILL COMPLETE" else before), stage
                text_row(p, 1, "SIMULATED CAREER" if self.integrated else "SIMULATION - NO SAVE")
                if rows[2] == "SAFE AT PORT":
                    text_row(p, 11, "uses real storage." if self.integrated else "writes cartridge.")
                    # The final punctuation must not wrap onto the original save art.
                    assert attrs(p, 12)[0] & 8
                self.snap(p, f"{name}-{stage}")

            timing = play_drill(p, before, integrated=self.integrated,
                                token_slot=slot if token else None, capture=capture)
            self.same(p, bytes(expected), game)
            if live:
                for _ in range(4):
                    press(p, "b")
                self.same(p, bytes(expected), game)
            self.results.append({"case": name, "selected_slot": slot, "live": live,
                                 "before_sram_sha256": sha(before), "after_sram_sha256": sha(expected),
                                 "changed_bytes": [i for i, (a, b) in enumerate(zip(before, expected)) if a != b],
                                 "game_sha256": sha(game), **timing})
            print(f"PASS: {name}, whole game/RNG unchanged, "
                  f"{len(self.results[-1]['changed_bytes'])} permitted SRAM byte changes")

    def run(self):
        self.browse()
        if self.integrated:
            training = self.command("--training-fixture")
            self.practice("empty-slot", training, slot=2, token=True)
            self.practice("live-career", training, slot=1, live=True, token=True)
            self.practice("durable-replay", self.command("--training-durable-fixture"),
                          slot=1, live=True)
        else:
            self.practice("title-careers", self.fixture)
            self.practice("live-career", self.fixture, live=True)
            check_tips(self.rom, self.planner, output=self.output / "service-tips")
        result = {"rom_sha256": sha(self.rom.read_bytes()), "integrated": self.integrated,
                  "clock": "double" if EXPECT_FAST else "loading-only", "cases": self.results,
                  "transitions": self.timings, "complete_display_budget_frames": 12}
        (self.output / "results.json").write_text(json.dumps(result, indent=2) + "\n")
        print(f"PASS: {len(self.results)} Academy sessions, all 5 lessons, every practice stage; "
              f"{len(self.timings)} complete transitions, max {max(t['frames'] for t in self.timings)}f; "
              "whole game/RNG and exact SRAM permissions preserved")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--integrated", action="store_true")
    args = parser.parse_args()
    configure(10, True)
    Check(args).run()


if __name__ == "__main__":
    main()
