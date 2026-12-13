#!/usr/bin/env python3
"""Check complete Combat Options cursor updates with real native controls.

Select opens the guide and B returns through the retained full renderer at
the same cursor. Those independent displays include both background planes,
RGB pixels, the hull meter, and every inactive ON/OFF accent. The matching
planner supplies the ROM's actual save format; no runtime state is patched.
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

ROWS = 6
SETTLE = 40
ARROW = ord(">") - ord(" ")
PROFILES = {
    "balanced": ("Balanced", "Medium", 35, "ON", "ON", "OFF"),
    "cautious": ("Cautious", "Slow", 50, "ON", "ON", "OFF"),
    "aggressive": ("Aggressive", "Fast", 15, "OFF", "OFF", "OFF"),
    "custom": ("Custom", "Medium", 25, "OFF", "ON", "ON"),
}
SETUP = {
    "balanced": (), "cautious": ("left",), "aggressive": ("right",),
    "custom": ("down", "down", "left", "down", "a", "down", "down", "a"),
}


def display(p):
    return planes(p), pixels(p)


def page(p, names):
    address = names["st_main_page"][1]
    return p.memory[1, address] if address >= 0xd000 else p.memory[address]


def cursor(p, transient=False):
    found = [row for row in range(ROWS)
             if p.memory[0, 0x9800 + 32 * (4 + row)] == ARROW]
    if transient and not found:
        return None  # A full redraw can temporarily clear the arrow.
    assert len(found) == 1, ("Combat cursor", found, screen_lines(p))
    return found[0]


def slow(p, key):
    press(p, key, settle=SETTLE)


def chord(p, *keys, held=2):
    for key in keys:
        p.button_press(key)
    p.tick(held)
    for key in keys:
        p.button_release(key)
    p.tick(SETTLE)


def choose(p, target):
    for _ in range(ROWS):
        if cursor(p) == target:
            return
        slow(p, "down")
    raise AssertionError(("Combat row missing", target, screen_lines(p)))


def assert_options(p, profile, selected):
    preset, speed, hull, shield, heavy, auto = profile
    rows = screen_lines(p)
    assert rows[0] == "COMBAT OPTIONS" and cursor(p) == selected, rows
    assert [row.lstrip(">") for row in rows[4:10]] == [
        f"Preset: {preset}", f"Speed: {speed}", f"Hull stop: {hull}%",
        f"Shield down: {shield}", f"Heavy hit: {heavy}", f"Auto combat: {auto}"
    ], rows
    # The meter owns its five bank-1 cells even while its row is selected.
    # Other inactive rows retain only the established three-cell INFO tint.
    for row in range(ROWS):
        want = [1 if row == selected else 0] * 20
        if row == 2:
            want[15:20] = [12] * 5
        elif row >= 3 and row != selected:
            x = 12 if row == 4 else 14
            want[x:x + 3] = [2] * 3
        start = 0x9800 + 32 * (4 + row)
        assert bytes(p.memory[1, start:start + 20]) == bytes(want), (
            "Combat row attributes", profile, selected, row,
            list(p.memory[1, start:start + 20]), want)
    start = 0x9800 + 32 * 6 + 15
    assert list(p.memory[0, start:start + 5]) == [
        32 + min(4, max(0, hull // 5 - 4 * i)) for i in range(5)]
    assert_speed(p)


def full_return(p, selected):
    slow(p, "select")
    assert screen_lines(p)[0] == "FLIGHT ACADEMY 4/5", screen_lines(p)
    guide = display(p)
    slow(p, "b")
    assert cursor(p) == selected
    return guide


@contextmanager
def combat(rom, initial, profile):
    names = symbols(rom.with_suffix(".noi"))
    with TemporaryDirectory(prefix="starport-combat-options-") as tmp:
        local = Path(tmp) / "combat.gbc"
        shutil.copyfile(rom, local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p = boot(local)
        try:
            press(p, "a", settle=1200)
            slow(p, "select")
            slow(p, "up")
            assert screen_lines(p)[0] == "CAPTAIN SETTINGS", screen_lines(p)
            origin_page = page(p, names)
            slow(p, "select")
            assert_options(p, PROFILES["balanced"], 0)
            for key in SETUP[profile]:
                slow(p, key)
            choose(p, 0)
            assert_options(p, PROFILES[profile], 0)
            # Edits deliberately finish their normal idle autosave before
            # any browsing-only SRAM assertion takes its baseline.
            p.tick(1200)
            saved = cartridge(p)
            p.tick(SETTLE)
            assert cartridge(p) == saved, "Settings autosave did not settle"
            slow(p, "b")
            assert page(p, names) == origin_page
            origin = display(p)
            slow(p, "select")
            assert_options(p, PROFILES[profile], 0)
            assert cartridge(p) == saved
            yield p, names, saved, origin, origin_page
        finally:
            p.stop(save=False)


def collect(rom, initial, profile, output):
    states = {}
    with combat(rom, initial, profile) as (p, _, saved, _, _):
        for row in range(ROWS):
            choose(p, row)
            full_return(p, row)
            assert_options(p, PROFILES[profile], row)
            states[row] = display(p)
            p.screen.image.save(output / f"full-row-{row}.png")
        assert cartridge(p) == saved, "Reference browsing changed SRAM"
    return states


def benchmark(rom, initial, profile, states, budget=None):
    timings = []
    scale = 1 if EXPECT_FAST else 2
    with combat(rom, initial, profile) as (p, _, saved, _, _):
        for key, delta in (("down", 1), ("up", -1)):
            for edge in range(1, ROWS + 1):
                want = delta * edge % ROWS
                complete = None
                p.button_press(key)
                try:
                    for frame in range(1, 41 * scale):
                        p.tick(1)
                        if frame == 4 * scale:
                            p.button_release(key)
                        if complete is None and display(p) == states[want]:
                            complete = frame
                        if complete is not None and frame >= 4 * scale:
                            break
                    else:
                        raise AssertionError((profile, key, edge, "no complete display"))
                finally:
                    p.button_release(key)
                assert cursor(p) == want
                p.tick(SETTLE)
                assert display(p) == states[want], "Display changed after completion"
                assert_options(p, PROFILES[profile], want)
                timings.append({"profile": profile, "key": key, "row": want, "frames": complete})
                if budget is not None:
                    assert complete <= budget, (profile, key, edge,
                        "complete cursor update exceeded frame budget", complete, budget)
        assert cartridge(p) == saved, "Timed browsing changed SRAM"
    return timings


def release_direction(p, names, key, prior, delta, label):
    """Use the showroom regression's fresh-poll release boundary."""
    polls, errors = [], []

    def sample(_):
        try:
            polls.append(cursor(p))
        except Exception as error:
            errors.append(repr(error))

    address = names["joypad"]
    p.hook_register(*address, sample, None)
    try:
        p.button_release(key)
        current = prior
        for _ in range(SETTLE):
            p.tick(1)
            assert not errors, (label, errors)
            seen = cursor(p, transient=True)
            if seen is not None and seen != current:
                assert current == prior and seen == (prior + delta) % ROWS, (
                    label, "more than one in-flight move", current, seen)
                current = seen
            if polls:
                assert polls[0] in (prior, (prior + delta) % ROWS), (label, polls)
                assert cursor(p) == polls[0], (label, "move after release sample", polls)
                break
        else:
            raise AssertionError((label, "no released input sample"))
        settled = polls[0]
        for _ in range(SETTLE):
            p.tick(1)
            assert not errors, (label, errors)
            assert cursor(p) == settled, (label, "deferred move after release", settled)
        assert len(polls) >= 2 and all(row == settled for row in polls), (label, polls)
        return settled
    finally:
        p.hook_deregister(*address)


def check(rom, initial, profile, states):
    scale = 1 if EXPECT_FAST else 2
    with combat(rom, initial, profile) as (p, names, saved, origin, origin_page):
        combat_page = page(p, names)
        assert display(p) == states[0]
        for pulse in (6 * scale, 4 * scale):
            for phase in range(6):
                for key, delta in (("down", 1), ("up", -1)):
                    p.tick(phase)
                    for edge in range(1, ROWS + 1):
                        p.button_press(key)
                        p.tick(pulse)
                        p.button_release(key)
                        p.tick(pulse)
                        want = delta * edge % ROWS
                        label = (profile, pulse, phase, key, edge)
                        # No extra frames or endpoint-only wrap assertions.
                        assert cursor(p) == want, label
                        assert page(p, names) == combat_page, label
                        assert display(p) == states[want], ("Incomplete display", label)
                        assert_options(p, PROFILES[profile], want)
                    assert cartridge(p) == saved

        # Combat settings intentionally do not autorepeat: PAGE_FLIGHT_HELP
        # enables repeated directions only inside the quantity practice.
        for key, delta in (("down", 1), ("up", -1)):
            prior, moves = 0, 0
            p.button_press(key)
            for _ in range(180 * scale):
                p.tick(1)
                seen = cursor(p, transient=True)
                if seen is not None and seen != prior:
                    assert seen == (prior + delta) % ROWS
                    moves += 1
                    assert moves == 1, (profile, "Held direction repeated", key, moves)
                    prior = seen
            prior = release_direction(p, names, key, prior, delta, (profile, key))
            assert moves == 1 and prior == delta % ROWS
            assert display(p) == states[prior]
            assert cartridge(p) == saved
            choose(p, 0)

        # Chords retain the original priority and full renderer, without
        # accidentally treating the action half as a setting mutation.
        chord(p, "up", "down")
        assert cursor(p) == 5 and display(p) == states[5]
        chord(p, "down", "right")
        assert cursor(p) == 0 and display(p) == states[0]
        chord(p, "down", "a")
        assert cursor(p) == 1 and display(p) == states[1]
        choose(p, 3)
        guide = full_return(p, 3)
        assert display(p) == states[3]
        chord(p, "select", "down", held=60 * scale)
        assert display(p) == guide and page(p, names) == combat_page
        slow(p, "b")
        assert cursor(p) == 3 and display(p) == states[3]
        assert cartridge(p) == saved

        for other in ("a", "select"):
            chord(p, "b", other, held=60 * scale)
            assert page(p, names) == origin_page and display(p) == origin
            assert cartridge(p) == saved, "Cancel chord changed settings"
            slow(p, "select")
            assert cursor(p) == 0 and display(p) == states[0]

        for key in ("down", "up"):
            p.button_press(key)
            p.tick(4 * scale)
            p.button_press("b")
            p.tick(4 * scale)
            p.button_release("b")
            p.tick(SETTLE)
            assert page(p, names) == origin_page and display(p) == origin
            p.button_release(key)
            p.tick(SETTLE)
            assert display(p) == origin, "Held direction escaped Combat Options"
            slow(p, "select")
            assert cursor(p) == 0 and display(p) == states[0]
        assert cartridge(p) == saved, "Combat browsing changed SRAM"
        assert_speed(p)
    print(f"PASS: {profile}: per-edge {4*scale}/{4*scale} and {6*scale}/{6*scale}, "
          "all rows/wrap, held/released input, guide, cancel/chords/reentry, full display and SRAM")


def check_actions(rom, initial):
    with combat(rom, initial, "balanced") as (p, _, _, _, _):
        def edit(row, key, expected):
            choose(p, row)
            slow(p, key)
            assert_options(p, expected, row)
            updated = display(p)
            full_return(p, row)
            assert display(p) == updated, ("Action differed from full redraw", row, key)

        balanced = PROFILES["balanced"]
        for key, expected in (("right", PROFILES["aggressive"]), ("left", balanced),
                              ("a", PROFILES["aggressive"]), ("left", balanced)):
            edit(0, key, expected)
        edit(1, "right", ("Custom", "Fast", 35, "ON", "ON", "OFF"))
        edit(1, "left", balanced)
        edit(2, "a", ("Custom", "Medium", 50, "ON", "ON", "OFF"))
        edit(2, "right", ("Custom", "Medium", 15, "ON", "ON", "OFF"))
        edit(2, "left", ("Custom", "Medium", 50, "ON", "ON", "OFF"))
        edit(2, "left", balanced)
        for row in (3, 4, 5):
            changed = list(balanced)
            changed[row] = "ON" if row == 5 else "OFF"
            if row != 5:
                changed[0] = "Custom"
            for key, expected in (("a", changed), ("right", balanced),
                                  ("left", changed), ("a", balanced)):
                edit(row, key, expected)
        # Finish the legitimate edits before beginning another read-only
        # comparison; a delayed settings autosave is not a browsing write.
        p.tick(1200)
        saved = cartridge(p)
        choose(p, 0)
        full_return(p, 0)
        slow(p, "b")
        slow(p, "select")
        assert_options(p, balanced, 0)
        assert cartridge(p) == saved
    print("PASS: A/Left/Right preserve preset, speed, threshold and ON/OFF actions; full reentry redraw")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/combat-options-response"))
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    initial = subprocess.check_output([str(args.planner.resolve()), "--ship-quote-clean"])
    assert len(initial) == 32768
    budget = 3 if EXPECT_FAST else None
    timings = []
    for profile in PROFILES:
        output = args.output / profile
        output.mkdir(parents=True, exist_ok=True)
        states = collect(args.baseline or args.rom, initial, profile, output)
        after = benchmark(args.rom, initial, profile, states, budget)
        if args.baseline:
            before = benchmark(args.baseline, initial, profile, states)
            for old, new in zip(before, after):
                assert (old["key"], old["row"]) == (new["key"], new["row"])
                assert new["frames"] <= old["frames"]
                new["baseline_frames"] = old["frames"]
        timings.extend(after)
        check(args.rom, initial, profile, states)
    check_actions(args.rom, initial)
    (args.output / "timing.json").write_text(json.dumps(
        {"clock": "double" if EXPECT_FAST else "loading-only", "budget": budget,
         "transitions": timings}, indent=2) + "\n")
    before = f"{statistics.mean(r['baseline_frames'] for r in timings):.2f}f -> " if args.baseline else ""
    limit = f"budget {budget}f" if budget else "loading-only diagnostic"
    print(f"COMBAT OPTIONS: {len(timings)} complete cursor updates: {before}"
          f"{statistics.mean(r['frames'] for r in timings):.2f}f; "
          f"maximum {max(r['frames'] for r in timings)}f ({limit})")


if __name__ == "__main__":
    main()
