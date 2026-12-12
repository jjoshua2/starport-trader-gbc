#!/usr/bin/env python3
"""Compare complete average-price screens, toggle latency and saved preferences.

ST_TEST_ALWAYS_DOUBLE_SPEED=1 python scripts/emulator_average_prices.py candidate.gbc baseline.gbc build/career-replay-planner
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines, HUB_FOOTERS
from emulator_clock_policy import EXPECT_FAST
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import capture, planes, pixels


def measure(p, key):
    # Count through the last mismatching native frame, including any late
    # writes after the first appearance of the expected text. The legacy
    # normal-speed decimal writer can take 41 frames on the baseline.
    limit = 30 if EXPECT_FAST else 60
    frames = [(planes(p), pixels(p))]
    p.button_press(key)
    for frame in range(1, limit + 1):
        p.tick(1)
        if frame == 2:
            p.button_release(key)
        frames.append((planes(p), pixels(p)))
    final = capture(p)
    assert frames[0] != final
    settled = max(i + 1 for i, image in enumerate(frames) if image != final)
    assert settled < limit, (key, screen_lines(p))
    return final, settled


def exercise(rom, initial, fixture):
    screens, entries, toggles = [], [], []
    with TemporaryDirectory(prefix="average-prices-") as tmp:
        path = Path(tmp) / "test.gbc"
        shutil.copyfile(rom, path)
        ram = path.with_suffix(".gbc.ram")
        ram.write_bytes(initial)
        p = boot(path)
        try:
            press(p, "a", settle=240)
            press(p, "right", settle=60)
            targets = []
            difference = False
            for keys in (("a", "left", "right"), ("right", "a", "left", "a")):
                press(p, "a", settle=60)
                warp = capture(p)
                for key in ("select", *keys):
                    screen, frames = measure(p, key)
                    screens.append(screen)
                    if key == "select":
                        entries.append(frames)
                        targets.append(screen_lines(p)[2])
                    else:
                        toggles.append(frames)
                        difference = not difference
                    rows = screen_lines(p)
                    assert rows[2].startswith("AVG: ") and rows[2] == targets[-1], rows
                    resource = "R: Sweetwater oceans" if fixture == "--average-resource" else "Resources unknown"
                    assert rows[3] == resource, rows
                    assert rows[4] == ("Vs local buy (est.)" if difference else "Average price (est.)"), rows
                    if fixture == "--market-unquoted-good" and len(targets) == 2 and difference:
                        assert rows[5].split() == ["Water", "0"], rows
                    if fixture == "--market-packet-large" and len(targets) == 1:
                        # A 65535-credit local quote needs a sign and five digits.
                        assert rows[5].split() == ["Water", "-65509" if difference else "26"], rows
                if len(targets) == 1:
                    press(p, "b", settle=40)
                    assert capture(p) == warp
                    press(p, "b", settle=60)
                    press(p, "down", settle=40)
            assert targets[0] != targets[1] and cartridge(p) == initial
            press(p, "start", settle=240)
            assert screen_lines(p)[17] in HUB_FOOTERS
            saved = cartridge(p)
            assert saved != initial
        finally:
            p.stop(save=False)

        ram.write_bytes(saved)
        p = boot(path)
        try:
            press(p, "a", settle=240)
            for key in ("right", "a", "select"):
                press(p, key, settle=60)
            assert capture(p) == screens[1], screen_lines(p)
        finally:
            p.stop(save=False)
    return screens, saved, entries, toggles


def main(candidate, baseline, planner):
    for fixture in ("--average-resource", "--market-unquoted-good", "--market-packet-large", "--local-trade-chart"):
        data = subprocess.check_output([planner.resolve(), fixture])
        old = exercise(baseline, data, fixture)
        new = exercise(candidate, data, fixture)
        assert new[:2] == old[:2], (fixture, "screen or cartridge mismatch")
        print(f"{fixture} entry frames {old[2]} -> {new[2]}, toggle frames {old[3]} -> {new[3]}")
        assert max(new[3]) < min(old[3]), (fixture, "toggle speed regression")


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
