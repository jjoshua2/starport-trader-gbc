#!/usr/bin/env python3
"""Compare shipping market redraws after tab changes, refusals and transactions.

python scripts/emulator_market_response.py candidate.gbc baseline.gbc build/career-replay-planner
Append --normal for the loading-only clock, including the 512 KiB build.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from collections import defaultdict
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

import emulator_clock_policy as clock
from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import capture, check_page, planes, pixels

FIXTURES = ("--market-restrictions", "--market-profit-terminal", "--trade-panel-review",
            "--compact-stock", "--market-local-event", "--market-sell-event",
            "--market-packet-large", "--trade-text-large")


def exercise(rom, initial, fixture, *, rapid=False):
    with TemporaryDirectory(prefix="starport-market-response-") as tmp:
        path = Path(tmp) / "market.gbc"
        shutil.copyfile(rom, path)
        path.with_suffix(".gbc.ram").write_bytes(initial)
        p = boot(path)
        try:
            press(p, "a", settle=240)
            steps = []

            def step(key, action):
                # Measure through the last differing frame. An unavailable
                # trade should also leave every intermediate frame intact.
                frames = [capture(p)]
                hold = 32 if action == "profit" else 2
                for k in key.split("+"):
                    p.button_press(k)
                for frame in range(1, hold + 21):
                    p.tick()
                    if frame == hold:
                        for k in key.split("+"):
                            p.button_release(k)
                    frames.append((planes(p), pixels(p)))
                final = capture(p)
                elapsed = max((i + 1 for i, value in enumerate(frames) if value != final), default=0)
                assert elapsed <= hold + 15, (fixture, action, "did not settle")
                assert cartridge(p) == initial, (fixture, action, "premature SRAM write")
                if action == "denied":
                    assert frames[0] == final, (fixture, key, screen_lines(p))
                elif action == "profit":
                    assert screen_lines(p)[3] == "GOODS   PRICE P/L/u"
                elif action == "quantity":
                    check_page(p, "quantity")
                elif action == "tab":
                    assert frames[0] != final
                    check_page(p, "market")
                steps.append((action, elapsed, final))

            step("a", "open")
            for key in ("right", "left", "select", "right"):
                step(key, "tab")
            if rapid:
                # Two frames down and two released. Every press must reach
                # the same complete page as a well-spaced switch by frame 4.
                sell, buy = steps[1][2], steps[2][2]
                for i in range(8):
                    press(p, "right", settle=2)
                    assert (planes(p), pixels(p)) == (buy if i % 2 else sell), ("missed tab", i)
                p.tick(20)
                assert capture(p) == buy and cartridge(p) == initial
            if fixture == "--market-sell-event":
                # No local Food quote on Buy. Check both sides of the
                # event while its row is unselected, selected and left.
                assert not screen_lines(p)[6].startswith("!")
                step("right", "tab")
                assert screen_lines(p)[6].startswith("!")
                step("down", "cursor")
                step("down", "cursor")
                for key in ("left", "right", "left"):
                    step(key, "tab")
                    assert screen_lines(p)[14] == ("Food!Crop failure" if key == "right" else "Food")
                step("up", "cursor")
                assert not screen_lines(p)[6].startswith("!")
            elif fixture == "--market-restrictions":
                for good in range(4):
                    if good:
                        step("down", "cursor")
                    step("a", "denied")
                    step("right", "tab")
                    if good:
                        step("select", "denied")
                    step("left", "tab")
                # Simultaneous cursor and tab input updates both fields.
                step("up+right", "combined")
                step("down+left", "combined")
            elif fixture == "--market-profit-terminal":
                step("right", "tab")
                step("select", "profit")
                for key in ("a", "select"):
                    step(key, "quantity")
                    step("b", "profit-return")
                step("left", "profit-exit")
                step("right", "tab")
                step("select", "profit")
                step("b", "profit-exit")
                step("left", "tab")
                step("up", "cursor")
                step("a", "denied")
                step("right", "tab")
                step("a", "denied")
                step("select", "quantity")
                step("b", "cancel")
            elif fixture == "--trade-panel-review":
                # Exercise every illustration, label width and risk line.
                for good in range(10):
                    if good:
                        step("down", "cursor")
                    for key in ("right", "left"):
                        step("a", "quantity")
                        step("b", "cancel")
                        step(key, "tab")
                step("a", "quantity")
                step("a", "buy")
                step("right", "tab")
                step("a", "quantity")
                step("a", "sell")
            elif fixture in ("--compact-stock", "--market-local-event"):
                if fixture == "--compact-stock":
                    step("a", "quantity")
                    step("b", "cancel")
                else:
                    step("down", "cursor")
                    step("down", "cursor")
                    step("right", "tab")
                    step("left", "tab")
                    assert screen_lines(p)[14] == "Food!Crop failure"
                step("a", "quantity")
                step("up" if fixture == "--compact-stock" else "select", "adjust")
                step("a", "buy")
                step("right", "tab")
                step("a", "quantity")
                step("a", "sell")
                if fixture == "--compact-stock":
                    step("select", "quantity")
                    step("a", "dump")
                    assert "HOLD 0/" in screen_lines(p)[0]
                    step("select", "denied")
                    step("a", "denied")
            else:
                step("right", "tab")
                step("a", "quantity")
                step("up", "adjust")
                step("b", "cancel")
                step("a", "quantity")
                step("a", "sell")
            if any(action in ("buy", "sell", "dump") for action, _, _ in steps):
                press(p, "b", settle=40)
                check_page(p, "hub")
                press(p, "start", settle=40)
                saved = cartridge(p)
                assert saved != initial and saved[8192:] == initial[8192:]
            else:
                saved = initial
            return steps, saved
        finally:
            p.stop(save=False)


def main(candidate, reference, planner):
    groups = defaultdict(list)
    for fixture in FIXTURES:
        data = subprocess.check_output([planner.resolve(), fixture])
        old, before = exercise(reference, data, fixture)
        new, after = exercise(candidate, data, fixture,
                              rapid=clock.EXPECT_FAST and fixture == "--compact-stock")
        assert len(old) == len(new) and before == after, (fixture, "transaction mismatch")
        for i, ((action, a, expected), (other, b, actual)) in enumerate(zip(old, new)):
            assert action == other and expected == actual, (fixture, i, action, "display mismatch")
            assert b <= a + 1, (fixture, i, action, a, b)
            groups[action].append((a, b))
    for action, pairs in groups.items():
        before, after = zip(*pairs)
        print(f"{action:14} {len(pairs):3} actions {statistics.mean(before):.2f} -> {statistics.mean(after):.2f} frames")
    if candidate.stat().st_size == 512 * 1024:
        # The 32-bank build uses its original row renderer. Only the
        # number formatting changes here, so a frame boundary can tie.
        assert all(b <= a for a, b in groups["tab"])
        assert statistics.mean(a - b for a, b in groups["tab"]) >= 0.5
    else:
        assert all(b < a for a, b in groups["tab"])
    assert all(b == 0 for _, b in groups["denied"])
    print("PASS: exact native pixels, both complete map planes, unchanged deferred saves and matching commits")


if __name__ == "__main__":
    clock.EXPECT_FAST = "--normal" not in sys.argv
    main(*map(Path, sys.argv[1:4]))
