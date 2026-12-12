#!/usr/bin/env python3
"""Compare B immediately after Continue on two full-size double-speed ROMs.

python scripts/emulator_local_cold.py candidate.gbc baseline.gbc build/career-replay-planner
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import sys

import emulator_clock_policy as clock
from emulator_clock_benchmark import fixture
from emulator_defeat_test import boot, press, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import page, transition
from emulator_local_multislice import protected

CASES = ("--local-trade-chart", "--local-edge-quest", "--local-low-fuel-quest",
         "--compact-stock", "--quest-navigator", "--local-dense-110", "--local-dense-132")
# Total frames since pressing A. Cover cold, partially prepared and fully cached charts.
DELAYS = (12, 20, 30, 52, 82, 240)


def trial(rom, data, delay, expected=None, back=None):
    with TemporaryDirectory(prefix="starport-cold-") as tmp:
        path = Path(tmp) / "chart.gbc"
        shutil.copyfile(rom, path)
        path.with_suffix(".gbc.ram").write_bytes(data)
        p = boot(path)
        try:
            clock.assert_speed(p)
            reserved = protected(p)
            press(p, "a", settle=delay-2)
            page(p, "hub")
            if back is None:
                result = transition(p, "b", "local-direct", expected)
            else:
                # A second short B must see a release between the two presses.
                press(p, "b", settle=back-2)
                page(p, "local-direct")
                p.button_press("b")
                p.tick(4)
                p.button_release("b")
                p.tick(60)
                result = screen_lines(p)[17] in HUB_FOOTERS
                page(p, "hub" if result else "local-direct")
            clock.assert_speed(p)
            assert cartridge(p) == data, "Chart browsing changed SRAM"
            assert protected(p) == reserved, "Chart wrote outside its WRAM regions"
            return result
        finally:
            p.stop(save=False)


def main(candidate, baseline, planner):
    cold = []
    for name in CASES:
        for reduced in (False, True):
            data = fixture(planner, name, reduced)
            # All entry timings must reach the same fully prepared baseline image.
            expected = trial(baseline, data, DELAYS[-1])
            for delay in DELAYS:
                old = trial(baseline, data, delay, expected)
                new = trial(candidate, data, delay, expected)
                label = (name, reduced, delay)
                print(f"COLD {label} {old}f -> {new}f", flush=True)
                assert new <= old + 1, (label, old, new)
                if delay <= 20:
                    cold.append(old-new)
                if delay == 20 and name in ("--compact-stock", "--local-dense-132"):
                    # One frame before the old completed image, with a fresh boot.
                    back = old-1
                    assert trial(candidate, data, delay, back=back), (label, "missed Back", back)
    gain = statistics.mean(cold)
    assert gain >= 1, ("insufficient cold-entry gain", gain)
    print(f"PASS: {gain:.2f}f mean cold-entry gain, exact charts, short Back and intact saves")


if __name__ == "__main__":
    clock.EXPECT_FAST = True
    # Enable comparison of mapped patterns as well as both map planes, OAM and RGB.
    sys.argv.append("--clock-pair")
    main(*map(Path, sys.argv[1:4]))
