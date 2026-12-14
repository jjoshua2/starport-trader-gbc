#!/usr/bin/env python3
"""Check destination-picker input, complete displays, latency and untouched SRAM.

Use the planner matching the ROM's real save codec. The optional old ROM must
use that same codec. Without it, a direction plus unused Right exercises the
full redraw path as an independent reference for cursor-only updates.
"""
import argparse
from contextlib import contextmanager
import json
from pathlib import Path
import shutil
import statistics
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

FIXTURES = (("--campaign-quest-overflow", 7),
            ("--campaign-quest-overflow10", 7),
            ("--ship-quote-clean", 0))
SETTLE = 40
UNTRACKED = 120


def display(p):
    return planes(p), pixels(p)


def value(p, names, field):
    address = names["st_main_" + field][1]
    return p.memory[1, address] if address >= 0xd000 else p.memory[address]


def slow(p, key):
    press(p, key, settle=SETTLE)


def chord(p, *keys, held=2):
    for key in keys:
        p.button_press(key)
    p.tick(held)
    for key in keys:
        p.button_release(key)
    p.tick(SETTLE)


def choose(p, names, cursor, count):
    for _ in range(count + 1):
        if value(p, names, "track_cursor") == cursor:
            return
        slow(p, "down")
    raise AssertionError(("Cannot select objective", cursor))


@contextmanager
def tracking(rom, planner, fixture):
    names = symbols(Path(rom).with_suffix(".noi"))
    with TemporaryDirectory(prefix="starport-tracking-") as tmp:
        local = Path(tmp) / "tracking.gbc"
        shutil.copyfile(rom, local)
        saved = subprocess.check_output([str(Path(planner).resolve()), fixture])
        assert len(saved) == 32768
        local.with_suffix(".gbc.ram").write_bytes(saved)
        p = boot(local)
        try:
            press(p, "a", settle=1200)
            slow(p, "select")  # Port Report.
            slow(p, "right")   # Quest Log.
            quest = display(p)
            quest_page = value(p, names, "page")
            slow(p, "select")
            assert screen_lines(p)[0] == "TRACK DESTINATION"
            assert value(p, names, "track_cursor") == 0
            assert value(p, names, "tracked_world") == UNTRACKED
            assert_speed(p)
            yield p, names, cartridge(p), quest, quest_page
        finally:
            p.stop(save=False)


def collect(rom, planner, fixture, count, output):
    """Reference every row through the retained full-screen redraw path."""
    states, logs = {}, {}
    tracked = UNTRACKED
    with tracking(rom, planner, fixture) as (p, names, saved, quest, quest_page):
        logs[False] = quest
        for pinned in ((False, True) if count else (False,)):
            if pinned:
                choose(p, names, count // 2, count)
                slow(p, "a")
                assert value(p, names, "page") == quest_page
                tracked = value(p, names, "tracked_world")
                assert tracked < UNTRACKED
                logs[True] = display(p)
                slow(p, "select")
                assert value(p, names, "track_cursor") == 0
            for cursor in range(max(1, count)):
                assert value(p, names, "track_cursor") == cursor
                states[pinned, cursor] = display(p)
                if cursor in (0, count // 2, count - 1):
                    p.screen.image.save(output / f"pinned-{int(pinned)}-row-{cursor}.png")
                # Right has no picker action; the chord deliberately retains
                # the full draw, independently of the pure-direction shortcut.
                chord(p, "down", "right")
            assert value(p, names, "track_cursor") == 0
            assert display(p) == states[pinned, 0]
        assert cartridge(p) == saved
    return states, logs, tracked


def benchmark(rom, planner, fixture, count, reference, budget=None):
    states, _, tracked = reference
    rows = []
    if not count:
        return rows
    scale = 1 if EXPECT_FAST else 2
    with tracking(rom, planner, fixture) as (p, names, saved, _, _):
        for pinned in (False, True):
            if pinned:
                choose(p, names, count // 2, count)
                slow(p, "a")
                assert value(p, names, "tracked_world") == tracked
                slow(p, "select")
            for key, delta in (("down", 1), ("up", -1)):
                for edge in range(1, count + 1):
                    want = delta * edge % count
                    complete = None
                    p.button_press(key)
                    for frame in range(1, 41 * scale):
                        p.tick(1)
                        if frame == 4 * scale:
                            p.button_release(key)
                        if complete is None and display(p) == states[pinned, want]:
                            complete = frame
                        if complete is not None and frame >= 4 * scale:
                            break
                    else:
                        raise AssertionError((fixture, pinned, key, edge, "no matching complete display"))
                    assert value(p, names, "track_cursor") == want
                    p.tick(SETTLE)
                    assert display(p) == states[pinned, want], "Display changed after completion"
                    assert_speed(p)
                    if budget is not None:
                        assert complete <= budget, (fixture, pinned, key, edge,
                                                    "cursor render exceeded frame budget", complete, budget)
                    rows.append({"fixture": fixture, "pinned": pinned, "key": key,
                                 "edge": edge, "frames": complete})
            assert cartridge(p) == saved
    return rows


def check(rom, planner, fixture, count, reference):
    states, logs, tracked = reference
    scale = 1 if EXPECT_FAST else 2
    with tracking(rom, planner, fixture) as (p, names, saved, _, quest_page):
        page = value(p, names, "page")
        assert display(p) == states[False, 0]
        for pinned in ((False, True) if count else (False,)):
            if pinned:
                choose(p, names, count // 2, count)
                chord(p, "a", held=60 * scale)
                assert value(p, names, "page") == quest_page
                assert display(p) == logs[True]
                slow(p, "select")
            target = tracked if pinned else UNTRACKED
            assert value(p, names, "tracked_world") == target
            assert value(p, names, "track_cursor") == 0
            for pulse in (6 * scale, 4 * scale):
                for phase in range(6):
                    for key, delta in (("down", 1), ("up", -1)):
                        p.tick(phase)
                        for edge in range(1, max(1, count) + 1):
                            p.button_press(key)
                            p.tick(pulse)
                            p.button_release(key)
                            p.tick(pulse)
                            want = delta * edge % count if count else 0
                            # These reads advance no emulated frames. Checking
                            # every edge also prevents wrap masking a lost tap.
                            cursor = value(p, names, "track_cursor")
                            assert cursor == want, (
                                fixture, pinned, pulse, phase, key, edge, want, cursor)
                            assert value(p, names, "page") == page
                            assert value(p, names, "tracked_world") == target
                            assert display(p) == states[pinned, want], (
                                "Incomplete or changed display", fixture, pinned, pulse, phase, key, edge)
                            assert_speed(p)
                        assert cartridge(p) == saved

            for key, delta in (("down", 1), ("up", -1)):
                prior, moves = 0, 0
                p.button_press(key)
                for _ in range(120 * scale):
                    p.tick(1)
                    cursor = value(p, names, "track_cursor")
                    if cursor != prior:
                        assert count and cursor == (prior + delta) % count
                        moves += 1
                        prior = cursor
                    # Release a completed repeat, rather than cutting an
                    # already-sampled key halfway through its dispatch.
                    if moves >= 4 and display(p) == states[pinned, prior]:
                        break
                assert (moves >= 4 if count else moves == 0), ("Held direction", key, moves)
                p.button_release(key)
                p.tick(SETTLE)
                assert value(p, names, "track_cursor") == prior, "Deferred move after release"
                assert display(p) == states[pinned, prior]
                choose(p, names, 0, count)

            # The chord path retains Up priority and the same full rendering.
            chord(p, "up", "down")
            assert value(p, names, "track_cursor") == (count - 1 if count else 0)
            assert display(p) == states[pinned, count - 1 if count else 0]
            # B has priority over A and must not pin the highlighted row.
            chord(p, "a", "b")
            assert value(p, names, "page") == quest_page
            assert value(p, names, "tracked_world") == target
            assert display(p) == logs[pinned]
            slow(p, "select")
            assert value(p, names, "track_cursor") == 0
            assert display(p) == states[pinned, 0]

            for key in ("down", "up"):
                p.button_press(key)
                p.tick(4 * scale)
                p.button_press("b")
                p.tick(4 * scale)
                p.button_release("b")
                p.tick(SETTLE)
                assert value(p, names, "page") == quest_page, "Back lost during cursor movement"
                p.button_release(key)
                p.tick(SETTLE)
                assert display(p) == logs[pinned], "Held direction escaped destination picker"
                assert value(p, names, "tracked_world") == target
                slow(p, "select")
                assert value(p, names, "track_cursor") == 0
                assert display(p) == states[pinned, 0]
            assert cartridge(p) == saved

        if not count:
            slow(p, "a")
            assert value(p, names, "page") == page
            assert display(p) == states[False, 0], "Empty picker accepted a target"
        # Holding Select clears once and leaves the picker; reentry resets only
        # the cursor. The star clears and row attributes match the initial cursor.
        chord(p, "select", held=60 * scale)
        assert value(p, names, "page") == quest_page
        assert value(p, names, "tracked_world") == UNTRACKED
        assert display(p) == logs[False]
        slow(p, "select")
        assert value(p, names, "track_cursor") == 0
        assert display(p) == states[False, 0]
        assert cartridge(p) == saved, "Destination browsing changed SRAM"
        assert_speed(p)
    print(f"PASS: {fixture}: per-edge {4*scale}/{4*scale} and {6*scale}/{6*scale}, "
          "wrap, held/released directions, A/B/Select, reentry, complete displays and SRAM")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/tracking-response"))
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    rows = []
    # Both clock policies complete in 2f. Keep one frame of scheduling margin,
    # while rejecting the former 6f double-speed / 11f normal-speed redraws.
    budget = 3
    for fixture, count in FIXTURES:
        output = args.output / fixture[2:]
        output.mkdir(parents=True, exist_ok=True)
        if not count:
            # Current empty logs do not offer a destination-picker detour.
            # Exercise those real unavailable inputs, preserving the full
            # live game/RNG and all SRAM banks, instead of forcing a page.
            from emulator_commerce_objectives import session, LOG
            with session(args, "empty-log", fixture) as t:
                t.log()
                assert "No open quests" in t.rows() and not t.rows()[16], t.rows()
                before = display(t.p)
                for key in ("up", "down", "a", "select", "right"):
                    t.tap(key)
                    assert t.value("page") == LOG and display(t.p) == before
                t.capture("empty-log")
            print("PASS: empty log has no unavailable movement or tracking detour; game/RNG/SRAM unchanged")
            continue
        reference = collect(args.baseline or args.rom, args.planner, fixture, count, output)
        after = benchmark(args.rom, args.planner, fixture, count, reference, budget)
        if args.baseline:
            before = benchmark(args.baseline, args.planner, fixture, count, reference)
            for old, new in zip(before, after):
                assert (old["pinned"], old["key"], old["edge"]) == (new["pinned"], new["key"], new["edge"])
                new["baseline_frames"] = old["frames"]
                assert new["frames"] <= old["frames"]
        rows.extend(after)
        check(args.rom, args.planner, fixture, count, reference)
    (args.output / "timing.json").write_text(json.dumps(rows, indent=2) + "\n")
    before = f"{statistics.mean(r['baseline_frames'] for r in rows):.2f}f -> " if args.baseline else ""
    print(f"TRACKING: {len(rows)} complete cursor transitions: {before}"
          f"{statistics.mean(r['frames'] for r in rows):.2f}f; maximum {max(r['frames'] for r in rows)}f "
          f"(budget {budget}f)")


if __name__ == "__main__":
    main()
