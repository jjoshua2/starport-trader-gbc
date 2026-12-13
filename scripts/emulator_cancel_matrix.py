#!/usr/bin/env python3
"""Seeded cancellation and Back priority across real landed screens.

Both production codecs use the shared clean showroom fixture. Only ordinary
button input is used after loading it. No edits to live RAM or save records.
"""
import argparse
from pathlib import Path
import random
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import BANK, cartridge, newest, stride

SEED = 0x53544152
SCALE = 1 if EXPECT_FAST else 2
SETTLE = 60 * SCALE


def tap(p, key):
    press(p, key, settle=SETTLE)


def hub(p):
    rows = screen_lines(p)
    assert rows[17] in HUB_FOOTERS, rows
    return rows[1], next(row for row in rows if row.startswith("Credits: "))


def payload(raw):
    size = stride(raw[:BANK])
    slot, seq = newest(raw[:BANK], size)
    return seq, raw[slot * size + 14:(slot + 1) * size]


def cancel(p, rng, mode, other):
    # All requested edges start in one sampled frame. Keep the other
    # button held after B releases in one variant, so a canceled action
    # or navigation shortcut must not be replayed on the parent screen.
    keys = ("b",) if mode == 0 else (other, "b")
    for key in keys:
        p.button_press(key)
    p.tick(rng.randint(4, 12) * SCALE)
    if mode == 2:
        p.button_release("b")
        p.tick(rng.randint(12, 24) * SCALE)
        p.button_release(other)
    else:
        for key in keys:
            p.button_release(key)
    p.tick(SETTLE)
    assert_speed(p)


def buy_dialog(p):
    open_hub_option(p, "MARKET")
    rows = screen_lines(p)
    assert rows[2].startswith("BUY"), rows
    credits = int(rows[2].split(":")[-1])
    selected = next(i for i in range(4, 14) if rows[i].startswith(">"))
    for i in range(4, 14):
        price, stock = rows[i].split()[-2:]
        if price.isdecimal() and stock.isdecimal() and 0 < int(price) <= credits and int(stock):
            target = i
            break
    else:
        raise AssertionError(("No affordable commodity", rows))
    for _ in range((target - selected) % 10):
        tap(p, "down")
    tap(p, "a")
    assert screen_lines(p)[3].startswith("Buy: "), screen_lines(p)
    tap(p, "right")
    assert screen_lines(p)[3].startswith("Buy: "), screen_lines(p)


def after_buy(p):
    assert screen_lines(p)[2].startswith("BUY"), screen_lines(p)
    tap(p, "b")


def borrow_dialog(p):
    open_hub_option(p, "BANK")
    tap(p, "up")
    rows = screen_lines(p)
    assert rows[3] == "BORROW CREDITS", rows
    tap(p, "up")
    assert int(screen_lines(p)[10].split(":")[1]) > 0, screen_lines(p)


def after_bank(p):
    rows = screen_lines(p)
    assert rows[0].endswith(" Bank") and rows[9].startswith("Debt:"), rows
    tap(p, "b")


def coverage_dialog(p):
    open_hub_option(p, "BANK")
    tap(p, "right")
    rows = screen_lines(p)
    assert "SHIP COVERAGE" in rows and rows[17] == "A: Install pod B: Back", rows


def warp_dialog(p):
    open_hub_option(p, "GALAXY MAP")
    tap(p, "a")
    rows = screen_lines(p)
    assert rows[3].startswith("Target: ") and "Confirm voyage?" in rows, rows


def after_warp(p):
    rows = screen_lines(p)
    assert rows[2] == "GALAXY MAP SEL: View", rows
    tap(p, "b")


def retirement_dialog(p):
    open_hub_option(p, "CAREER")
    tap(p, "a")
    assert "CONFIRM RETIREMENT" in screen_lines(p), screen_lines(p)


def after_retirement(p):
    # The career page itself is non-terminal; its Back returns to the hub.
    tap(p, "b")


def career_shortcut(p):
    open_hub_option(p, "CAREER")
    before = screen_lines(p)
    assert "COMMANDER CAREER" in before, before
    # Right alone must remain a working shortcut after fixing B+Right.
    tap(p, "right")
    assert "COMMANDER STATS" in screen_lines(p), screen_lines(p)
    tap(p, "b")
    assert screen_lines(p) == before, screen_lines(p)


def after_career_shortcut(p):
    rows = screen_lines(p)
    assert rows[17] in HUB_FOOTERS, ("Career Back lost to Right", rows)


def settings_shortcut(p):
    tap(p, "select")
    assert screen_lines(p)[0] == "PORT REPORT", screen_lines(p)
    tap(p, "up")
    before = screen_lines(p)
    assert before[0] == "CAPTAIN SETTINGS", before
    # Select alone must still open Combat Options, and Back must restore
    # the unchanged settings screen before the overlapping-edge test.
    tap(p, "select")
    assert screen_lines(p)[0] == "COMBAT OPTIONS", screen_lines(p)
    tap(p, "b")
    assert screen_lines(p) == before, screen_lines(p)


def after_settings_shortcut(p):
    rows = screen_lines(p)
    assert rows[0] == "PORT REPORT", ("Settings Back lost to Select", rows)
    tap(p, "b")


def ship_dialog(p):
    open_hub_option(p, "SHIPYARD")
    for _ in range(6):
        if ">BUY SHIP" in screen_lines(p):
            tap(p, "a")
            break
        tap(p, "down")
    else:
        raise AssertionError(("BUY SHIP missing", screen_lines(p)))
    tap(p, "down")
    tap(p, "a")
    rows = screen_lines(p)
    assert rows[0].startswith("CONFIRM TRADE"), rows
    assert rows[17] == "A: Confirm B: Cancel", rows


def after_ship(p):
    assert screen_lines(p)[0].startswith("SHOWROOM"), screen_lines(p)
    tap(p, "b")
    tap(p, "b")


CASES = (
    ("purchase", buy_dialog, after_buy, "a"),
    ("borrow", borrow_dialog, after_bank, "a"),
    ("coverage", coverage_dialog, after_bank, "a"),
    ("warp", warp_dialog, after_warp, "a"),
    ("retirement", retirement_dialog, after_retirement, "a"),
    ("ship purchase", ship_dialog, after_ship, "a"),
    ("Career shortcut", career_shortcut, after_career_shortcut, "right"),
    ("Captain Settings shortcut", settings_shortcut, after_settings_shortcut, "select"),
)


def check(rom, planner):
    rng = random.Random(SEED)
    with TemporaryDirectory(prefix="starport-cancel-matrix-") as tmp:
        local = Path(tmp) / "cancel.gbc"
        shutil.copyfile(rom, local)
        initial = subprocess.check_output([str(planner.resolve()), "--ship-quote-clean"])
        assert len(initial) == 4 * BANK
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p = boot(local)
        try:
            press(p, "a", settle=1200)
            expected_hub = hub(p)
            assert_speed(p)
            # Normalize the real loaded career once; do not assume the
            # fixture's initial bytes already include every runtime field.
            tap(p, "start")
            p.tick(480, render=False)
            baseline = cartridge(p)
            seq, game = payload(baseline)
            routes = [(case, mode) for case in CASES for mode in range(3)]
            rng.shuffle(routes)
            for (label, enter, leave, other), mode in routes:
                p.tick(rng.randrange(8))
                enter(p)
                cancel(p, rng, mode, other)
                leave(p)
                assert hub(p) == expected_hub, (label, mode, screen_lines(p))
                # Allow any erroneous deferred save to commit. Compare
                # every byte across all four physical SRAM banks.
                p.tick(480, render=False)
                assert cartridge(p) == baseline, (label, mode, "cancel changed SRAM")
            # Catch a live mutation which failed to mark itself dirty.
            tap(p, "start")
            p.tick(480, render=False)
            final = cartridge(p)
            final_seq, final_game = payload(final)
            assert final_seq == (seq + 1) % (1 << 32), "unexpected commits"
            assert final_game == game, "cancellation altered a saved career field"
            assert final[BANK:] == baseline[BANK:], "another player changed"
            p.stop()
            p = boot(local)
            press(p, "a", settle=1200)
            assert hub(p) == expected_hub
            assert cartridge(p) == final, "cold continue changed SRAM"
        finally:
            p.stop(save=False)
    print(f"PASS: {len(routes)} seeded cancellation routes, no replay, full SRAM and cold-resume parity")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    args = parser.parse_args()
    check(args.rom, args.planner)
