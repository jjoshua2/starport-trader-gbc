#!/usr/bin/env python3
"""Back wins setup/result shortcut chords, using real saves and controller input.

The shared fixture is encoded by the cartridge's matching production planner.
Read-only symbols inspect the unsaved setup draft and settled ending; no live
RAM or save records are patched. Every route also checks all four SRAM banks
after deferred-save time and a cold boot.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (
    boot, open_hub_option, open_title_menu, press, screen_lines, title_state,
)
from emulator_interrupted_save import BANK, cartridge
from profile_startup import symbols

SCALE = 1 if EXPECT_FAST else 2
SETTLE = 60 * SCALE
CASES = ("setup-skill", "setup-level", "result-start", "result-a")
MODES = ("B", "B+shortcut", "B+held-shortcut")


def tap(p, key):
    press(p, key, settle=SETTLE)


class Run:
    def __init__(self, local, names, output, label):
        self.local, self.names, self.output, self.label = local, names, output, label
        self.p = boot(local)

    def read(self, name, count=1):
        address = self.names["st_main_" + name][1]
        # Main state lives in fixed WRAM or WRAM bank 1 in every build.
        return bytes(self.p.memory[1, address + i] if address + i >= 0xd000
                     else self.p.memory[address + i] for i in range(count))

    def value(self, name):
        return self.read(name)[0]

    def capture(self, suffix):
        self.p.screen.image.save(self.output / f"{self.label}-{suffix}.png")

    def unchanged(self, expected, context):
        # A mistaken action may defer its save; wait beyond that deadline.
        self.p.tick(480, render=False)
        assert cartridge(self.p) == expected, (self.label, context, "SRAM changed")
        assert_speed(self.p)

    def title(self, state):
        assert self.value("page") == 0 and title_state(self.p) == state, (
            self.label, "Back did not reach the title", screen_lines(self.p))

    def cold_boot(self, expected, state):
        self.p.stop()
        assert self.local.with_suffix(".gbc.ram").read_bytes() == expected
        self.p = boot(self.local)
        self.title(state)
        self.unchanged(expected, "cold boot")


def cancel(run, other, mode, check_parent):
    p = run.p
    keys = ("b",) if mode == 0 else (other, "b")
    # Queue both edges before emulation advances: one physical chord.
    for key in keys:
        p.button_press(key)
    p.tick(SETTLE)
    check_parent()
    if mode == 2:
        p.button_release("b")
        p.tick(SETTLE)
        # Check while the secondary is still held, before any release can
        # hide a replay onto the parent or an accidental new-career route.
        check_parent()
        p.button_release(other)
    else:
        for key in keys:
            p.button_release(key)
    p.tick(SETTLE)
    check_parent()
    assert_speed(p)


def draft(run):
    fields = {"setup_skills": 4, "setup_name": 21,
              "setup_difficulty": 1, "setup_selection": 1}
    for name in ("setup_choice", "setup_scenario"):
        if "st_main_" + name in run.names:
            fields[name] = 1
    return {name: run.read(name, count) for name, count in fields.items()}


def check_setup(run, level):
    p = run.p
    run.title("active")
    open_title_menu(p, settle=SETTLE)
    title_menu = run.read("title_menu") if "st_main_title_menu" in run.names else None
    saved_status = run.read("saved_game_status")
    baseline = cartridge(p)
    tap(p, "select")
    assert screen_lines(p)[0] == "NEW COMMANDER", screen_lines(p)
    # Leave a real unfinished allocation, which must not create a career
    # or open replacement confirmation on either cancellation path.
    tap(p, "left")
    assert run.read("setup_skills", 4) == bytes((4, 5, 5, 5)), draft(run)
    remaining = ("Used: 19/20 Left: 1" if "st_draw_unused_points" in run.names else
                 "Left: 1" if "st_main_setup_choice" in run.names else "Spend 1 more point")
    assert remaining in screen_lines(p), screen_lines(p)
    if level:
        tap(p, "up")
    assert run.value("setup_selection") == (4 if level else 0)
    expected = draft(run)
    setup_rows = screen_lines(p)
    run.capture("draft")

    def same_draft():
        assert draft(run) == expected, (run.label, "unsaved setup draft changed", draft(run))

    def setup():
        assert run.value("page") == 13, screen_lines(p)
        assert screen_lines(p) == setup_rows, (run.label, "setup display changed", screen_lines(p))
        same_draft()

    def parent():
        run.title("active")
        if title_menu is not None:
            assert run.read("title_menu") == title_menu
        assert run.read("saved_game_status") == saved_status
        same_draft()

    # Preserve the standalone shortcut, including the integrated level
    # guide. Name-picker options intentionally reseed; accepted name does not.
    tap(p, "select")
    if level and "st_main_setup_choice" in run.names:
        assert run.value("page") == 52, screen_lines(p)
        assert "CLASSIC" in screen_lines(p), screen_lines(p)
    else:
        assert "CHOOSE CAPTAIN" in screen_lines(p), screen_lines(p)
    same_draft()
    tap(p, "b")
    setup()
    run.unchanged(baseline, "standalone setup shortcut")

    for mode, label in enumerate(MODES):
        cancel(run, "select", mode, parent)
        run.unchanged(baseline, label)
        parent()
        run.capture(f"back-{mode}")
        # Only a fresh Select after full release may reopen the draft.
        tap(p, "select")
        setup()
        print(f"PASS: {run.label} {label}, unchanged draft/title/SRAM", flush=True)
    tap(p, "b")
    parent()
    run.cold_boot(baseline, "active")
    press(run.p, "a", settle=1200)
    assert any(row.startswith("Credits: ") for row in screen_lines(run.p)), screen_lines(run.p)
    run.unchanged(baseline, "active career cold resume")
    return baseline


def check_result(run, other):
    p = run.p
    run.title("active")
    press(p, "a", settle=1200)
    open_hub_option(p, "CAREER")
    tap(p, "a")
    assert "CONFIRM RETIREMENT" in screen_lines(p), screen_lines(p)
    # Commit a real ending using the production path. This fixture already
    # acknowledges passive awards; retirement adds no new integrated award.
    press(p, "a", settle=1200)
    result_rows = screen_lines(p)
    assert "CAREER COMPLETE" in result_rows, result_rows
    assert result_rows[17] == "A: Rankings B: Title", result_rows
    assert run.value("final_frames") == 0, "ending animation has not settled"
    saved_status = run.read("saved_game_status")
    baseline = cartridge(p)
    run.unchanged(baseline, "settled retirement")
    run.capture("settled")

    def result():
        assert run.value("page") == 15 and run.value("final_frames") == 0
        assert screen_lines(run.p) == result_rows, (run.label, screen_lines(run.p))
        assert run.read("saved_game_status") == saved_status

    def parent():
        run.title("result")
        assert run.read("saved_game_status") == saved_status
        assert run.value("final_frames") == 0

    # A still opens rankings; Start still requests replacement. Both
    # return paths must preserve the settled ending and its saved result.
    tap(p, other)
    if other == "start":
        if "st_begin_commander" in run.names:
            assert "NEW COMMANDER" in screen_lines(p)
            tap(p, "a")
        assert "START A NEW CAREER" in screen_lines(p), screen_lines(p)
        tap(p, "b")
        if "st_begin_commander" in run.names:
            assert "NEW COMMANDER" in screen_lines(p)
            tap(p, "b")
    else:
        assert "CAREER RANKINGS" in screen_lines(p), screen_lines(p)
        tap(p, "b")
        parent()
        tap(p, "a")
    result()
    run.unchanged(baseline, "standalone result shortcut")

    for mode, label in enumerate(MODES):
        cancel(run, other, mode, parent)
        run.unchanged(baseline, label)
        parent()
        run.capture(f"back-{mode}")
        tap(p, "a")
        result()
        print(f"PASS: {run.label} {label}, settled result/title/SRAM unchanged", flush=True)
    tap(p, "b")
    parent()
    run.cold_boot(baseline, "result")
    tap(run.p, "a")
    result()
    run.unchanged(baseline, "settled result cold resume")
    return baseline


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--case", choices=CASES, help="isolate a baseline negative control")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    names = symbols(args.rom.with_suffix(".noi"))
    fixture = subprocess.check_output([str(args.planner.resolve()), "--ship-quote-clean"])
    assert len(fixture) == 4 * BANK, "planner must emit one complete 32 KiB cartridge"
    checks = []
    for label in (args.case,) if args.case else CASES:
        with TemporaryDirectory(prefix="starport-setup-result-back-") as temp:
            local = Path(temp) / "back.gbc"
            shutil.copyfile(args.rom, local)
            local.with_suffix(".gbc.ram").write_bytes(fixture)
            run = Run(local, names, args.output, label)
            try:
                baseline = (check_setup(run, label == "setup-level") if label.startswith("setup-")
                            else check_result(run, "start" if label == "result-start" else "a"))
                checks.append({"case": label, "modes": list(MODES), "cold_resume": True,
                               "sram_sha256": hashlib.sha256(baseline).hexdigest()})
            except Exception:
                run.capture("failure")
                (args.output / f"{label}-failure.txt").write_text("\n".join(screen_lines(run.p)) + "\n")
                raise
            finally:
                run.p.stop(save=False)
    (args.output / "summary.json").write_text(json.dumps({
        "rom": str(args.rom), "double_speed": EXPECT_FAST,
        "integrated": "st_main_setup_choice" in names, "checks": checks,
        "back_routes": 3 * len(checks),
    }, indent=2) + "\n")
    print(f"PASS: {3 * len(checks)} setup/results Back routes, standalone shortcuts, "
          "held-secondary suppression, all-bank SRAM and cold resume", flush=True)


if __name__ == "__main__":
    main()
