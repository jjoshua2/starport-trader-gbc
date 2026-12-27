#!/usr/bin/env python3
"""Real controller recovery from ordinary service, fuel and voyage blocks.

ROM PLANNER OUTPUT uses the matching current save codec. --expect-baseline
requires the old unhelpful wording while performing the same recovery actions.
--baseline ROM measures the same blocked entries on that predecessor. These
diagnostic measurements do not replace existing ordinary hot-path budgets.
No live memory writes, artificial galaxy geometry or predicted trade routes.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
from contextlib import contextmanager
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import boot, press, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import BANK, cartridge
from emulator_local_chart_latency import local_rows
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
CASES = ("service", "low-fuel", "low-fuel-bank", "fees", "debt", "stranded")
HUB, MAP, WARP = 1, 4, 5


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


class Departure:
    def __init__(self, args, p, names, raw, output, baseline):
        self.args, self.p, self.names = args, p, names
        self.original = self.saved = raw
        self.game = self.api("game", raw[:BANK])
        self.output, self.baseline = output, baseline
        self.record = {"fixture_sha256": hashlib.sha256(raw).hexdigest(),
                       "fixture": self.state(), "captures": [], "checkpoints": [],
                       "blocked_entry_frames": {}, "checks": []}

    def api(self, command, data):
        return subprocess.check_output([str(self.args.planner), "--departure-" + command], input=data)

    def state(self, game=None):
        return json.loads(self.api("state", self.game if game is None else game))

    def value(self, name):
        address = self.names["st_main_" + name][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def live(self):
        address = self.names["st_main_game"][1]
        return game_bytes(self.p, address, len(self.game))

    def tap(self, key, settle=40):
        press(self.p, key, settle=settle)
        assert_speed(self.p)

    def unchanged(self):
        assert self.live() == self.game, "Passive guidance changed game/RNG"
        assert cartridge(self.p) == self.saved, "Passive guidance wrote SRAM"

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.output / (label + ".png")
        assert path.name not in {item["file"] for item in self.record["captures"]}, ("duplicate capture", path)
        self.p.screen.image.save(path)
        rows = local_rows(self.p) if self.value("page") == MAP and self.value("map_local") else screen_lines(self.p)
        self.record["captures"].append({"file": path.name, "sha256": sha256(path), "screen": rows})

    def open(self, label):
        assert self.value("page") == HUB, screen_lines(self.p)
        for _ in range(6):
            if "> " + label in screen_lines(self.p):
                self.tap("a")
                return
            self.tap("down")
        raise AssertionError(("hub option missing", label, screen_lines(self.p)))

    def action(self, command, key="a"):
        expected = self.api("apply-" + command, self.game)
        self.tap(key)
        assert self.live() == expected, (command, "actual transaction differs from existing rules",
                                       self.state(self.live()), self.state(expected))
        assert cartridge(self.p)[BANK:] == self.original[BANK:]
        self.game = expected

    def checkpoint(self, label):
        assert self.value("page") == HUB, screen_lines(self.p)
        # An accepted first sale/voyage can earn an integrated achievement.
        # Let its ordinary notice/ack checkpoint finish as part of that
        # transaction before establishing the strict passive SRAM baseline.
        self.tap("start", settle=1200)
        self.saved = cartridge(self.p)
        assert self.saved[BANK:] == self.original[BANK:], "Another captain's bank changed"
        assert self.api("game", self.saved[:BANK]) == self.game == self.live()
        self.p.tick(360, render=False)
        self.unchanged()
        self.record["checkpoints"].append({"label": label, "state": self.state(),
            "cartridge_sha256": hashlib.sha256(self.saved).hexdigest(),
            "other_banks_sha256": hashlib.sha256(self.saved[BANK:]).hexdigest()})

    def measure(self, key, label):
        # Use this ROM's complete settled tile/attribute/RGB frame. The
        # blocked path can have a preexisting loading-clock diagnostic cost;
        # retain measurements instead of relaxing a shared latency ceiling.
        def digest():
            a, b = planes(self.p)
            return hashlib.sha256(a + b + pixels(self.p)).digest()
        seen = [digest()]
        self.p.button_press(key)
        try:
            for frame in range(1, 81):
                self.p.tick(1, render=True)
                if frame == 2:
                    self.p.button_release(key)
                seen.append(digest())
        finally:
            self.p.button_release(key)
        final = seen[-1]
        assert seen[0] != final
        frames = max(i + 1 for i, value in enumerate(seen) if value != final)
        assert frames < 80, (label, "blocked entry never settled")
        assert_speed(self.p)
        self.unchanged()
        self.record["blocked_entry_frames"][label] = frames

    def blocked_maps(self, hint, prefix=""):
        assert not self.state()["routes"]
        for local in (False, True):
            label = prefix + ("local" if local else "galaxy")
            self.measure("b" if local else "right", label)
            assert self.value("page") == MAP and bool(self.value("map_local")) == local
            rows = local_rows(self.p) if local else screen_lines(self.p)
            row = 15 if local else 14
            assert rows[row] == ("NO ROUTES IN RANGE" if self.baseline else "Fuel below range"), rows
            assert rows[row + 1] == ("" if self.baseline else hint), rows
            shortcut = "st_loop_key" in self.names
            expected = "B: PORT" if local and self.baseline else "B: Back"
            if shortcut:
                expected = "A: Refuel B: Back" if local else "A: Service B: Back"
            assert rows[17] == expected, rows
            self.capture(label + "-blocked")
            for key in ("up", "down", "a"):
                self.tap(key)
                self.unchanged()
            if shortcut:
                assert self.value("page") == 44 and self.value("service_choice") == 0
                self.tap("b"); self.unchanged()
                assert self.value("page") == MAP
            self.tap("b")
            assert self.value("page") == HUB
        self.record["checks"].append("Both blocked charts show exact contextual text; navigation and viewing service preserve full game and SRAM")

    def blocked_voyage(self, hint, debt=False, label="voyage"):
        self.tap("right")
        self.measure("a", label)
        rows = screen_lines(self.p)
        assert self.value("page") == WARP
        target = next(route for route in self.state()["routes"] if route["id"] == self.value("target"))
        assert rows[11] == f"Need cash: {target['required_cash']}"
        assert rows[13] == ("DEBT LIMIT: NO WARP" if debt else "CANT PAY TRIP COSTS"), rows
        assert rows[14] == ("" if self.baseline else hint), rows
        shortcut = debt and "st_loop_key" in self.names
        assert rows[15:18] == ["Voyage blocked", "SELECT: AVG PRICES", "A: Bank B: Back" if shortcut else "B: Back"], rows
        self.capture(label + "-blocked")
        self.tap("a")
        if shortcut:
            assert self.value("page") == 16
            self.unchanged(); self.tap("b")
        assert screen_lines(self.p) == rows
        self.unchanged()
        self.tap("b"); self.tap("b")
        return target

    def depart(self, wormhole=False):
        before = self.state()
        self.tap("right")
        target = next(route for route in before["routes"] if route["id"] == self.value("target"))
        assert bool(target["wormhole"]) == wormhole and target["status"] == 0
        self.tap("a")
        rows = screen_lines(self.p)
        assert rows[3] == "Target: " + target["name"] and rows[17] == "A: Warp B: Back", rows
        assert rows[15] == "Confirm voyage?" and rows[14].startswith(("After fees:", "Debt added:")), rows
        self.unchanged(); self.capture("funded-voyage")
        self.tap("a", settle=1800)
        assert self.value("page") == HUB and screen_lines(self.p)[17] in HUB_FOOTERS, screen_lines(self.p)
        actual = self.state(self.live())
        assert actual["current"] == target["id"] and actual["days"] == before["days"] + 1
        assert actual["credits"] == before["credits"] - target["cash_paid"]
        assert actual["debt"] == before["debt"] + target["debt_added"]
        assert actual["fuel"] == before["fuel"] - (0 if wormhole else target["distance"])
        assert actual["fees_paid"] == before["fees_paid"] + before["wages"] + before["premium"]
        self.game = self.live()
        self.checkpoint("arrived"); self.capture("arrived")
        self.record["checks"].append("Actual confirmed voyage reaches the shown world with exact existing fuel, fee, debt and day changes")


@contextmanager
def session(args, rom, kind, output, baseline):
    raw = subprocess.check_output([str(args.planner), "--departure-" + kind])
    assert len(raw) == 4 * BANK
    output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-departure-guidance-") as tmp:
        local = Path(tmp) / "departure.gbc"
        shutil.copyfile(rom, local); local.with_suffix(".gbc.ram").write_bytes(raw)
        p = boot(local)
        b = Departure(args, p, symbols(rom.with_suffix(".noi")), raw, output, baseline)
        try:
            b.tap("a", settle=1200)
            assert b.value("page") == HUB
            b.unchanged()
            yield b
            b.unchanged()
            (output / "failure.png").unlink(missing_ok=True)
            b.record["result"] = "pass"
        except Exception:
            b.capture("failure")
            raise
        finally:
            p.stop(save=False)


def run_case(args, rom, kind, output, baseline=False, probe=False):
    with session(args, rom, kind, output, baseline) as b:
        if kind == "service":
            b.open("SERVICE")
            rows = screen_lines(b.p)
            assert rows[12:15] == ["Fuel +5: 10 cr", "Hull +15: 15 cr", "Total: 25 cr"], rows
            b.unchanged(); b.capture("affordable-quote")
            b.action("both")
            assert screen_lines(b.p)[15] == "Partial service"
            b.capture("partial-service")
            b.tap("b"); b.checkpoint("partial-service")
            b.measure("a", "service")
            rows = screen_lines(b.p)
            assert rows[4:7] == ["Credits: 0", "Fuel: 14/14", "Hull: 95/100"]
            assert rows[16] == ("No selected service" if baseline else "Cannot afford repair"), rows
            assert rows[11] == ("" if baseline else "Bank: Borrow"), rows
            b.tap("up")
            assert screen_lines(b.p)[16] == ("No selected service" if baseline else "Cannot afford repair")
            b.unchanged(); b.capture("unaffordable-selected-repair")
            b.tap("up")
            assert screen_lines(b.p)[16] == ("No selected service" if baseline else "Tank already full")
            assert not screen_lines(b.p)[11]
            b.unchanged(); b.capture("selected-full-fuel")
            b.tap("a"); b.unchanged(); b.tap("b")
            if not probe:
                b.open("BANK"); b.action("borrow"); b.tap("b"); b.checkpoint("borrowed")
                b.open("SERVICE"); b.tap("up")
                assert screen_lines(b.p)[12:15] == ["Fuel +0: 0 cr", "Hull +5: 5 cr", "Total: 5 cr"]
                b.action("repair")
                assert screen_lines(b.p)[4:7] == ["Credits: 495", "Fuel: 14/14", "Hull: 100/100"]
                assert screen_lines(b.p)[15:17] == ["Service complete", "Ship fully serviced"]
                b.capture("repair-complete"); b.tap("b"); b.checkpoint("repaired")
                b.record["checks"].append("25-credit partial service, distinct full-fuel/repair reasons, real 500-credit loan and exact 5-credit completion")
        elif kind in ("low-fuel", "low-fuel-bank", "stranded"):
            hint = "Market: Sell cargo" if kind == "low-fuel" else "Bank: Borrow" if kind == "low-fuel-bank" else "More credits needed"
            b.blocked_maps(hint)
            if not probe and kind != "stranded":
                if kind == "low-fuel":
                    b.tap("left"); b.tap("right"); b.tap("a")
                    assert screen_lines(b.p)[3] == "Sell: Water"
                    b.action("sell"); b.tap("b"); b.checkpoint("sold-water")
                else:
                    b.open("BANK"); b.action("borrow"); b.tap("b"); b.checkpoint("borrowed")
                b.blocked_maps("Service Ship: Refuel", "funded-")
                b.open("SERVICE"); b.unchanged(); b.capture("funded-service")
                b.action("both"); b.tap("b"); b.checkpoint("refuelled")
                assert b.state()["routes"]
                b.depart()
            elif not probe:
                assert b.state()["ship"] == 0 and b.state()["loan"] == 0 and b.state()["water"] == 0
                b.open("BANK"); b.tap("a"); b.unchanged(); b.capture("no-loan")
                b.tap("b"); b.open("SERVICE"); b.tap("a"); b.unchanged(); b.capture("no-affordable-service")
                b.tap("b")
                b.record["checks"].append("Depleted Flea remains honestly stranded: no cargo/gear/cash or remaining loan; no rescue or state mutation")
        else:
            debt = kind == "debt"
            b.blocked_voyage("Bank: Repay debt" if debt else "Bank: Borrow", debt)
            if not probe:
                if debt:
                    b.open("BANK"); b.action("repay", "select"); b.tap("b"); b.checkpoint("first-repayment")
                    assert b.state()["debt"] == 100001
                    b.blocked_voyage("Bank: Repay debt", True, "still-blocked")
                    b.open("BANK"); b.action("repay", "select"); b.tap("b"); b.checkpoint("sufficient-repayment")
                    assert b.state()["debt"] == 99501
                else:
                    assert b.state()["wages"] > 0 and b.state()["premium"] > 0
                    b.open("BANK"); b.action("borrow"); b.tap("b"); b.checkpoint("borrowed")
                b.depart(wormhole=not debt)
        b.record["checks"].append("Exact packed game for passive screens and each paid port action; current-codec checkpoints preserve all three neighboring banks")
    return b.record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for field in ("rom", "planner", "output"):
        parser.add_argument(field, type=Path)
    parser.add_argument("--baseline", type=Path)
    parser.add_argument("--expect-baseline", action="store_true")
    parser.add_argument("--rom-source-revision")
    args = parser.parse_args()
    args.rom, args.planner, args.output = (path.resolve() for path in (args.rom, args.planner, args.output))
    files = ("scripts/emulator_departure_guidance.py", "tests/departure_guidance_fixture.h",
             "tests/emulator_career_planner.c", "tests/emulator_quest_planner.c", "src/departure_guidance.c", "src/departure_guidance.h",
             "src/service_ui.c", "src/voyage_ui.c", "src/galaxy_render.c", "src/local_chart.c")
    summary = {"rom_sha256": sha256(args.rom), "symbols_sha256": sha256(args.rom.with_suffix(".noi")),
        "planner_sha256": sha256(args.planner), "rom_source_revision": args.rom_source_revision,
        "test_checkout_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
        "test_checkout_files_sha256": {name: sha256(ROOT / name) for name in files},
        "clock": "always-double" if EXPECT_FAST else "loading-only",
        "mode": "baseline-negative-control" if args.expect_baseline else "acceptance", "cases": {},
        "scope": "Generated legal full tanks always have a nearby route or outgoing wormhole; hypothetical full-tank no-route text is host-only defensive coverage. Native no-option coverage uses a genuinely depleted, unfundable Flea."}
    if args.baseline:
        summary["baseline_rom_sha256"] = sha256(args.baseline)
        summary["baseline_symbols_sha256"] = sha256(args.baseline.with_suffix(".noi"))
        summary["baseline_cases"] = {}
    for kind in CASES:
        result = run_case(args, args.rom, kind, args.output / kind, args.expect_baseline)
        summary["cases"][kind] = result
        if args.baseline:
            old = run_case(args, args.baseline, kind, args.output / "baseline" / kind, True, True)
            summary["baseline_cases"][kind] = old
            print("BLOCKED_ENTRY", kind, old["blocked_entry_frames"], "->", result["blocked_entry_frames"], flush=True)
        print("PASS departure:", kind, flush=True)
    summary["result"] = "pass"
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PASS: six real departure/service boundaries, exact guidance, actual recoveries, unchanged rules and neighboring careers", flush=True)


if __name__ == "__main__":
    main()
