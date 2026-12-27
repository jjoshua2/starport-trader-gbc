#!/usr/bin/env python3
"""Exercise same-world quest identities on the actual integrated cartridge.

The current-codec host fixture makes a genuine Classic seed-97056 survey from
Vandor to Acamar using a prior captain's saved story and the real offer, paid
newspaper read, and acceptance APIs. Only the completed Monster reward and
purchased moon are prepared quest boundaries. Every subsequent selection,
save, voyage, and reward uses ordinary controller input. No live WRAM/SRAM
patches, substituted save headers, interrupted writes, or artificial flights.

Run once per supported integrated clock policy. --expect-bug is an explicit
negative control for the unfixed ROM: it requires duplicate TRACKED labels and
one A on the other Acamar card to clear the pin, then verifies the preserved
save, world-picker, voyage, and reward lifecycle on that same cartridge.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (QUEST_SCENES, boot, check_quest_offer, open_hub_option,
                                 press, screen_lines, title_state, quest_page_summary)
from emulator_encounter_actions import safe_handle, wait_encounter_or_hub, wait_hub
from emulator_interrupted_save import BANK, cartridge
from profile_startup import symbols

MONSTER, SURVEY, MOON, NONE = 7, 10, 1, 0
NO_WORLD = 120
SETTLE = 80
ROOT = Path(__file__).resolve().parents[1]


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def tap(p, key, settle=SETTLE):
    press(p, key, settle=settle)
    assert_speed(p)


def value(p, names, field):
    address = names["st_main_" + field][1]
    return p.memory[1, address] if address >= 0xd000 else p.memory[address]


def decode(planner, raw):
    assert len(raw) == 4 * BANK
    return json.loads(subprocess.check_output(
        [str(planner), "--quest-identity-state"], input=raw[:BANK]))


def capture(p, output, label, record):
    p.tick(1, render=True)
    path = output / (label + ".png")
    p.screen.image.save(path)
    record["captures"].append({"file": path.name, "sha256": sha256(path),
                               "screen": screen_lines(p)})


def open_log(p):
    wait_hub(p)
    tap(p, "select")
    tap(p, "right")
    assert screen_lines(p)[0] == "QUEST LOG", screen_lines(p)


def close_log(p):
    tap(p, "b")
    assert screen_lines(p)[0].startswith("PORT REPORT"), screen_lines(p)
    tap(p, "b")
    wait_hub(p)


def cards(report=False, completed=False):
    result = [(MOON, "Claim moon at Utopia", "Moon purchased")]
    if not completed:
        result.append((MONSTER, "Acamar: get reward", "Reward pending"))
    result.append((SURVEY, "File report" if report else "Legacy survey",
                   "Vandor" if report else "Acamar"))
    return result


def choose(p, names, selected, report=False, completed=False):
    index = [item[0] for item in cards(report, completed)].index(selected)
    for _ in range(4):
        cursor = value(p, names, "quest_cursor")
        if cursor == index:
            return
        tap(p, "down" if cursor < index else "up")
    raise AssertionError(("Cannot select quest", selected, screen_lines(p)))


def assert_log(p, names, pin, selected=MOON, report=False, completed=False, bug=False):
    rows = screen_lines(p)
    expected = cards(report, completed)
    assert rows[0] == "QUEST LOG", rows
    assert quest_page_summary(rows) == f"Page 1/1  {len(expected)} quests", rows
    assert rows[16] == "L:Legacy SEL: Track", rows
    assert rows[1].endswith("Nav:One" if pin else "Nav:All"), rows
    assert rows[1].startswith("Acamar" if report else "Vandor"), rows
    tracked = []
    for index, (identity, title, detail) in enumerate(expected):
        row = 3 + index * 3
        assert rows[row:row + 2] == [title, detail], (identity, rows)
        if rows[row + 2].endswith("TRACKED"):
            tracked.append(identity)
        if identity == MONSTER and report:
            assert rows[row + 2].startswith("HERE"), rows
    duplicate = bug and not report and pin in (MONSTER, SURVEY)
    assert tracked == ([MONSTER, SURVEY] if duplicate else [pin] if pin else []), (
        "TRACKED must identify the saved objective", pin, tracked, rows)
    untrack = selected == pin or (duplicate and selected in (MONSTER, SURVEY))
    assert rows[17] == ("A: Untrack B: Back" if untrack else "A: Track B: Back"), rows
    cursor = [item[0] for item in expected].index(selected)
    assert value(p, names, "quest_cursor") == cursor
    # Observe only named controller state, never guessed game-struct offsets.
    if "st_main_quest_id" in names:
        assert value(p, names, "quest_id") == selected
    tracked_world = value(p, names, "tracked_world")
    assert (tracked_world < NO_WORLD) if pin else (tracked_world == NO_WORLD)
    assert_speed(p)
    return rows


def assert_state(state, pin, report=False, completed=False):
    assert state["pin_id"] == pin, state
    assert state["pinned_world"] == (
        "Vandor" if pin == SURVEY and report else "Acamar" if pin else None), state
    assert state["current"] == ("Acamar" if report else "Vandor"), state
    assert state["days"] == int(report), state
    assert state["monster_status"] == (3 if completed else 2), state
    assert state["monster_hull"] == 0 and state["moon"] == 1, state
    assert state["survey"] == {
        "phase": 3 if report else 2, "read": 1, "origin": "Vandor", "target": "Acamar",
        "paid": 0, "captain": "MIRA VOSS"}, state
    targets = ["Utopia"]
    if not completed:
        targets.append("Acamar")
    if report:
        targets.append("Vandor")
    elif completed:
        targets.append("Acamar")
    assert state["targets"] == targets, state


def checkpoint(p, planner, original, record, label, pin, report=False, completed=False):
    """Ordinary START at a landed port, followed by production-codec decoding."""
    close_log(p)
    tap(p, "start", settle=1200)
    raw = cartridge(p)
    assert raw[BANK:] == original[BANK:], (label, "another career changed")
    state = decode(planner, raw)
    assert_state(state, pin, report, completed)
    record["checkpoints"].append({"label": label, "cartridge_sha256": hashlib.sha256(raw).hexdigest(),
                                  "state": state})
    return raw


def cold_resume(p, local, raw):
    p.stop(save=False)
    local.with_suffix(".gbc.ram").write_bytes(raw)
    p = boot(local)
    try:
        assert title_state(p) == "active", screen_lines(p)
        tap(p, "a", settle=1200)
        wait_hub(p)
        assert cartridge(p) == raw, "Reading the saved career changed SRAM"
        open_log(p)
        return p
    except BaseException:
        p.stop(save=False)
        raise


def picker(p, names, pin, worlds, original, report=False, completed=False, bug=False):
    """The destination picker stays deduplicated and keeps a same-world ID."""
    before = cartridge(p)
    tap(p, "select")
    rows = screen_lines(p)
    assert rows[0] == "TRACK DESTINATION" and "KNOWN OBJECTIVES" in rows, rows
    # The objective panel stops at row 10 for this short list; the existing
    # decorative chart below it is not console text. Row contents plus a full
    # cursor wrap prove that no duplicate or hidden third destination appears.
    listed = [row.removeprefix("> ").rstrip(" *").strip()
              for row in rows[5:5 + len(worlds)]]
    assert listed == worlds, ("Destination picker must deduplicate worlds", listed, rows)
    assert not any(rows[5 + len(worlds):10]), rows
    assert value(p, names, "track_cursor") == 0
    for _ in worlds:
        tap(p, "down")
    assert value(p, names, "track_cursor") == 0
    target = "Vandor" if pin == SURVEY and report else "Acamar"
    for _ in range(worlds.index(target)):
        tap(p, "down")
    tap(p, "a")
    # Reentry redraws the cards with the existing quest cursor. Only the world
    # picker decides a destination; reselecting it must not replace ID 10 by 7.
    selected = cards(report, completed)[value(p, names, "quest_cursor")][0]
    assert_log(p, names, pin, selected, report, completed, bug)
    assert cartridge(p) == before, "Destination browsing wrote SRAM"
    assert cartridge(p)[BANK:] == original[BANK:]


def passive_browse(p, names, pin, original, bug=False):
    before = cartridge(p)
    for identity in (MOON, MONSTER, SURVEY, MONSTER, MOON):
        choose(p, names, identity)
        assert_log(p, names, pin, identity, bug=bug)
    tap(p, "left")
    rows = screen_lines(p)
    assert "LEGACY DISPATCH" in rows and "SURVEY IN PROGRESS" in rows, rows
    tap(p, "b")
    assert_log(p, names, pin, bug=bug)
    tap(p, "select")
    tap(p, "b")
    assert_log(p, names, pin, bug=bug)
    assert cartridge(p) == before, "Passive quest/dispatch/picker browsing wrote SRAM"
    assert cartridge(p)[BANK:] == original[BANK:]


def fly_to_acamar(p):
    close_log(p)
    open_hub_option(p, "GALAXY MAP")
    tap(p, "right")
    assert screen_lines(p)[14] == "Acamar", screen_lines(p)
    tap(p, "a")
    rows = screen_lines(p)
    assert "Target: Acamar" in rows and "KNOWN QUEST TARGET" in rows, rows
    tap(p, "a", settle=100)
    for _ in range(40):
        if "MONSTER DEFEATED" in screen_lines(p):
            assert "Reward: 15000 cr" in screen_lines(p)
            assert screen_lines(p)[17] == "A: Accept B: Back"
            tap(p, "b")  # Leave the reward available for the report path below.
        kind, detail = wait_encounter_or_hub(p)
        if kind == "hub":
            p.tick(1200)
            assert screen_lines(p)[1] == "Acamar", screen_lines(p)
            assert_speed(p)
            return
        assert kind == "encounter", screen_lines(p)
        safe_handle(p, detail)
    raise AssertionError("The generated Vandor to Acamar voyage did not finish")


def run_case(args, pin, names):
    fixture = "monster" if pin == MONSTER else "survey"
    output = args.output / fixture
    output.mkdir(parents=True, exist_ok=True)
    original = subprocess.check_output([str(args.planner), "--quest-identity-" + fixture])
    assert len(original) == 4 * BANK
    state = decode(args.planner, original)
    assert_state(state, pin)
    record = {"starting_pin": pin, "fixture_sha256": hashlib.sha256(original).hexdigest(),
              "fixture_state": state, "checkpoints": [], "captures": []}
    with TemporaryDirectory(prefix="starport-quest-identity-") as tmp:
        local = Path(tmp) / "identity.gbc"
        shutil.copyfile(args.rom, local)
        local.with_suffix(".gbc.ram").write_bytes(original)
        p = boot(local)
        try:
            assert title_state(p) == "active", screen_lines(p)
            tap(p, "a", settle=1200)
            assert cartridge(p) == original, "Fixture resume wrote SRAM"
            open_log(p)
            choose(p, names, pin)
            assert_log(p, names, pin, pin, bug=args.expect_bug)
            capture(p, output, "initial", record)
            other = SURVEY if pin == MONSTER else MONSTER
            choose(p, names, other)
            assert_log(p, names, pin, other, bug=args.expect_bug)
            capture(p, output, "other-card-before-a", record)
            tap(p, "a")  # Exactly one A must switch between the same-world IDs.
            switched = NONE if args.expect_bug else other
            assert_log(p, names, switched, other, bug=args.expect_bug)
            capture(p, output, "other-card-after-one-a", record)
            assert cartridge(p) == original, "Quest navigation unexpectedly wrote SRAM"
            raw = checkpoint(p, args.planner, original, record, "one-a-other-card", switched)
            p = cold_resume(p, local, raw)
            choose(p, names, other)
            assert_log(p, names, switched, other, bug=args.expect_bug)
            capture(p, output, "one-a-cold-resume", record)
            if args.expect_bug:
                # Restore the real starting identity after demonstrating the
                # bug, then run the existing lifecycle as a negative control.
                choose(p, names, pin)
                tap(p, "a")
                assert_log(p, names, pin, pin, bug=True)
            tap(p, "a")  # A on the same tracked card clears only that pin.
            selected = pin if args.expect_bug else other
            assert_log(p, names, NONE, selected, bug=args.expect_bug)
            capture(p, output, "same-card-cleared", record)
            raw = checkpoint(p, args.planner, original, record, "same-card-cleared", NONE)
            open_log(p)
            choose(p, names, pin)
            tap(p, "a")
            assert_log(p, names, pin, pin, bug=args.expect_bug)
            if not args.expect_bug:
                # Both direct switch directions are exercised within each
                # starting-ID case, independently of the saved initial state.
                choose(p, names, other)
                tap(p, "a")
                assert_log(p, names, other, other)
                choose(p, names, pin)
                tap(p, "a")
                assert_log(p, names, pin, pin)
            picker(p, names, pin, ["Utopia", "Acamar"], original, bug=args.expect_bug)
            capture(p, output, "same-world-picker-reselect", record)
            raw = checkpoint(p, args.planner, original, record, "picker-preserves-id", pin)
            p = cold_resume(p, local, raw)
            assert_log(p, names, pin, bug=args.expect_bug)
            passive_browse(p, names, pin, original, bug=args.expect_bug)
            capture(p, output, "starting-id-cold-resume", record)

            fly_to_acamar(p)
            landed = decode(args.planner, cartridge(p))
            assert_state(landed, pin, report=True)
            assert cartridge(p)[BANK:] == original[BANK:]
            record["arrival_state"] = landed
            open_log(p)
            choose(p, names, pin, report=True)
            assert_log(p, names, pin, pin, report=True)
            capture(p, output, "arrival-report-to-vandor", record)
            picker(p, names, pin, ["Utopia", "Acamar", "Vandor"], original, report=True)
            # Return through Port Report and claim the actual Monster reward.
            tap(p, "b")
            tap(p, "a")
            assert "MONSTER DEFEATED" in screen_lines(p), screen_lines(p)
            check_quest_offer(p, "MONSTER DEFEATED")
            capture(p, output, "monster-reward", record)
            tap(p, "a", settle=1200)
            assert "Event completed" in screen_lines(p), screen_lines(p)
            tap(p, "b")
            tap(p, "b")
            cash, _ = wait_hub(p)
            assert cash == landed["credits"] + 15000, (landed, cash)
            open_log(p)
            remaining = SURVEY if pin == SURVEY else NONE
            assert_log(p, names, remaining, report=True, completed=True)
            choose(p, names, SURVEY, report=True, completed=True)
            assert_log(p, names, remaining, SURVEY, report=True, completed=True)
            capture(p, output, "reward-leaves-survey-and-moon", record)
            raw = checkpoint(p, args.planner, original, record, "reward-completed", remaining,
                             report=True, completed=True)
            assert decode(args.planner, raw)["credits"] == landed["credits"] + 15000
            p = cold_resume(p, local, raw)
            assert_log(p, names, remaining, report=True, completed=True)
            capture(p, output, "reward-cold-resume", record)
            assert cartridge(p) == raw and raw[BANK:] == original[BANK:]
            record["result"] = "expected-baseline-bug" if args.expect_bug else "pass"
            record["checks"] = [
                "same-world card labels and context footer", "one-A objective switch" if not args.expect_bug
                else "negative control: duplicate labels and other-card A clears",
                "same-card A clears", "ordinary save and cold resume of selected IDs",
                "two-world picker and same-world reselection preserves ID",
                "passive quest, dispatch and picker browsing leaves SRAM unchanged",
                "actual Acamar voyage advances survey to Vandor",
                "15000-credit Monster reward removes only its objective",
                "moon and survey remain after reward and cold resume",
                "three populated neighboring career banks remain unchanged"]
            for stale in ("failure.png", "failure.json"):
                (output / stale).unlink(missing_ok=True)
        except BaseException:
            capture(p, output, "failure", record)
            (output / "failure.json").write_text(json.dumps(record, indent=2) + "\n")
            raise
        finally:
            p.stop(save=False)
    print(f"PASS: {'baseline negative control' if args.expect_bug else 'quest identity'} ID {pin}: "
          "card labels/footer, one A, saved ID, picker, Acamar voyage, Monster reward and other careers",
          flush=True)
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/quest-identity"))
    parser.add_argument("--expect-bug", action="store_true")
    parser.add_argument("--rom-source-revision", help="Externally verified ROM source commit/tree; never inferred from this checkout")
    args = parser.parse_args()
    args.rom = args.rom.resolve()
    args.planner = args.planner.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    # Expectations for the two production integrated builds, not ROM feature
    # switches. The existing decoder verifies the actual native scene bytes.
    os.environ[QUEST_SCENES["MONSTER DEFEATED"]["review"]] = "1"
    os.environ["STORY_FONT_REVIEW"] = "1"
    names = symbols(args.rom.with_suffix(".noi"))
    source_files = ("scripts/emulator_quest_identity.py", "tests/quest_identity_fixture.h",
                    "tests/emulator_quest_planner.c", "src/main.c", "src/main_render.c",
                    "src/quest_log_ui.c", "src/quest_targets.c", "src/map_projection.h")
    summary = {
        "rom": str(args.rom), "rom_sha256": sha256(args.rom),
        "symbols_sha256": sha256(args.rom.with_suffix(".noi")),
        "rom_source_revision": args.rom_source_revision,
        "planner": str(args.planner), "planner_sha256": sha256(args.planner),
        "clock": "always-double" if EXPECT_FAST else "loading-only",
        "mode": "baseline-negative-control" if args.expect_bug else "acceptance",
        "test_checkout_head": subprocess.check_output(
            ["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
        "test_checkout_files_sha256": {name: sha256(ROOT / name) for name in source_files},
        "cases": []}
    for pin in (MONSTER, SURVEY):
        summary["cases"].append(run_case(args, pin, names))
        (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(f"QUEST IDENTITY: 2 starting identities, {summary['clock']}; {summary['rom_sha256']}", flush=True)


if __name__ == "__main__":
    main()
