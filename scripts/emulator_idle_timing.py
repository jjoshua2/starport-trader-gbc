#!/usr/bin/env python3
"""Measure native LCD cues and interrupt them with controller input."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from PIL import ImageChops

from emulator_defeat_test import boot, open_title_menu, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_showroom_response import showroom, value


def image(p):
    return p.screen.image.convert("RGB")


def cue(p, before, count, bounds):
    """Return the frames on which any pixel differs from the resting image."""
    active = []
    for frame in range(count):
        p.tick(1, render=True)
        diff = ImageChops.difference(image(p), before)
        if diff.getbbox():
            active.append(frame)
            for rect in bounds:
                diff.paste(0, rect)
            assert diff.getbbox() is None, (frame, diff.getbbox())
    assert image(p).tobytes() == before.tobytes()
    return active


def setup(p, reduced):
    open_title_menu(p)
    if reduced:
        press(p, "right")
        press(p, "a")
        press(p, "b")
        open_title_menu(p)
    press(p, "select", 40)
    rows = screen_lines(p)
    assert rows[0] == "NEW COMMANDER", rows
    integrated = rows[6].startswith("Used:")
    x, y = (112, 58) if integrated else (104, 66)
    baseline = cartridge(p)
    for key, points in (("left", 4), ("right", 5)):
        press(p, key, 6)
        during = image(p)
        p.tick(24)
        row = screen_lines(p)[7 if integrated else 8]
        assert row.endswith(str(points)), row
        diff = ImageChops.difference(during, image(p))
        if reduced:
            assert diff.getbbox() is None
        else:
            segment = (x+16, y, x+19, y+5)
            arrow = (136, 48, 144, 56) if integrated else (
                (40, 104, 48, 112) if points == 4 else (152, 104, 160, 112))
            for rect in (segment, arrow):
                assert diff.crop(rect).getbbox(), (key, rect)
                diff.paste(0, rect)
            assert diff.getbbox() is None, (key, diff.getbbox())
    # An exhausted budget must not imply a successful allocation.
    before = image(p)
    press(p, "right", 7)
    assert image(p).tobytes() == before.tobytes()
    press(p, "left", 5)
    press(p, "down", 6)
    assert not p.memory[0xff40] & 2, "stale pulse on a different row"
    # Hold through both skill limits. Leave enough points to distinguish
    # the ten-point cap from an exhausted budget.
    for row, key, limit in ((1, "left", 1), (2, "left", 1), (3, "right", 10)):
        if row != 1:
            press(p, "down", 7)
        p.button_press(key)
        p.tick(140)
        p.button_release(key)
        p.tick(32)
        label = screen_lines(p)[(7 if integrated else 8) + row]
        assert label.endswith(str(limit)), label
        assert not p.memory[0xff40] & 2
    assert cartridge(p) == baseline


def personnel(p, reduced):
    if reduced:
        open_title_menu(p)
        for key in ("right", "a", "b"):
            press(p, key)
    press(p, "a", 300)
    baseline = cartridge(p)
    for key in ("select", "left"):
        press(p, key, 90)
    assert screen_lines(p)[0] == "PERSONNEL ROSTER"
    # The strong-crew fixture includes a helmeted applicant and an
    # occupied berth with visible eyes. Idle motion follows the meters.
    lights = cue(p, image(p), 154, [(26, 72, 33, 74)])
    press(p, "down", 90)
    blink = cue(p, image(p), 154, [(15, 56, 18, 58), (23, 56, 26, 58)])
    if reduced:
        assert not lights and not blink
    else:
        assert 29 <= len(lights) <= 33 and 6 <= len(blink) <= 9, (lights, blink)
    assert cartridge(p) == baseline


def main(rom, planner):
    with TemporaryDirectory() as directory:
        for reduced in (False, True):
            for run in (setup, personnel):
                local = Path(directory) / f"{run.__name__}-{reduced}.gbc"
                shutil.copyfile(rom, local)
                if run == personnel:
                    local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                        [planner, "--mercenary-preview-strong-crew"]))
                p = boot(local)
                try:
                    run(p, reduced)
                finally:
                    p.stop(save=False)
            with showroom(rom, planner, "--ship-quote-clean", reduced) as (p, names, saved, _, _):
                for _ in range(10):
                    hull = value(p, names, "chosen_ship")
                    frames = cue(p, image(p), 125, [(8, 16, 152, 24), (24, 47, 60, 50)])
                    if reduced:
                        assert not frames
                    else:
                        assert 53 <= len(frames) <= 57, (hull, frames)
                    press(p, "down", 116)
                    assert value(p, names, "chosen_ship") == (hull + 1) % 10
                assert cartridge(p) == saved
            print("PASS setup point cues, portrait activity and ten showroom lamps, reduced =", reduced)


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
