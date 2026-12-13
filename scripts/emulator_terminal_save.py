#!/usr/bin/env python3
"""Native terminal write faults: explicit unsaved result, retry and discard.

Matching host planners create current-codec preterminal checkpoints. The only
fault is the existing st_save_verify hook dropping a new commit marker, as in
the autosave regression. Gameplay, ending selection and retries use controls;
all other hooks and symbol access are read-only.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (
    QUEST_SCENES, boot, check_story_heading, open_hub_option, press,
    quest_art_rows, screen_lines, title_state,
)
from emulator_interrupted_save import BANK, cartridge, newest, stride
from emulator_quest_offers_review import configure
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
SCALE = 1 if EXPECT_FAST else 2
SETTLE = 80 * SCALE
ENDINGS = {"retirement": (2, 1, "CAREER COMPLETE"),
           "moon": (4, 2, "MOON CLAIMED"),
           "defeat": (3, 0, "SHIP DESTROYED"),
           "moon-ng": (4, 2, "MOON CLAIMED")}


def enum_values(prefix, number):
    body = re.findall(r"enum\s*\{([^}]+)\};", (ROOT / "src/audio.h").read_text(), re.S)[number]
    return {name: i for i, name in enumerate(re.findall(r"\b" + prefix + r"[A-Z_]+\b", body))}


AUDIO = enum_values("ST_AUDIO_", 0)
MUSIC = enum_values("ST_MUSIC_", 1)
ENDING_CUES = {AUDIO["ST_AUDIO_" + name] for name in ("RETIRE", "MOON", "LOSS", "ACHIEVEMENT")}
ENDING_MUSIC = {MUSIC["ST_MUSIC_" + name] for name in ("VICTORY", "RETIREMENT", "DEFEAT")}
ACHIEVEMENTS = {name: int(number) for number, name in re.findall(
    r"ST_ACH\((\d+),\s*(\w+),", (ROOT / "src/achievement_catalog.def").read_text())}


def tap(p, key, settle=SETTLE):
    press(p, key, settle=settle)


def decoded(planner, raw):
    return json.loads(subprocess.check_output([str(planner), "--terminal-state"], input=raw[:BANK]))


def occupied(rows):
    return sum(bool(bytes.fromhex(row["name"])[0]) for row in rows)


def has_award(state, mask, name):
    number = ACHIEVEMENTS[name]
    return bool(bytes.fromhex(state[mask])[number // 8] & (1 << (number % 8)))


def without_ack(state):
    # Result banners may legitimately persist their acknowledged mask on
    # exit. That is not another completion, win, ranking or gameplay change.
    return {key: value for key, value in state.items() if key != "acknowledged"}


class Trace:
    def __init__(self, p, names, size, index, fault):
        self.p, self.names, self.size, self.index = p, names, size, index
        self.fault = fault
        self.allow_success = not fault
        self.calls = Counter()
        self.verifications = 0
        self.failed = 0
        self.forbidden = []
        self.audio = []
        watched = ("st_career_finish", "st_draw_career_ending", "st_draw_ending_art",
                   "st_console_result_rule", "st_homecoming", "st_fallout",
                   "st_moon_finale_begin", "st_ach_result_notice_gb")
        for name in watched:
            if name in names:
                p.hook_register(*names[name], self.called, name)
        p.hook_register(*names["st_save_verify"], self.verify, None)
        p.hook_register(*names["st_audio_play"], self.sound, None)
        p.hook_register(*names["st_audio_set_scene"], self.music, None)

    def called(self, name):
        self.calls[name] += 1
        if not self.allow_success and name != "st_career_finish":
            self.forbidden.append(name)

    def verify(self, _):
        self.verifications += 1
        if self.fault:
            self.failed += 1
            # This is the only memory write made by the regression. The
            # inactive record is fully written, but cannot publish itself.
            self.p.memory[0, 0xa000 + (1 - self.index) * self.size] = 0

    def argument(self):
        # GBDK's banked uint8 call places its argument above the six-byte
        # bank/return frame; verified against generated SDCC audio.asm.
        return self.p.memory[(self.p.register_file.SP + 6) & 0xffff]

    def sound(self, _):
        cue = self.argument()
        self.audio.append(cue)
        if not self.allow_success and cue in ENDING_CUES:
            self.forbidden.append(f"ending cue {cue}")

    def music(self, _):
        scene = self.argument()
        if not self.allow_success and scene in ENDING_MUSIC:
            self.forbidden.append(f"ending music {scene}")

    def unpublished(self):
        # Assertions stay outside Cython hook callbacks, which may swallow
        # Python exceptions. A transient success draw/cue is still a failure.
        assert not self.forbidden, ("uncommitted success presentation", self.forbidden)
        assert self.calls["st_career_finish"] == 1, self.calls


class Run:
    def __init__(self, local, planner, names, output, case, flow):
        self.local, self.planner, self.names = local, planner, names
        self.output, self.case, self.flow = output, case, flow
        self.p = boot(local)
        assert title_state(self.p) == "active", screen_lines(self.p)
        tap(self.p, "a", 1200)
        self.resume_page = self.value("page")
        self.resume_rows = screen_lines(self.p)
        if case == "retirement":
            open_hub_option(self.p, "CAREER")
            tap(self.p, "a")
            assert "CONFIRM RETIREMENT" in screen_lines(self.p), screen_lines(self.p)
        elif case.startswith("moon"):
            tap(self.p, "select")
            tap(self.p, "a")
            assert "YOUR MOON" in screen_lines(self.p), screen_lines(self.p)
            check_story_heading(self.p, quest_art_rows(QUEST_SCENES["YOUR MOON"]), "YOUR MOON")
            assert screen_lines(self.p)[17] == "A: Accept B: Back", screen_lines(self.p)
        else:
            assert self.resume_page == 14 and any("ATTACK" in row for row in self.resume_rows), self.resume_rows
        self.before = cartridge(self.p)
        self.state = decoded(planner, self.before)
        assert self.state["status"] == 1 and self.state["ending"] == 0, self.state
        self.size = stride(self.before[:BANK])
        self.index, self.seq = newest(self.before[:BANK], self.size)
        self.good = slice(self.index * self.size, (self.index + 1) * self.size)
        self.trace = Trace(self.p, names, self.size, self.index, flow != "reference")

    def value(self, field):
        address = self.names["st_main_" + field][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def capture(self, suffix):
        self.p.screen.image.save(self.output / f"{self.case}-{self.flow}-{suffix}.png")

    def preserved_checkpoint(self):
        raw = cartridge(self.p)
        assert raw[self.good] == self.before[self.good], "committed checkpoint was overwritten"
        assert newest(raw[:BANK], self.size) == (self.index, self.seq), "failed result became newest valid"
        assert raw[BANK:] == self.before[BANK:], "another family bank changed"
        assert decoded(self.planner, raw) == self.state, "uncommitted metadata leaked into decoded checkpoint"
        self.trace.unpublished()
        assert self.value("final_frames") == 0, "uncommitted ending started an interlude"
        assert_speed(self.p)

    def unsaved(self, discard=False):
        rows = screen_lines(self.p)
        heading = "DISCARD RESULT?" if discard else "RESULT NOT SAVED"
        assert rows[3] == heading, (self.case, self.flow, "missing explicit unsaved decision", rows)
        assert rows[17] == ("A: Discard B: Back" if discard else "A: Retry B: Leave"), rows
        assert "CAREER COMPLETE" not in rows and "SHIP DESTROYED" not in rows and "MOON CLAIMED" not in rows, rows
        assert self.value("page") == (55 if discard else 54)
        self.preserved_checkpoint()

    def final(self):
        rows = screen_lines(self.p)
        assert ENDINGS[self.case][2] in rows and rows[17] == "A: Rankings B: Title", rows
        assert self.value("page") == 15 and self.value("final_frames") == 0
        assert self.trace.calls["st_career_finish"] == 1, "retry finished the same career again"
        now = decoded(self.planner, cartridge(self.p))
        assert now["status"] == 2 and now["ending"] == ENDINGS[self.case][0], now
        assert now["completed"] == self.state["completed"] + 1, now
        moon = self.case.startswith("moon")
        assert now["moon_wins"] == self.state["moon_wins"] + moon, now
        assert now["legacy"] == self.state["legacy"] + (self.case != "retirement"), now
        wins = list(self.state["wins_by_level"])
        wins[now["difficulty"]] += moon
        assert now["wins_by_level"] == wins, now
        assert now["endings"] == self.state["endings"] | (1 << ENDINGS[self.case][1]), now
        assert now["lifetime"] == self.state["lifetime"], "terminal retry changed voyage/ship/trade totals"
        if self.case == "moon-ng":
            assert now["scores"] == self.state["scores"], "NG+ result displaced a Classic score"
            assert occupied(now["ng_scores"]) == occupied(self.state["ng_scores"]) + 1, now
        else:
            assert occupied(now["scores"]) == occupied(self.state["scores"]) + 1, now
            if "ng_scores" in now:
                assert now["ng_scores"] == self.state["ng_scores"], "Classic result entered NG+ rankings"
        if moon and "profile" in now:
            # These fixtures win Normal in the starting Gnat, in zero days,
            # without destroying a ship. Assert the eligible awards directly,
            # not only parity with a same-ROM no-fault control.
            assert not has_award(self.state, "profile", "MOON_NORMAL"), self.state
            for award in ("FIRST_MOON", "MOON_NORMAL", "PEACEFUL", "QUICK_MOON", "LOW_COST_MOON"):
                assert has_award(now, "profile", award) and has_award(now, "career", award), (award, now)
                if not has_award(self.state, "profile", award):
                    assert has_award(now, "new_awards", award), (award, "new lifetime award missing")
        # The label must come from this new committed record, rather than
        # the previous checkpoint's cached announcement.
        best_labels = ("FIRST SCORE", "NEW BEST SCORE", "TIED BEST SCORE")
        if self.case == "defeat":
            # Defeat is ranked and archived but intentionally does not
            # update the retirement/moon personal-best tables.
            assert now["best"] == 0 and not any(label in rows[15] for label in best_labels), rows
        else:
            assert now["best"] in (1, 2, 3), now
            assert best_labels[now["best"] - 1] in rows[15], rows
        raw = cartridge(self.p)
        assert raw[BANK:] == self.before[BANK:]
        assert self.trace.calls["st_draw_career_ending"] > 0
        cue = AUDIO["ST_AUDIO_" + ("MOON" if moon else "RETIRE" if self.case == "retirement" else "LOSS")]
        assert self.trace.audio.count(cue) == 1, ("terminal cue not exactly once", cue, self.trace.audio)
        assert_speed(self.p)
        return now

    def cold_resume(self, raw, terminal):
        self.p.stop()
        assert self.local.with_suffix(".gbc.ram").read_bytes() == raw
        self.p = boot(self.local)
        assert title_state(self.p) == ("result" if terminal else "active"), screen_lines(self.p)
        tap(self.p, "a", 1200)
        if terminal:
            assert ENDINGS[self.case][2] in screen_lines(self.p), screen_lines(self.p)
            assert self.value("final_frames") == 0
        else:
            assert self.value("page") == self.resume_page
            assert screen_lines(self.p) == self.resume_rows, screen_lines(self.p)
        self.p.tick(480, render=False)
        assert cartridge(self.p) == raw, "cold resume changed the selected or another family bank"
        assert_speed(self.p)


def back_chord(run, discard):
    p = run.p
    writes = run.trace.verifications
    p.button_press("a"); p.button_press("b")
    p.tick(SETTLE)
    run.unsaved(discard)
    p.button_release("b")
    p.tick(SETTLE)
    run.unsaved(discard)  # A is still held; it must not retry or discard.
    p.button_release("a")
    p.tick(SETTLE)
    run.unsaved(discard)
    assert run.trace.verifications == writes, "Back chord replayed A"


def exercise(run, expected):
    p = run.p
    tap(p, "a", 1600)
    if run.flow == "reference":
        state = run.final()
        assert run.trace.verifications == 1
        run.capture("committed")
        return state

    run.unsaved()
    assert run.trace.failed == 1, "initial terminal action attempted more than one write"
    run.capture("unsaved")
    for retry in range(2):
        tap(p, "a")
        run.unsaved()
        assert run.trace.failed == retry + 2
    # The neutral page and its confirmation cannot escape by a title/setup
    # shortcut, and no deferred automatic retry is allowed.
    for key in ("start", "select", "up", "right"):
        tap(p, key)
        run.unsaved()
    p.tick(480, render=False)
    run.unsaved()
    assert run.trace.failed == 3
    back_chord(run, True)
    run.capture("discard-confirmation")
    for key in ("start", "select"):
        tap(p, key)
        run.unsaved(True)
    back_chord(run, False)

    if run.flow == "discard":
        tap(p, "b")
        run.unsaved(True)
        failed = cartridge(p)
        tap(p, "a")
        assert title_state(p) == "active", screen_lines(p)
        p.tick(480, render=False)
        run.preserved_checkpoint()
        assert run.trace.verifications == 3, "discard wrote a terminal record"
        assert cartridge(p) == failed, "discard changed SRAM"
        run.capture("title")
        run.cold_resume(failed, False)
        return run.state

    run.trace.fault = False
    run.trace.allow_success = True
    tap(p, "a", 1600)
    state = run.final()
    assert state == expected, ("retried terminal differs from the no-fault control", state, expected)
    raw = cartridge(p)
    assert newest(raw[:BANK], run.size) == (1 - run.index, run.seq + 1)
    assert raw[run.good] == run.before[run.good], "successful retry overwrote the prior checkpoint"
    assert run.trace.verifications == 4, "successful retry did not publish exactly one result"
    run.capture("committed")
    # Acknowledging integrated banners may save once on exit. Rankings,
    # progress, best, gameplay and all other banks must remain identical.
    tap(p, "a")
    assert "CAREER RANKINGS" in screen_lines(p), screen_lines(p)
    tap(p, "b")
    assert title_state(p) == "result", screen_lines(p)
    stable = cartridge(p)
    assert without_ack(decoded(run.planner, stable)) == without_ack(state)
    assert stable[BANK:] == run.before[BANK:]
    run.cold_resume(stable, True)
    assert without_ack(decoded(run.planner, cartridge(run.p))) == without_ack(state)
    return state


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--case", choices=tuple(ENDINGS), help="isolate a baseline negative control")
    args = parser.parse_args()
    # These are production cartridges with medium story headings and all
    # ten quest-art batches. Declare that presentation contract explicitly,
    # as the production quest/finale suites do; direct CI calls do not
    # inherit Makefile's QUEST_TEST_ENV. Decoding still checks actual maps,
    # attributes and glyph patterns, including the moon heading above.
    configure(10, True)
    args.rom, args.planner = args.rom.resolve(), args.planner.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    names = symbols(args.rom.with_suffix(".noi"))
    integrated = "st_ach_result_notice_gb" in names
    cases = (args.case,) if args.case else tuple(ENDINGS)[:4 if integrated else 3]
    results = []
    for case in cases:
        assert integrated or case != "moon-ng", "bonus fixture requires the integrated cartridge"
        fixture = subprocess.check_output([str(args.planner), "--terminal-" + case])
        assert len(fixture) == 4 * BANK
        expected = None
        for flow in ("reference", "retry", "discard"):
            with TemporaryDirectory(prefix="starport-terminal-save-") as temp:
                local = Path(temp) / "terminal.gbc"
                shutil.copyfile(args.rom, local)
                local.with_suffix(".gbc.ram").write_bytes(fixture)
                run = Run(local, args.planner, names, args.output, case, flow)
                try:
                    state = exercise(run, expected)
                    if flow == "reference":
                        expected = state
                    else:
                        results.append({"case": case, "flow": flow, "failed_writes": run.trace.failed,
                                        "finish_calls": run.trace.calls["st_career_finish"], "state": state})
                    print(f"PASS: {case} {flow}, one finish and current-codec state verified", flush=True)
                except Exception:
                    run.capture("failure")
                    (args.output / f"{case}-{flow}-failure.txt").write_text("\n".join(screen_lines(run.p)) + "\n")
                    raise
                finally:
                    run.p.stop(save=False)
    (args.output / "summary.json").write_text(json.dumps({
        "rom": str(args.rom), "double_speed": EXPECT_FAST, "integrated": integrated,
        "terminal_cases": len(cases), "fault_routes": len(results), "results": results,
    }, indent=2) + "\n")
    print(f"PASS: {len(cases)} genuine terminal paths, {len(results)} fault/retry/discard routes, "
          "committed-only presentation, exact-once accounting and cold resume", flush=True)


if __name__ == "__main__":
    main()
