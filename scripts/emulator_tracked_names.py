#!/usr/bin/env python3
"""Full objective names on the actual Galaxy, Tech and Local maps.

The integrated fixture generates the two reported legacy surveys through the
real archived ending, offer, paid newspaper and acceptance APIs. The ordinary
fixtures accept/complete a generated medicine mission through campaign APIs.
Only the controller changes tracking; no live WRAM/SRAM writes or patched
saves. Optional --baseline compares the exact previous ROM outside row 1 and
measures identical transitions without changing existing response budgets.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (boot, font_preview_data, glyph_address,
                                 press, screen_lines, title_state)
from emulator_interrupted_save import BANK, cartridge
from emulator_local_chart_latency import local_rows, LOCAL_ROUTE_FOOTER
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

HUB, MAP, WARP, REPORT, LOG = 1, 4, 5, 30, 34
NO_WORLD = 120


def digest(data):
    return hashlib.sha256(data).hexdigest()


def tracked_row(name, distance):
    left, right = "T: " + name, f"{distance} pc"
    assert len(left) + 1 + len(right) <= 20, (name, distance)
    return left.ljust(20 - len(right)) + right


def catalog_check(planner):
    catalog = json.loads(subprocess.check_output([str(planner), "--tracked-names-catalog"]))
    assert len(catalog) == len(set(catalog)) == NO_WORLD
    assert max(map(len, catalog)) == 10 and "Tarchannen" in catalog
    for name in catalog:
        for distance in (0, 9, 10, 99, 100, 187):
            row = tracked_row(name, distance)
            assert len(row) == 20 and row.startswith("T: " + name)
            assert row[3 + len(name)] == " " and row.endswith(f"{distance} pc")
    return {"worlds": len(catalog), "maximum_name_cells": max(map(len, catalog)),
            "checked_distance_boundaries": [0, 9, 10, 99, 100, 187],
            "minimum_separator_cells": 1}


class Names:
    def __init__(self, args, rom, p, raw, output, baseline):
        self.args, self.rom, self.p, self.raw = args, rom, p, raw
        self.output, self.baseline = output, baseline
        self.names = symbols(rom.with_suffix(".noi"))
        self.state = json.loads(self.api("state"))
        self.game = self.api("game")
        self.tracked = self.state["tracked"]
        if self.tracked == NO_WORLD and self.state["pin"]:
            # The normal controller resolves a legitimately completed pin at
            # Continue. Account for that existing normalization, not a write.
            expected = bytearray(self.game)
            expected[self.state["pin_offset"]] = 0
            self.game = bytes(expected)
        self.calls = []
        for name in ("st_draw_galaxy_map_mode", "st_move_galaxy_target",
                     "st_draw_local_chart", "st_move_local_target"):
            bank, address = self.names[name]
            p.hook_register(bank, address, self.calls.append, name)
        self.record = {"fixture_sha256": digest(raw), "fixture": self.state,
                       "metrics": {}, "captures": [], "checks": [], "outside_header": {}}

    def api(self, command):
        return subprocess.check_output([str(self.args.planner), "--tracked-names-" + command],
                                       input=self.raw[:BANK])

    def value(self, field):
        address = self.names["st_main_" + field][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def unchanged(self):
        address = self.names["st_main_game"][1]
        assert game_bytes(self.p, address, len(self.game)) == self.game, "Game/RNG changed"
        assert cartridge(self.p) == self.raw, "Navigation changed one of the four SRAM banks"
        assert_speed(self.p)
        assert (self.p.memory[0xff70] & 7) <= 1
        assert not self.p.memory[0xff4f] & 1

    def tap(self, key, settle=40):
        press(self.p, key, settle=settle)
        self.unchanged()

    def display(self):
        return planes(self.p), pixels(self.p), bytes(self.p.memory[0xfe00:0xfea0]) if self.value("map_local") else b""

    def measure(self, key, label, budget):
        seen = [self.display()]
        self.p.button_press(key)
        try:
            for frame in range(1, 81):
                self.p.tick(1, render=True)
                if frame == 2:
                    self.p.button_release(key)
                seen.append(self.display())
        finally:
            self.p.button_release(key)
        final = seen[-1]
        assert final != seen[0], (label, "expected a visible transition")
        elapsed = max(i + 1 for i, image in enumerate(seen) if image != final)
        assert elapsed <= budget, (label, elapsed, budget)
        self.record["metrics"][label] = elapsed
        self.unchanged()
        return elapsed

    def header(self, local=False):
        expected = None
        if self.tracked < NO_WORLD:
            world = self.state["worlds"][self.tracked]
            name, distance = world["name"], world["distance"]
            expected = tracked_row(name, distance)
            if self.baseline:
                # Explicit negative control: demand the previous broken layout,
                # never accept a truncated name in the candidate cartridge.
                old = list(("Goal: " + name if local else self.state["worlds"][self.state["current"]]["name"]).ljust(20))
                start, right = (14, f"{distance} pc") if local else (11, "T:" + name)
                old[start:min(20, start + len(right))] = right[:20 - start]
                expected = "".join(old[:20])
        elif not local:
            expected = self.state["worlds"][self.state["current"]]["name"].ljust(20)
        if expected is not None:
            thin = 0 if not local or os.environ.get("ST_LOCAL_RESIDENT_FONT_TEST") == "1" else 96
            tiles = [thin + ord(c) - 32 for c in expected]
            if local and thin:
                # The blank gap comes from the row clear, not the thin font.
                left = ("Goal: " if self.baseline else "T: ") + world["name"]
                end = 14 if self.baseline else 20 - len(f"{world['distance']} pc")
                tiles[len(left):end] = [0] * max(0, end - len(left))
            actual = bytes(self.p.memory[0, 0x9820:0x9834])
            assert actual == bytes(tiles), (expected, actual, tiles, screen_lines(self.p))
            attrs = bytes(self.p.memory[1, 0x9820:0x9834])
            expected_attrs = bytes([4 if local else 7]) * 20 if self.tracked < NO_WORLD else bytes(20)
            if self.baseline and self.tracked < NO_WORLD and not local:
                expected_attrs = bytes(11) + bytes([7]) * 9
            assert attrs == expected_attrs, (expected, attrs, expected_attrs)
            body, _ = font_preview_data()
            for char, tile in zip(expected, tiles):
                if char == " ":
                    continue
                offset = 16 * (ord(char) - 32)
                address = glyph_address(self.p, tile)
                assert bytes(self.p.memory[0, address:address + 16]) == body[offset:offset + 16], char
        else:
            # Untracking restores Local's existing public technology legend.
            assert local_rows(self.p)[1].startswith("Tech 01234567"), local_rows(self.p)
        assert self.value("tracked_world") == self.tracked

    def map(self, mode):
        assert self.value("page") == MAP
        local = mode == "local"
        assert self.value("map_local") == int(local)
        self.header(local)
        rows = local_rows(self.p) if local else screen_lines(self.p)
        selected = self.value("target")
        world = self.state["worlds"][selected]
        assert world["reachable"], (selected, world)
        if local:
            assert rows[0].startswith("NAV / LOCAL"), rows
            left = ("*" if selected in self.state["known"] else "") + world["name"]
            right = f"WH {world['fee']}cr" if world["wormhole"] else f"{world['distance']}pc {self.state['fuel'] - world['distance']}L"
            assert rows[15] == left.ljust(11) + right, (selected, rows)
            assert rows[17] == ("U/D Pick A:Go B:Port" if self.baseline else LOCAL_ROUTE_FOOTER), rows
        else:
            assert rows[2] == ("TECH LEVEL SEL: View" if mode == "tech" else "GALAXY MAP SEL: View"), rows
            assert rows[14] == world["name"] + (f" T{world['tech']}" if mode == "tech" else ""), rows
            expected = f"Wormhole: {world['fee']} cr" if world["wormhole"] else f"Fuel:{world['distance']}  Left:{self.state['fuel'] - world['distance']}"
            assert rows[15] == expected, (expected, rows)
            # Existing marker priority: selected wins, tracked gold remains at
            # every other known cell except the current-port cell.
            if self.tracked < NO_WORLD:
                goal = self.state["worlds"][self.tracked]
                home = self.state["worlds"][self.state["current"]]
                cell = goal["column"], goal["row"]
                if cell not in ((world["column"], world["row"]), (home["column"], home["row"])):
                    x, y = cell
                    assert self.p.memory[0, 0x9800 + y * 32 + x] == 225, (cell, rows)
        self.unchanged()

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.output / (label + ".png")
        self.p.screen.image.save(path)
        self.record["captures"].append({"file": path.name, "sha256": digest(path.read_bytes()),
            "screen": local_rows(self.p) if self.value("map_local") else screen_lines(self.p)})
        tilemap, attrs = (bytearray(p) for p in planes(self.p))
        tilemap[32:52] = attrs[32:52] = bytes(20)
        image = bytearray(pixels(self.p))
        image[8 * 160 * 3:16 * 160 * 3] = bytes(8 * 160 * 3)
        oam = bytes(self.p.memory[0xfe00:0xfea0]) if self.value("map_local") else b""
        self.record["outside_header"][label] = digest(tilemap + attrs + image + oam)

    def cursor(self, mode):
        before, header = self.display(), bytes(self.p.memory[0, 0x9820:0x9834])
        start = len(self.calls)
        self.measure("down", mode + "_cursor_frames", 12 if mode == "tech" else 8)
        expected = "st_move_local_target" if mode == "local" else "st_move_galaxy_target"
        assert self.calls[start:] == [expected], (mode, self.calls[start:])
        self.map(mode)
        assert bytes(self.p.memory[0, 0x9820:0x9834]) == header
        self.capture(mode + "-cursor")
        self.tap("up")
        self.map(mode)
        assert self.display() == before, (mode, "cursor reversal changed map")

    def open_log(self):
        assert self.value("page") == HUB
        self.tap("select"); self.tap("right")
        assert self.value("page") == LOG
        if self.tracked < NO_WORLD:
            name = self.state["worlds"][self.tracked]["name"]
            assert any(name in row for row in screen_lines(self.p)), screen_lines(self.p)
            assert screen_lines(self.p)[17] == "A: Untrack B: Back"

    def close_log(self):
        # After a tracking change the chart worker can briefly select
        # scratch WRAM. Check bank 1 after the report has settled.
        self.tap("b", settle=65); assert self.value("page") == REPORT
        self.tap("b"); assert self.value("page") == HUB

    def toggle(self):
        expected = bytearray(self.game)
        offset = self.state["pin_offset"]
        expected[offset] = 0 if expected[offset] else self.state["pin"]
        self.tracked = self.state["tracked"] if expected[offset] else NO_WORLD
        self.game = bytes(expected)
        self.tap("a")
        assert screen_lines(self.p)[17] == ("A: Track B: Back" if not expected[offset] else "A: Untrack B: Back")


def exercise(args, rom, kind, output, baseline=False):
    output.mkdir(parents=True, exist_ok=True)
    raw = subprocess.check_output([str(args.planner), "--tracked-names-" + kind])
    assert len(raw) == 4 * BANK and all(any(raw[i * BANK:(i + 1) * BANK]) for i in range(4))
    with TemporaryDirectory(prefix="starport-tracked-names-") as temp:
        local = Path(temp) / "names.gbc"
        shutil.copyfile(rom, local)
        local.with_suffix(".gbc.ram").write_bytes(raw)
        test = Names(args, rom, boot(local), raw, output, baseline)
        p = test.p
        try:
            assert title_state(p) == "active"
            test.tap("a", 1200)
            assert test.value("page") == HUB
            if kind in ("omphalos", "courteney"):
                target, home, distance = ("Omphalos", "Nelvana", 8) if kind == "omphalos" else ("Courteney", "Hades", 7)
                state, worlds = test.state, test.state["worlds"]
                assert worlds[state["current"]]["name"] == home
                assert worlds[state["tracked"]]["name"] == target
                assert worlds[state["tracked"]]["distance"] == distance
                assert state["survey"] == {"phase": 2, "read": 1, "origin": state["current"],
                    "target": state["tracked"], "paid": 0, "captain": "MIRA VOSS"}
                if kind == "courteney":
                    assert worlds[state["next"]]["name"] == "Odet"
            test.open_log(); test.capture("quest-log"); test.close_log()
            test.measure("right", "galaxy_entry_frames", 16)
            test.map("galaxy"); test.capture("galaxy")
            test.cursor("galaxy")
            test.measure("select", "tech_entry_frames", 18)
            test.map("tech"); test.capture("tech")
            test.cursor("tech")
            galaxy = test.display()
            test.measure("start", "local_entry_frames", 18)
            test.map("local"); test.capture("local")
            test.cursor("local")
            local_view = test.display()
            test.tap("a")
            assert test.value("page") == WARP
            assert screen_lines(p)[3] == "Target: " + test.state["worlds"][test.value("target")]["name"]
            test.tap("b"); test.map("local")
            assert test.display() == local_view, "Voyage Back changed local chart"
            test.measure("start", "tech_return_frames", 18)
            test.map("tech")
            assert test.display() == galaxy, "Scale round trip changed map"
            test.tap("select")
            if args.integrated:
                # The existing Explore view stays in its normal cycle.
                test.tap("select")
            test.map("galaxy"); test.capture("galaxy-cycle")
            test.tap("b")
            if test.state["tracked"] < NO_WORLD:
                test.open_log(); test.toggle(); test.close_log()
                test.tap("right"); test.map("galaxy"); test.capture("untracked-galaxy")
                test.tap("select"); test.map("tech"); test.capture("untracked-tech")
                test.tap("start"); test.map("local"); test.capture("untracked-local")
                test.tap("b")
                test.open_log(); test.toggle(); test.close_log()
                test.tap("right"); test.map("galaxy"); test.capture("retracked-galaxy")
                test.tap("b")
            test.unchanged()
            test.record["checks"] = ["complete catalog names and separating blank cell",
                "thin native glyphs and Navigator palette ownership", "selected route and tracked objective are independent",
                "cursor-only publication, marker priority and reversible scale/view changes",
                "unchanged fuel and fee fields; ordinary voyage confirmation and Back",
                "untracked/stale origin restoration", "all four SRAM banks unchanged",
                "game/RNG unchanged apart from explicit tracking and existing stale-pin normalization"]
            test.record["final_sram_sha256"] = digest(cartridge(p))
            (output / "failure.png").unlink(missing_ok=True)
            (output / "report.json").write_text(json.dumps(test.record, indent=2) + "\n")
            print("PASS", kind, "baseline" if baseline else "candidate", test.record["metrics"], flush=True)
            return test.record
        except BaseException:
            p.screen.image.save(output / "failure.png")
            raise
        finally:
            p.stop(save=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--integrated", action="store_true")
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    # This suite targets the production resident-font profile. Keep an
    # explicit override for a diagnostic cartridge with the older tile base.
    os.environ.setdefault("ST_LOCAL_RESIDENT_FONT_TEST", "1")
    args.rom, args.planner = args.rom.resolve(), args.planner.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    report = {"rom_sha256": digest(args.rom.read_bytes()), "clock": "double" if EXPECT_FAST else "loading-only",
              "catalog": catalog_check(args.planner), "cases": {}}
    for kind in ["classic", "untracked", "stale"] + (["omphalos", "courteney"] if args.integrated else []):
        before = exercise(args, args.baseline.resolve(), kind, args.output / (kind + "-baseline"), True) if args.baseline else None
        current = exercise(args, args.rom, kind, args.output / kind)
        if before is not None:
            assert current["fixture_sha256"] == before["fixture_sha256"]
            assert current["outside_header"] == before["outside_header"], (kind, "pixels/maps/OAM changed outside header")
            for label, elapsed in current["metrics"].items():
                assert elapsed <= before["metrics"][label] + 1, (kind, label, elapsed, before["metrics"][label])
            current["baseline_metrics"] = before["metrics"]
        report["cases"][kind] = current
    if args.baseline:
        report["baseline_sha256"] = digest(args.baseline.read_bytes())
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(f"PASS: {len(report['cases'])} native tracked-name cases; 120 catalog names; all SRAM banks unchanged", flush=True)


if __name__ == "__main__":
    main()
