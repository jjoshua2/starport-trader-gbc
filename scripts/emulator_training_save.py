#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Reject the real Flight School token store, then exercise native recovery.

The only fault writes zero to the MBC5 RAM-enable register at the exported
instruction boundary immediately before the token store. The mapper rejects
that store; no token, return register, live game or CRC record is overwritten.
All drill, retry, cancel, browser and later career-save actions use controls.
Other hooks only observe calls, arguments and achievement cues. PCM/audio
rendering and physical cartridge power failures are outside this regression.
"""
from emulator_wram import game_bytes
import argparse
from collections import Counter
import json
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory

from achievement_screen import achievement_active, achievement_rows
from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (
    boot, open_title_menu, press, screen_lines, title_state,
)
from emulator_flight_practice import attrs, check_action_footer, check_panel
from emulator_interrupted_save import BANK, cartridge, select_bank
from emulator_quest_offers_review import configure
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
SCALE = 1 if EXPECT_FAST else 2
SETTLE = 90 * SCALE
TOKEN = 0xA5
FLIGHT = 1
AUDIO_NAMES = re.findall(r"\bST_AUDIO_[A-Z_]+\b", re.findall(
    r"enum\s*\{([^}]+)\};", (ROOT / "src/audio.h").read_text(), re.S)[0])
ACHIEVEMENT_CUE = AUDIO_NAMES.index("ST_AUDIO_ACHIEVEMENT")


def tap(p, key, settle=SETTLE):
    press(p, key, settle=settle)


def expect(p, *labels):
    rows = achievement_rows(p) if achievement_active(p) else screen_lines(p)
    for label in labels:
        assert label in rows, (label, rows)


def decode(planner, raw, slot):
    return json.loads(subprocess.check_output(
        [str(planner), "--training-state"], input=raw[slot * BANK:(slot + 1) * BANK]))


def has_flight(record):
    return bool(record["status"] and int(record["state"]["profile"][:2], 16) & FLIGHT)


def earned_count(record):
    return sum(byte.bit_count() for byte in bytes.fromhex(record["state"]["profile"])) if record["status"] else 0


def without_flight(record):
    result = json.loads(json.dumps(record))
    # Training is profile-only. Career evidence, game hash, rankings,
    # completed counts, budgets, accounting and every other bit must match.
    for mask in ("profile", "new_awards", "acknowledged"):
        value = bytearray.fromhex(result["state"][mask])
        value[0] &= ~FLIGHT
        result["state"][mask] = value.hex()
    return result


def open_browser(p, count, live=False):
    if live:
        # Keep this navigation short so a separate hub toast cannot become
        # the transaction under test. The actual live-career view is used.
        for _ in range(6):
            if "> CAREER" in screen_lines(p):
                tap(p, "a")
                break
            tap(p, "down", 12 * SCALE)
        else:
            raise AssertionError(("missing Career option", screen_lines(p)))
        expect(p, "Left: Achievements")
        tap(p, "left")
    else:
        open_title_menu(p)
        tap(p, "down")
        expect(p, "CAREER RANKINGS", "SEL: ACHIEVEMENTS")
        tap(p, "select")
    expect(p, "ACHIEVEMENTS", f"Earned: {count}/64")


def flight_detail(p, earned):
    tap(p, "a")
    tap(p, "a")
    expect(p, "Flight School", "EARNED" if earned else "NOT YET EARNED")


class Trace:
    def __init__(self, p, names):
        self.p = p
        self.reject = True
        self.calls = Counter()
        self.writes = self.rejected = 0
        self.audio = []
        self.applications = []
        self.errors = []
        self.hooks = []
        for name in ("st_practice_begin", "st_ach_live_training"):
            self.hook(names[name], self.called, name)
        self.hook(names["st_training_token_write"], self.token, None)
        self.hook(names["st_ach_training_complete"], self.apply, None)
        self.hook(names["st_audio_play"], self.sound, None)

    def hook(self, location, callback, context):
        def guarded(value):
            # Cython callbacks may swallow Python exceptions. Record every
            # error and assert it outside the callback instead.
            try:
                callback(value)
            except Exception as error:
                self.errors.append(repr(error))
        self.hooks.append(guarded)
        self.p.hook_register(*location, guarded, context)

    def called(self, name):
        self.calls[name] += 1

    def token(self, _):
        self.writes += 1
        if self.reject:
            self.rejected += 1
            self.p.memory[0x0000] = 0  # The regression's only memory write.

    def argument(self):
        # The banked GBDK ABI places the first argument above its six-byte
        # bank/return frame, as in the existing native audio regressions.
        return (self.p.register_file.SP + 6) & 0xFFFF

    def apply(self, _):
        at = self.argument()
        pointer = self.p.memory[at] | self.p.memory[(at + 1) & 0xFFFF] << 8
        self.applications.append((pointer, self.p.memory[pointer]))

    def sound(self, _):
        self.audio.append(self.p.memory[self.argument()])

    def clean(self):
        assert not self.errors, self.errors

    def cues(self):
        return self.audio.count(ACHIEVEMENT_CUE)


class Run:
    def __init__(self, local, planner, names, output, case, flow):
        self.local, self.planner, self.names, self.output = local, planner, names, output
        self.case, self.flow = case, flow
        self.slot = 2 if case == "empty" else 1
        self.active = case != "empty"
        self.p = boot(local)
        select_bank(self.p, 0, self.slot)
        assert title_state(self.p) == ("active" if self.active else "empty")
        if self.active:
            tap(self.p, "a", 1200 * SCALE)
            for key in ("select", "up", "select", "select"):
                tap(self.p, key)
            self.guide = "FLIGHT ACADEMY 4/5"
        else:
            open_title_menu(self.p)
            tap(self.p, "right")
            self.guide = "FLIGHT CONTROLS"
        expect(self.p, self.guide)
        self.before = cartridge(self.p)
        self.before_state = decode(planner, self.before, self.slot)
        self.record = self.before_state["record"]
        self.count = earned_count(self.record)
        assert self.before_state["token"] == 0
        assert has_flight(self.record) == (case == "durable")
        self.game_before = self.game() if self.active else None
        self.trace = Trace(self.p, names)
        self.capture("guide")

    def game(self):
        address = self.names["st_main_game"][1]
        length = self.record["game_bytes"]
        return game_bytes(self.p, address, length)

    def capture(self, name, p=None):
        p = p or self.p
        p.tick(1, render=True)
        p.screen.image.save(self.output / f"{self.case}-{self.flow}-{name}.png")

    def unchanged(self):
        self.trace.clean()
        assert cartridge(self.p) == self.before, "Training changed one of the 32 KiB SRAM bytes"
        if self.active:
            assert self.game() == self.game_before, "Training changed the live captain/game/RNG"

    def failed(self, attempts):
        expect(self.p, "DRILL COMPLETE", "No career changed.", "Flight School award",
               "Not saved. Retry?", "Back opens guide.")
        assert "Achievement earned" not in screen_lines(self.p)
        assert attrs(self.p, 2) == bytes([3]) * 20
        assert attrs(self.p, 11) == attrs(self.p, 12) == bytes([4]) * 20
        check_action_footer(self.p, "A: Retry B: Back")
        check_panel(self.p, 3)
        assert self.trace.calls["st_ach_live_training"] == self.trace.writes == self.trace.rejected == attempts
        assert self.trace.calls["st_practice_begin"] == 1, "Retry replayed a drill"
        assert not self.trace.applications, "Rejected token reached the achievement flag mutator"
        assert self.trace.cues() == 0, self.trace.audio
        self.unchanged()
        assert_speed(self.p)

    def drill(self):
        expect(self.p, self.guide)
        tap(self.p, "down")
        expect(self.p, "TRAINING PORT A")
        seen = {screen_lines(self.p)[0]}
        # Real trade, travel, service, equipment, combat and simulated save.
        # Retreat is a legitimate choice in the combat lesson.
        for key in ("a", "a", "a", "a", "a", "a", "a", "right",
                    "a", "a", "a", "a", "a", "a", "b", "start"):
            tap(self.p, key)
            seen.add(screen_lines(self.p)[0])
        assert {f"FLIGHT DRILL {n}/6" for n in range(1, 7)} <= seen, seen
        expect(self.p, "DRILL COMPLETE", "No career changed.")
        assert_speed(self.p)

    def retry_guards(self):
        self.failed(1)
        self.capture("failed")
        # Held START does not retry. A new A edge with START held retries
        # once; holding A across redraw and releasing START cannot repeat it.
        self.p.button_press("start")
        self.p.tick(SETTLE)
        self.failed(1)
        self.p.button_press("a")
        self.p.tick(3 * SETTLE)
        self.failed(2)
        self.p.button_release("start")
        self.p.tick(2 * SETTLE)
        self.failed(2)
        self.p.button_release("a")
        self.p.tick(SETTLE)
        tap(self.p, "a")
        self.failed(3)
        for key in ("up", "down", "left", "right", "select", "start"):
            tap(self.p, key)
        self.failed(3)
        self.capture("repeated-failure")

    def leave_guide(self):
        expect(self.p, self.guide)
        for _ in range(4 if self.active else 1):
            tap(self.p, "b", 12 * SCALE)
        if self.active:
            expect(self.p, "SELECT: PORT INFO")
        else:
            assert title_state(self.p) == "empty", screen_lines(self.p)

    def cold(self, raw, earned, name, active=None):
        self.output.joinpath(f"{self.case}-{self.flow}-{name}.ram").write_bytes(raw)
        with TemporaryDirectory(prefix="starport-training-cold-") as temp:
            local = Path(temp) / "cold.gbc"
            shutil.copyfile(self.local, local)
            local.with_suffix(".gbc.ram").write_bytes(raw)
            p = boot(local)
            try:
                assert title_state(p) == ("active" if (self.active if active is None else active) else "empty")
                count = self.count + (int(earned) - int(has_flight(self.record)))
                open_browser(p, count)
                flight_detail(p, earned)
                self.capture(name + "-cold", p)
                assert cartridge(p) == raw, "Cold browsing changed SRAM"
                assert_speed(p)
            finally:
                p.stop(save=False)

    def inspect_live(self, earned):
        count = self.count + (int(earned) - int(has_flight(self.record)))
        open_browser(self.p, count, live=self.active)
        flight_detail(self.p, earned)
        self.capture("live-earned" if earned else "live-locked")
        for _ in range(3):
            tap(self.p, "b")
        if self.active:
            expect(self.p, "COMMANDER CAREER")
            tap(self.p, "b", 12 * SCALE)
        else:
            expect(self.p, "CAREER RANKINGS")
            tap(self.p, "b")

    def cancel(self):
        if self.flow == "chord":
            self.p.button_press("b")
            self.p.button_press("a")
            self.p.tick(SETTLE)
            expect(self.p, self.guide)
            self.p.button_release("b")
            self.p.tick(3 * SETTLE)
            expect(self.p, self.guide)
            self.p.button_release("a")
            self.p.tick(SETTLE)
        else:
            tap(self.p, "b")
        expect(self.p, self.guide)
        assert self.trace.calls["st_ach_live_training"] == 3
        assert self.trace.calls["st_practice_begin"] == 1
        self.unchanged()
        self.capture("back-to-guide")
        self.leave_guide()
        self.inspect_live(False)
        self.unchanged()
        assert not self.trace.applications and self.trace.cues() == 0
        self.cold(self.before, False, "cancelled")

    def publish(self):
        self.trace.reject = False
        # The successful redraw must consume the same held A gesture too;
        # reaching success cannot immediately activate the new Done action.
        self.p.button_press("a")
        self.p.tick(3 * SETTLE)
        expect(self.p, "DRILL COMPLETE", "* FLIGHT SCHOOL! *", "Achievement earned")
        check_action_footer(self.p, "A: Done B: Back")
        self.capture("saved")
        self.trace.clean()
        assert self.trace.calls["st_ach_live_training"] == 4
        assert self.trace.calls["st_practice_begin"] == 1
        assert self.trace.writes == 4 and self.trace.rejected == 3
        assert self.trace.cues() == 1, self.trace.audio
        self.p.button_release("a")
        self.p.tick(SETTLE)
        expect(self.p, "DRILL COMPLETE", "Achievement earned")
        assert self.trace.calls["st_ach_live_training"] == 4 and self.trace.cues() == 1
        published = cartridge(self.p)
        changed = [i for i, (old, new) in enumerate(zip(self.before, published)) if old != new]
        assert changed == [self.slot * BANK + BANK - 3], changed
        assert published[changed[0]] == TOKEN
        state = decode(self.planner, published, self.slot)
        assert state["record"] == self.record, "Token publication changed the CRC career"
        assert not has_flight(state["record"]), "Raw codec accidentally overlays token"
        if self.active:
            assert self.trace.applications and self.game() == self.game_before
        self.cold(published, True, "token")
        tap(self.p, "a")
        self.drill()
        expect(self.p, "Replay any time.")
        assert "Achievement earned" not in screen_lines(self.p)
        check_action_footer(self.p, "A: Done B: Back")
        assert self.trace.calls["st_practice_begin"] == 2
        assert self.trace.calls["st_ach_live_training"] == 5
        assert self.trace.writes == 4 and self.trace.cues() == 1
        assert cartridge(self.p) == published, "Completed replay was not idempotent"
        self.capture("silent-replay")
        tap(self.p, "b")
        self.leave_guide()
        self.inspect_live(True)
        assert cartridge(self.p) == published, "Browsing adopted the token without a career save"
        if self.active:
            tap(self.p, "start", 1200 * SCALE)
        else:
            # Real first career creation must adopt the previously earned
            # empty-slot token into its first verified CRC record.
            if "st_begin_commander" in self.names:
                tap(self.p, "start")
                expect(self.p, "NEW COMMANDER")
                tap(self.p, "a", 6000 * SCALE)
            else:
                tap(self.p, "start", 6000 * SCALE)
        after = cartridge(self.p)
        result = decode(self.planner, after, self.slot)
        assert result["token"] == TOKEN and has_flight(result["record"]), result
        assert result["record"]["status"] == 1
        assert after[:self.slot * BANK] == published[:self.slot * BANK]
        assert after[(self.slot + 1) * BANK:] == published[(self.slot + 1) * BANK:]
        if self.active:
            assert without_flight(result["record"]) == self.record, (self.record, result)
            assert self.game() == self.game_before
        else:
            saved = result["record"]["state"]
            assert saved["completed"] == saved["endings"] == saved["moon_wins"] == 0
            assert all(not bytes.fromhex(score["name"])[0] for score in saved["scores"])
            assert not int(saved["career"][:2], 16) & FLIGHT
        self.cold(after, True, "crc-adopted", active=True)
        return result

    def durable(self):
        self.drill()
        expect(self.p, "Replay any time.")
        assert "Not saved. Retry?" not in screen_lines(self.p)
        assert "Achievement earned" not in screen_lines(self.p)
        check_action_footer(self.p, "A: Done B: Back")
        assert self.trace.writes == self.trace.rejected == self.trace.cues() == 0
        self.unchanged()
        self.capture("crc-only-replay")
        tap(self.p, "a")
        expect(self.p, self.guide)
        self.unchanged()
        self.cold(self.before, True, "crc-only")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--case", choices=("empty", "active", "durable"))
    args = parser.parse_args()
    # Declare the shipping font and quest decoder contract here. CI and
    # direct invocations do not need inherited STORY_* environment values.
    configure(10, True)
    args.rom, args.planner = args.rom.resolve(), args.planner.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    names = symbols(args.rom.with_suffix(".noi"))
    assert "st_training_token_write" in names, "Matching integrated ROM/debug symbols required"
    bank, address = names["st_training_token_write"]
    offset = bank * 0x4000 + address - 0x4000
    # Verify the hook is immediately before the actual token store, not
    # after it or at a caller's success branch: LD HL,$BFFD; LD (HL),$A5.
    assert args.rom.read_bytes()[offset:offset + 5] == bytes.fromhex("21 fd bf 36 a5")
    results = []
    for case in ((args.case,) if args.case else ("empty", "active", "durable")):
        fixture = subprocess.check_output([str(args.planner),
            "--training-durable-fixture" if case == "durable" else "--training-fixture"])
        assert len(fixture) == 4 * BANK
        for flow in (("replay",) if case == "durable" else ("cancel", "chord", "retry")):
            with TemporaryDirectory(prefix="starport-training-save-") as temp:
                local = Path(temp) / "training.gbc"
                shutil.copyfile(args.rom, local)
                local.with_suffix(".gbc.ram").write_bytes(fixture)
                run = Run(local, args.planner, names, args.output, case, flow)
                try:
                    if case == "durable":
                        run.durable()
                        state = run.before_state
                    else:
                        run.drill()
                        run.retry_guards()
                        if flow == "retry":
                            state = run.publish()
                        else:
                            run.cancel()
                            state = run.before_state
                    run.trace.clean()
                    results.append({"case": case, "flow": flow, "slot": run.slot + 1,
                        "rejected_writes": run.trace.rejected, "token_writes": run.trace.writes,
                        "drills": run.trace.calls["st_practice_begin"],
                        "training_calls": run.trace.calls["st_ach_live_training"], "state": state})
                    print(f"PASS: {case} {flow}, real token writes and full SRAM isolation verified", flush=True)
                except Exception:
                    run.capture("failure")
                    args.output.joinpath(f"{case}-{flow}-failure.txt").write_text(
                        "\n".join(screen_lines(run.p)) + "\n")
                    raise
                finally:
                    run.p.stop(save=False)
    args.output.joinpath("summary.json").write_text(json.dumps({
        "rom": str(args.rom), "double_speed": EXPECT_FAST, "results": results,
    }, indent=2) + "\n")
    print("PASS: mapper-rejected training writes, retry/cancel/held controls, cold award recovery, "
          "silent replay and later raw CRC adoption", flush=True)


if __name__ == "__main__":
    main()
