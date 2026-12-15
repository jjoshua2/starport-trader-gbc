#!/usr/bin/env python3
"""Exercise real showroom input edges, complete displays and read-only SRAM.

Use the planner matching the ROM's actual codec. Shipping double-speed uses
4f/4f and 6f/6f pulses; the loading-only diagnostic doubles both intervals.
"""
import argparse
from contextlib import contextmanager
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import boot, open_hub_option, open_title_menu, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

FIXTURES = ("--ship-quote-clean", "--equipment-overview")
HULLS = 10
SETTLE = 116  # Resting showroom after both pulses, before the rail lights.
PULSE_SAMPLE = 90
YARD_SETTLE = 40  # The parent menu has its own idle lights, no meters.


def display(p):
    return planes(p), pixels(p)


def value(p, names, field):
    address = names["st_main_" + field][1]
    return p.memory[1, address] if address >= 0xd000 else p.memory[address]


def slow(p, key):
    press(p, key, settle=SETTLE)


def release_direction(p, names, key, prior, delta, context):
    """Check release after any repeat sampled before the fixed hold ended.

    The main loop reads joypad before audio and cursor work. Its next joypad
    call is the released-input boundary on this screen. Observe every later
    frame and poll without allowing another cursor move after that boundary.
    """
    polls, errors = [], []
    label = (context, key, prior)

    def sample(_):
        # PyBoy may swallow callback exceptions; assert collected data outside
        # the callback, as the native profiling helpers do.
        try:
            polls.append(value(p, names, "chosen_ship"))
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
            seen = value(p, names, "chosen_ship")
            if seen != current:
                assert current == prior and seen == (prior + delta) % HULLS, (
                    label, "more than one in-flight move", current, seen)
                current = seen
            if polls:
                assert polls[0] in (prior, (prior + delta) % HULLS), (label, polls)
                assert current == polls[0], (label, "move after released sample", current, polls)
                break
        else:
            raise AssertionError((label, "no released input sample"))
        settled = polls[0]
        # Keep a full quiet observation window after released input is read.
        # These extra observations belong only to the held-release probe.
        for _ in range(SETTLE):
            p.tick(1)
            assert not errors, (label, errors)
            assert value(p, names, "chosen_ship") == settled, (
                label, "deferred move after released sample", settled)
        assert len(polls) >= 2, (label, "input polling did not continue", polls)
        assert all(cursor == settled for cursor in polls), (label, "cursor changed at input sample", polls)
        return settled
    finally:
        p.hook_deregister(*address)


def enter_showroom(p):
    for _ in range(6):
        if ">BUY SHIP" in screen_lines(p):
            yard = display(p)
            slow(p, "a")
            return yard
        slow(p, "down")
    raise AssertionError(("BUY SHIP missing", screen_lines(p)))


@contextmanager
def showroom(rom, planner, fixture, reduced=False):
    names = symbols(Path(rom).with_suffix(".noi"))
    with TemporaryDirectory(prefix="starport-showroom-") as tmp:
        local = Path(tmp) / "showroom.gbc"
        shutil.copyfile(rom, local)
        saved = subprocess.check_output([str(Path(planner).resolve()), fixture])
        assert len(saved) == 32768
        local.with_suffix(".gbc.ram").write_bytes(saved)
        p = boot(local)
        try:
            if reduced:
                open_title_menu(p)
                slow(p, "right")
                assert screen_lines(p)[13] == "Reduced motion: OFF"
                slow(p, "a")
                assert screen_lines(p)[13] == "Reduced motion: ON"
                slow(p, "b")
            press(p, "a", settle=1200)
            open_hub_option(p, "SHIPYARD")
            yard_page = value(p, names, "page")
            yard = enter_showroom(p)
            assert_speed(p)
            assert screen_lines(p)[0].startswith("SHOWROOM")
            yield p, names, cartridge(p), yard, yard_page
        finally:
            p.stop(save=False)


def check_beetle(p, reduced):
    # From a stock Gnat, gain capacity and lose armor at the same time.
    # The hangar has independent sprites, so examine the complete lower HUD.
    rows = screen_lines(p)
    assert rows[10:13] == ["Cargo 15>50", "Fuel 14=14", "Hull 100>50"], rows
    first = pixels(p)[80*160*3:]
    original = planes(p)
    moving = set()
    for _ in range(PULSE_SAMPLE):
        p.tick(1, render=True)
        assert planes(p) == original
        actual = pixels(p)[80*160*3:]
        if actual == first:
            continue
        for i, (a, b) in enumerate(zip(first, actual)):
            if a != b:
                y, x = divmod(i // 3, 160)
                assert (y < 8 and 60 <= x < 88) or (16 <= y < 24 and 60 <= x < 68), (x,y)
                moving.add(y // 8)
    assert actual == first
    assert moving == (set() if reduced else {0, 2}), moving


def collect(rom, planner, fixture, reduced, output=None):
    """Settled controller route supplies independent expected displays."""
    states = {}
    with showroom(rom, planner, fixture, reduced) as (p, names, saved, _, _):
        for panel in range(2):
            if panel:
                slow(p, "select")
            for _ in range(HULLS):
                hull = value(p, names, "chosen_ship")
                assert value(p, names, "ship_details") == panel
                assert screen_lines(p)[0].endswith(f"{hull + 1}/10")
                states[panel, hull] = display(p)
                if output is not None and hull in (0, 5, 6, 9):
                    p.screen.image.save(output / f"panel-{panel}-hull-{hull}.png")
                if not panel and hull == 4 and fixture == "--ship-quote-clean":
                    press(p, "down", settle=12 if EXPECT_FAST else 19)
                    check_beetle(p, reduced)
                    # Count the observed pulse frames toward the same
                    # quiet reference window used for every other hull.
                    p.tick(SETTLE - PULSE_SAMPLE)
                else:
                    slow(p, "down")
        assert len(states) == 2 * HULLS
        assert cartridge(p) == saved
    return states


def check(rom, planner, fixture, reduced, output):
    expected = collect(rom, planner, fixture, reduced, output)
    scale = 1 if EXPECT_FAST else 2
    with showroom(rom, planner, fixture, reduced) as (p, names, saved, yard, yard_page):
        start = value(p, names, "chosen_ship")
        page = value(p, names, "page")
        for panel in range(2):
            if panel:
                slow(p, "select")
            for pulse in (6 * scale, 4 * scale):
                for phase in range(6):
                    for key, delta in (("down", 1), ("up", -1)):
                        p.tick(phase)
                        for edge in range(1, HULLS + 1):
                            p.button_press(key)
                            p.tick(pulse)
                            p.button_release(key)
                            p.tick(pulse)
                            want = (start + delta * edge) % HULLS
                            got = value(p, names, "chosen_ship")
                            # No extra frames: endpoint-only assertions can
                            # conceal missed input after the catalog wraps.
                            assert got == want, (fixture, reduced, panel, pulse,
                                                 phase, key, edge, want, got)
                        p.tick(SETTLE)
                        assert value(p, names, "page") == page
                        assert value(p, names, "ship_details") == panel
                        assert display(p) == expected[panel, start]
                        assert cartridge(p) == saved

            # Hold through multiple repeats, then release without replaying
            # an unobserved repeat or changing the selected comparison mode.
            for key, delta in (("down", 1), ("up", -1)):
                prior = value(p, names, "chosen_ship")
                moves = 0
                p.button_press(key)
                for _ in range(180 * scale):
                    p.tick(1)
                    current = value(p, names, "chosen_ship")
                    if current != prior:
                        assert current == (prior + delta) % HULLS
                        moves += 1
                        prior = current
                assert moves >= 4, ("held direction stopped", key, moves)
                prior = release_direction(p, names, key, prior, delta, (fixture, reduced, panel))
                assert value(p, names, "page") == page
                assert value(p, names, "ship_details") == panel
                assert display(p) == expected[panel, prior]
                assert cartridge(p) == saved
                while value(p, names, "chosen_ship") != start:
                    slow(p, "down")

        slow(p, "select")  # Back to the normal showroom.
        assert display(p) == expected[0, start]
        # SELECT is an edge-triggered display switch, never a transaction.
        p.button_press("select")
        p.tick(60 * scale)
        p.button_release("select")
        p.tick(SETTLE)
        assert display(p) == expected[1, start]
        slow(p, "select")
        assert display(p) == expected[0, start]

        # A only opens review. Holding it cannot confirm the purchase, and
        # simultaneous A+B in review must cancel without spending credits.
        slow(p, "down")
        selected = value(p, names, "chosen_ship")
        p.button_press("a")
        p.tick(60 * scale)
        p.button_release("a")
        p.tick(SETTLE)
        assert value(p, names, "page") != page
        assert screen_lines(p)[0].startswith("CONFIRM TRADE")
        assert cartridge(p) == saved
        for key in ("a", "b"):
            p.button_press(key)
        p.tick(4 * scale)
        for key in ("a", "b"):
            p.button_release(key)
        p.tick(SETTLE)
        assert value(p, names, "page") == page
        assert display(p) == expected[0, selected]
        assert cartridge(p) == saved

        # B starts during a hull redraw while that direction stays held.
        # Returning to the yard disarms it; no navigation may leak through.
        press(p, "b", settle=YARD_SETTLE)
        for phase in range(6):
            for key in ("down", "up"):
                yard = enter_showroom(p)
                p.tick(phase)
                p.button_press(key)
                p.tick(4 * scale)
                p.button_press("b")
                p.tick(4 * scale)
                p.button_release("b")
                p.tick(YARD_SETTLE)
                assert value(p, names, "page") == yard_page, ("Back lost", phase, key)
                p.button_release(key)
                p.tick(YARD_SETTLE)
                assert display(p) == yard, ("held navigation escaped showroom", phase, key)
                assert cartridge(p) == saved
        assert_speed(p)
    print(f"PASS: {fixture}, reduced={reduced}: per-edge {4*scale}/{4*scale} and "
          f"{6*scale}/{6*scale}, both directions/panels, held input, cancellation, exact display and SRAM")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/showroom-response"))
    args = parser.parse_args()
    for fixture in FIXTURES:
        for reduced in (False, True):
            out = args.output / (fixture[2:] + ("-reduced" if reduced else "-motion"))
            out.mkdir(parents=True, exist_ok=True)
            check(args.rom, args.planner, fixture, reduced, out)


if __name__ == "__main__":
    main()
