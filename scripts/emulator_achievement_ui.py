#!/usr/bin/env python3
"""Exercise the native achievement renderer, not a fabricated screenshot."""
import sys
from pathlib import Path
from emulator_defeat_test import boot, press
from achievement_screen import achievement_rows, tile_row

out = Path("build/achievement-ui")
out.mkdir(parents=True, exist_ok=True)
p = boot(Path(sys.argv[1]))

def expect(*labels):
    rows = achievement_rows(p)
    for label in labels:
        assert label in rows, (label, rows)

def snap(name):
    p.tick(1, render=True)
    p.screen.image.save(out / f"{name}.png")

try:
    expect("ACHIEVEMENTS", "Earned: 2/64", "> First Steps 2/9")
    assert tile_row(p, 2)[1:4] == [110,116,112]
    assert tile_row(p, 4)[:2] == [104,97]
    assert tile_row(p, 17)[1] == 107 and tile_row(p, 17)[12] == 108
    snap("01-overview")
    press(p, "a");press(p, "down")
    expect("Getting Started", "> First Flight", "Earned / NEW")
    snap("06-checklist")
    press(p, "b")
    press(p, "start", settle=30)
    expect("2 ACHIEVEMENTS!", "First Flight", "Turning a Profit", "A OPEN B BACK")
    snap("02-unlock")
    p.tick(200)
    expect("Earned: 2/64", "A OPEN B BACK")
    assert "First Flight" not in achievement_rows(p)
    press(p, "start", settle=30)
    assert "2 ACHIEVEMENTS!" not in achievement_rows(p)
    press(p, "down");press(p, "down");press(p, "a");press(p, "down");press(p, "a")
    expect("Star", "Cartographer", "74/120", "Current career", "B BACK")
    assert tile_row(p, 12)[1] == 110 and tile_row(p, 12)[11] == 118
    snap("03-progress")
    press(p, "b");press(p, "b");press(p, "down");press(p, "down");press(p, "down");press(p, "a")
    for _ in range(5):press(p, "down")
    expect("> Peaceful", "Prosperity Locked")
    snap("07-long-locked")
    press(p, "a")
    expect("Peaceful", "Prosperity", "Still eligible", "No ships destroyed")
    snap("04-challenge")
    press(p, "start")
    expect("Try a new career", "Ship destroyed")
    snap("08-ineligible")
    press(p, "b");press(p, "b");press(p, "down");press(p, "a");press(p, "a")
    expect("???", "Hidden achievement", "Discover in play.")
    snap("05-secret")
    press(p, "b");press(p, "b");press(p, "select")
    expect("Earned: 64/64", "First Steps 9/9", "Exploration 12/12", "> Discoveries 10/10")
    snap("09-complete")
    press(p, "a");press(p, "a")
    expect("A Strange Gift", "EARNED")
    snap("10-discovered")
    print("PASS: native GBC achievement pages, details, secret masking, grouped timed notice and restoration")
finally:
    p.stop(save=False)
