#!/usr/bin/env python3
"""Native public destination activity/market bans, controls and travel parity.

Fixture saves use the production codec and generated world geometry. All live
memory access is read-only. Compare complete game bytes (including RNG), all
four SRAM banks, native glyphs/pixels, and actual travel against the existing
host engine. No forecast or test-only hook is added to the ROM.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
import hashlib
import json
from pathlib import Path
from emulator_resource_track import check_track
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import boot, press, screen_lines, read_console_span, font_preview_data, glyph_address
from emulator_flight_practice import check_action_footer
from emulator_interrupted_save import BANK, cartridge
from emulator_menu_clear_latency import planes, pixels
from emulator_port_test import GOVERNMENT_NAMES
from emulator_trade_panel_review import luminance
from profile_startup import symbols

ACTIVITY = ("Absent", "Minimal", "Few", "Some", "Moderate", "Many", "Abundant", "Swarms", "Extreme")
CASES = {"low": 10, "high": 0, "wide": 2, "blasters": 12, "crystals": 10,
         "allowed": 6, "not-aboard": 12, "empty-bans": 5, "one-ban": 10, "both": 5,
         "debt": 5, "interest": 5, "fees": None, "reactor": 5, "reactor-wild": 5, "jump": 5}
INTEGRATED_CASES = {"warzone": 0, "warzone-bans": 5, "police": 2, "police-absent": 0,
                    "pod-cost": 10, "pod-below": 10, "pod-ready": 10}
HUB, MAP, WARP = 1, 4, 5


def digest(data):
    return hashlib.sha256(data).hexdigest()


def baseline(state, world):
    # Independent expectation for the already implemented scenario rules.
    police, pirates = world["police"], world["pirates"]
    if state["scenario"] == 4:
        police = min(7, police + 2) if police else 0
        pirates //= 2
    elif state["scenario"] in (1, 16) and pirates >= 4:
        pirates += 1
    return police, pirates


def attrs(p, y):
    off = 0x9800 + 32 * y
    return bytes(p.memory[1, off:off + 20])


def text_cells(p, y, x, width, label):
    """Full native cell map, canonical thin glyphs and actual RGB pixels."""
    assert len(label) <= width, (label, width)
    expected = bytes(ord(c) - 32 for c in label.ljust(width))
    off = 0x9800 + 32 * y + x
    assert bytes(p.memory[0, off:off + width]) == expected, (y, x, label, screen_lines(p))
    body, _ = font_preview_data()
    image = p.screen.image.convert("RGB")
    colors = image.crop((8 * x, 8 * y, 8 * (x + width), 8 * (y + 1))).getcolors()
    assert len(colors) == 2, (label, colors)
    dark, light = sorted((rgb for _, rgb in colors), key=luminance)
    for col, tile in enumerate(expected):
        pattern = body[16 * tile:16 * (tile + 1)]
        address = glyph_address(p, tile)
        assert bytes(p.memory[0, address:address + 16]) == pattern, (label, col)
        for dy in range(8):
            for dx in range(8):
                color = light if pattern[2 * dy] & (128 >> dx) else dark
                assert image.getpixel((8 * (x + col) + dx, 8 * y + dy)) == color, (label, col, dx, dy)


class Voyage:
    def __init__(self, args, kind, p, raw, out):
        self.args, self.kind, self.p, self.saved, self.out = args, kind, p, raw, out
        self.names = symbols(args.rom.with_suffix(".noi"))
        self.game = self.api("game", raw[:BANK])
        self.state = json.loads(self.api("state", self.game))
        self.record = {"fixture_sha256": digest(raw), "captures": [], "entry_frames": {}, "checks": []}

    def api(self, command, data=b""):
        return subprocess.check_output([str(self.args.planner), "--voyage-risk-" + command], input=data)

    def value(self, name):
        address = self.names["st_main_" + name][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def live(self):
        address = self.names["st_main_game"][1]
        return game_bytes(self.p, address, len(self.game))

    def unchanged(self):
        assert self.live() == self.game, "Review changed the game or RNG"
        assert cartridge(self.p) == self.saved, "Review wrote SRAM"

    def tap(self, key, settle=40):
        press(self.p, key, settle=settle)
        assert_speed(self.p)

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.out / (label + ".png")
        assert self.p.screen.image.size == (160, 144)
        self.p.screen.image.save(path)
        self.record["captures"].append({"file": path.name, "sha256": digest(path.read_bytes()),
                                        "rows": screen_lines(self.p)})

    def chosen(self):
        return self.state["worlds"][self.value("target")]

    def select(self, target):
        for _ in range(120):
            if self.value("target") == target:
                return
            self.tap("down", settle=16)
        raise AssertionError(("destination not selectable", target, screen_lines(self.p)))

    def check(self, error=0):
        s, w, p = self.state, self.chosen(), self.p
        rows = screen_lines(p)
        assert self.value("page") == WARP, rows
        assert rows[0].startswith("NAVIGATOR") and rows[3] == "Target: " + w["name"], rows
        assert w["government_name"] == GOVERNMENT_NAMES[w["government"]]
        text_cells(p, 4, 0, 20, f"T{w['tech']} {w['government_name']}")
        text_cells(p, 5, 0, 20, "Police/Pirates base")
        police, pirates = baseline(s, w)
        text_cells(p, 6, 0, 10, f"{police} {ACTIVITY[police]}")
        text_cells(p, 6, 10, 10, f"{pirates} {ACTIVITY[pirates]}")
        assert attrs(p, 6) == bytes([2]) * 10 + bytes([5 if pirates >= 5 else 4 if pirates else 3]) * 10
        assert all(attrs(p, y) == bytes([1]) * 20 for y in (0, 3, 5))
        bans = [name for qty, allowed, name in zip(s["cargo"], (w["blasters_ok"], w["crystals_ok"]),
                ("Blasters", "Alien Crystals")) if qty and not allowed]
        if bans:
            expected = ["Market ban: Blasters", "Also: Alien Crystals"] if len(bans) == 2 else ["Cargo market ban:", bans[0]]
            assert rows[1:3] == expected, rows
            for y, label in zip((1, 2), expected):
                text_cells(p, y, 0, 20, label)
                assert attrs(p, y) == bytes([5]) * 20
        else:
            assert rows[1] == "From: " + s["origin"] and rows[2] == "", rows
            assert attrs(p, 2) == bytes([2]) * 20
            assert bytes(p.memory[0, 0x9840:0x9854]) == bytes([208]) * 20
        after = s["fuel"]
        if not w["status"] and not s["jump"] and not w["wormhole"]:
            after -= w["distance"]
        change = f">{after}" if after != s["fuel"] else ""
        assert rows[7] == f"Distance: {w['distance']}" and rows[8] == f"Fuel: {s['fuel']}{change}/{s['capacity']}", rows
        assert rows[9] == ("No fuel or time cost" if s["jump"] else
            f"Wormhole: {25 * s['fuel_price']} cr" if w["wormhole"] else f"Fuel cost: {w['distance']}"), rows
        assert rows[10] == ("KNOWN QUEST TARGET" if w["known"] else "VOYAGE COSTS"), rows
        assert attrs(p, 10) == bytes([4 if w["known"] else 1]) * 20
        required = w["status"] != 0 or s["jump"]
        assert rows[11] == f"{'Need cash' if required else 'Cash charge'}: {w['required_cash'] if required else w['cash_paid']}", rows
        assert rows[12] == (f"{'Reserve' if s['jump'] else 'Crew/cover'}: {s['services']}" if s["services"] else ""), rows
        shown = error or w["status"]
        warning = {6: "CANT PAY TRIP COSTS", 10: "DEBT LIMIT: NO WARP", 11: "WILD NEEDS BEAM"}
        assert rows[13] == (warning[shown] if shown else f"Interest: {w['interest']}" if not s["jump"] and w["interest"] else ""), rows
        if not w["status"]:
            expected = f"Debt added: {w['debt_added']}" if w["debt_added"] else "Cash charge: 0" if s["jump"] else f"After fees: {s['credits'] - w['cash_paid']}"
            assert rows[14] == expected, rows
        else:
            assert rows[14] == w["hint"], rows
        action = ("Jump" if s["jump"] else "Warp") if not shown else "Leave" if error == 11 and not w["status"] else None
        meltdown = s["reactor"] == 19 and not s["jump"]
        expected = "MELTDOWN THIS WARP!" if action == "Warp" and meltdown else "Leave Wild behind?" if action == "Leave" else "Voyage blocked" if not action else "Use singularity?" if s["jump"] else "Confirm voyage?"
        assert rows[15] == expected, rows
        assert rows[16] == ("MELTDOWN THIS WARP!" if action == "Leave" and meltdown else "SELECT: AVG PRICES"), rows
        if "st_loop_key" in self.names and w["status"] == 10:
            action = "Bank"
        check_action_footer(p, f"A: {action} B: Back" if action else "B: Back")
        check_track(p, 15, 8, 212, 6, s["fuel"], after, s["capacity"])
        assert attrs(p, 8) == bytes([2]) * 15 + bytes([6]) * 5
        self.unchanged()
        return rows

    def measure(self, key, label, expected):
        p = self.p
        p.button_press(key)
        try:
            for frame in range(1, 61):
                p.tick(1, render=True)
                if frame == 2:
                    p.button_release(key)
                if (planes(p), pixels(p)) == expected:
                    break
            else:
                raise AssertionError((label, "no complete native frame"))
        finally:
            p.button_release(key)
        p.tick(40, render=True)
        assert (planes(p), pixels(p)) == expected, (label, "unstable redraw")
        # Shipping's always-double profile retains its six-frame ceiling.
        # Loading-only runs the interactive renderer at normal speed; the
        # pre-change fee fixture already needs ten complete frames there.
        limit = 6 if EXPECT_FAST else 10
        assert frame <= limit, (label, frame, limit, "complete voyage frame budget")
        self.record["entry_frames"][label] = frame
        self.unchanged()


def run(args, kind, government):
    raw = subprocess.check_output([str(args.planner), "--voyage-risk-" + kind])
    assert len(raw) == 4 * BANK
    out = args.output / kind
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-voyage-risk-") as tmp:
        rom = Path(tmp) / "voyage.gbc"
        shutil.copyfile(args.rom, rom)
        rom.with_suffix(".gbc.ram").write_bytes(raw)
        p = boot(rom)
        b = Voyage(args, kind, p, raw, out)
        try:
            b.tap("a", settle=1200)
            assert b.value("page") == HUB, screen_lines(p)
            b.unchanged()
            b.tap("select")
            current = b.state["worlds"][b.state["current"]]
            for x, count in zip((0, 10), baseline(b.state, current)):
                assert read_console_span(p, 9, x, 10).rstrip() == f"{count} {ACTIVITY[count]}"
            b.capture("origin-port-report")
            b.tap("b")
            b.unchanged()
            s = b.state
            target = next(w for w in s["worlds"] if w["id"] != s["current"] and
                (s["jump"] or w["reachable"]) and
                (w["wormhole"] if kind == "fees" else not w["visited"] and w["government"] == government) and
                (w["name"] == "Nix" if kind.startswith("reactor") else True))
            b.record["fixture"] = {key: value for key, value in s.items() if key != "worlds"}
            b.record["target"] = target
            b.tap("right")
            if s["jump"]:
                b.tap("select")
            b.select(target["id"])
            chart = planes(p), pixels(p)
            b.tap("a")
            b.check()
            b.capture("review")
            expected = planes(p), pixels(p)
            b.tap("b")
            assert (planes(p), pixels(p)) == chart, "B changed chart artwork/selection"
            b.measure("a", "map", expected)
            b.tap("select")
            assert screen_lines(p)[2] == "AVG: " + target["name"], screen_lines(p)
            b.capture("prices")
            b.measure("b", "prices", expected)
            # Destination browsing changes only transient selection. Return
            # to the actual newly shown destination and recompute its bans.
            b.tap("select"); b.tap("down")
            other = b.value("target")
            b.tap("b"); b.check(); b.capture("next-destination")
            b.tap("select"); b.tap("up"); b.tap("b")
            assert b.value("target") == target["id"]
            b.check()
            assert (planes(p), pixels(p)) == expected
            b.record["checks"].append(f"Public descriptors, full commodity names, exact costs/gauge/keycaps, price return and reversible destination browse via {other}")
            if kind in ("both", "allowed"):
                b.tap("b"); b.tap("b"); b.tap("b")
                assert b.value("page") == MAP and b.value("map_local")
                b.select(target["id"])
                local = planes(p), pixels(p)
                b.tap("a"); b.check(); b.capture("from-local")
                b.tap("b")
                assert (planes(p), pixels(p)) == local
                b.tap("a"); b.check()
            if kind == "reactor-wild":
                b.tap("a"); b.check(error=11); b.capture("wild-and-reactor")
                expected = planes(p), pixels(p)
                b.tap("select"); b.tap("b")
                assert (planes(p), pixels(p)) == expected
                b.check(error=11)
            if target["status"]:
                b.tap("a")
                if "st_loop_key" in b.names and target["status"] == 10:
                    assert b.value("page") == 16
                    b.unchanged(); b.tap("b")
                b.check(); b.capture("blocked-again")
            b.unchanged()
            b.record["passive_sram_sha256"] = digest(cartridge(p))
            if not target["status"] and not kind.startswith("reactor"):
                expected_game = b.api("travel-" + str(target["id"]), b.game)
                # A remains a single confirmation even when held through
                # departure. This compares the entire existing engine state,
                # including encounters, RNG, elapsed time, fuel and debt.
                p.button_press("a"); p.tick(30, render=False); p.button_release("a")
                p.tick(1200, render=True)
                assert b.live() == expected_game, "Actual travel diverged from the unchanged engine"
                saved = cartridge(p)
                assert saved[BANK:] == raw[BANK:], "Travel wrote another career"
                assert b.api("game", saved[:BANK]) == expected_game
                b.capture("after-confirmation")
                p.stop(save=False)
                rom.with_suffix(".gbc.ram").write_bytes(saved)
                p = boot(rom); b.p = p
                b.tap("a", settle=1200)
                assert b.live() == expected_game, "Cold resume changed the committed trip"
                assert cartridge(p)[BANK:] == raw[BANK:]
                b.capture("cold-resume")
                b.record["checks"].append("Held A commits one identical full-engine voyage; four-bank isolation and cold-resumed game bytes match")
            else:
                b.tap("b"); b.tap("b")
                b.unchanged()
                b.record["checks"].append("Refusal/cancellation retains every original fee, debt, urgent-quest and reactor warning without mutation")
            b.record["result"] = "pass"
            (out / "failure.png").unlink(missing_ok=True)
        except Exception:
            b.capture("failure")
            raise
        finally:
            p.stop(save=False)
    return b.record


def main():
    cli = argparse.ArgumentParser()
    cli.add_argument("rom", type=Path)
    cli.add_argument("planner", type=Path)
    cli.add_argument("--output", type=Path, required=True)
    cli.add_argument("--integrated", action="store_true")
    cli.add_argument("--case", action="append")
    args = cli.parse_args()
    args.rom, args.planner, args.output = (path.resolve() for path in (args.rom, args.planner, args.output))
    cases = CASES | (INTEGRATED_CASES if args.integrated else {})
    if args.case:
        assert set(args.case) <= cases.keys(), args.case
        cases = {key: cases[key] for key in args.case}
    report = {"rom_sha256": digest(args.rom.read_bytes()), "double_speed": EXPECT_FAST, "cases": {}}
    for kind, government in cases.items():
        report["cases"][kind] = run(args, kind, government)
        print(f"PASS {kind}: {report['cases'][kind]['entry_frames']}", flush=True)
    if args.integrated and not args.case:
        from emulator_pod import run as check_pod_landing
        check_pod_landing(args.rom, args.planner)
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(f"PASS: {len(cases)} native destination reviews; exact public baselines/market bans, fees and warnings, controls, travel and SRAM", flush=True)


if __name__ == "__main__":
    main()
