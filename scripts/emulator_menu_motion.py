#!/usr/bin/env python3
"""Exercise native art overlays with real saves and controller input."""
from contextlib import contextmanager
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import sys

from PIL import ImageChops
from emulator_crew_test import select_shipyard
from emulator_defeat_test import boot, open_hub_option, open_title_menu, press, screen_lines
from emulator_interrupted_save import cartridge


@contextmanager
def career(rom, planner, fixture, reduced=False):
    with TemporaryDirectory() as temp:
        path = Path(temp) / "motion.gbc"
        shutil.copyfile(rom, path)
        path.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([planner, "--" + fixture]))
        p = boot(path)
        try:
            if reduced:
                open_title_menu(p)
                for key in ("right", "a", "b"):
                    press(p, key)
            press(p, "a", 1200)
            yield p
        finally:
            p.stop(save=False)


def watch(p, label, bounds, minimum=2, once=False):
    """No changes outside the art, no save changes and a quiet rest."""
    before = cartridge(p)
    frames = []
    for _ in range(194):
        p.tick(1, render=True)
        frames.append(p.screen.image.convert("RGB"))
    x0, y0, x1, y1 = bounds
    changed = set()
    for frame in frames:
        diff = ImageChops.difference(frame, frames[-1]).getbbox()
        if diff:
            left, top, right, bottom = diff
            assert x0 <= left and y0 <= top and right <= x1 and bottom <= y1, (label, diff)
            changed.add(frame.crop(bounds).tobytes())
    assert len(changed) >= minimum if minimum else not changed, (label, len(changed))
    assert frames[-10].tobytes() == frames[-1].tobytes(), label
    if once:
        # The paper purchase has an intentional 300-frame idle autosave.
        if label == "press":
            p.tick(180)
        before = cartridge(p)
        # Continue through another full animation cycle without input.
        for _ in range(92):
            p.tick(3, render=True)
            assert frames[-1].tobytes() == p.screen.image.convert("RGB").tobytes(), label
    assert before == cartridge(p), label


def main(rom, planner):
    for reduced in (False, True):
        with career(rom, planner, "quest-navigator", reduced) as p:
            for key, name, region in (
                ("select", "quiet planet", (120, 0, 160, 16)),
                ("right", "deadline", (31, 80, 40, 88)),
            ):
                press(p, key, 35)
                watch(p, name, region, 0 if reduced else 1)
            press(p, "a")
            for key, name in (("right", "galaxy"), ("start", "local")):
                press(p, key, 35)
                assert screen_lines(p)[1].startswith("T: Utopia")
                watch(p, name, (8, 8, 152, 120), 0 if reduced else 5)
            # A direction during the next pass must move the cursor and
            # remove the overlay without surrendering the local map.
            p.tick(158)
            old = screen_lines(p)[15]
            press(p, "down", 30)
            assert screen_lines(p)[15] != old and p.memory[0xff40] & 2
            assert bytes(p.memory[0xfe9c:0xfea0]) == bytes(4)
    with career(rom, planner, "compact-stock") as p:
        press(p, "a", 35)
        watch(p, "market", (8, 32, 16, 40))
        press(p, "a", 35)
        p.tick(35)  # Let the existing capacity gauge finish both clock profiles.
        watch(p, "cargo", (0, 40, 32, 72), 6)
        for key in ("b", "b", "select", "select"):
            press(p, key)
        watch(p, "unpaid", (0, 0, 160, 144), 0)
        press(p, "a", 24)
        watch(p, "press", (40, 96, 120, 120), 8, once=True)
    with career(rom, planner, "equipment-overview") as p:
        open_hub_option(p, "SHIPYARD")
        select_shipyard(p, "BUY EQUIPMENT")
        for name in ("shield", "gadget", "laser"):
            press(p, "right", 35)
            watch(p, name, (0, 40, 32, 72))
    for delivery in (False, True):
        with career(rom, planner, "campaign-jarek" + ("-delivery" if delivery else "")) as p:
            press(p, "select")
            press(p, "a")
            press(p, "a", 24)
            watch(p, "delivery" if delivery else "pickup", (130, 48, 140, 56),
                  1 if delivery else 0, once=True)
    with career(rom, planner, "market-local-event") as p:
        open_hub_option(p, "CAREER")
        press(p, "a")
        press(p, "a", 35)
        press(p, "a", 24)
        assert "FIRST SCORE" in screen_lines(p)[15]
        watch(p, "record", (0, 120, 160, 128), 4, once=True)
        press(p, "a", 35)
        watch(p, "rankings", (144, 0, 160, 8))
    print("PASS: route, deadline, art bounds, controller, one-shot receipts, SRAM and Reduced Motion")


if __name__ == "__main__":
    main(*sys.argv[1:])
