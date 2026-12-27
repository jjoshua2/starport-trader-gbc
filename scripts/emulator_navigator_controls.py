#!/usr/bin/env python3
"""Actual Navigator action caps, preview semantics and unchanged chart updates.

ROM PLANNER --output DIR [--integrated] [--baseline ROM] uses the existing
generated route, wormhole, accepted-quest, depleted-fuel and earned-singularity
fixtures. There are no live game/save writes. The paired comparison permits
only row 17 and the chart's two new, independently verified BG0 cap patterns.
All other map cells, attributes, tile patterns, native pixels and OAM match.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, WorkerBankGuard, assert_speed
from emulator_defeat_test import (boot, font_preview_data, glyph_address,
                                 press, screen_lines, trade_panel_data)
from emulator_interrupted_save import BANK, cartridge
from emulator_local_chart_latency import local_rows, LOCAL_ROUTE_FOOTER
from emulator_local_multislice import protected
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

HUB, MAP, WARP, REPORT, LOG, AVERAGE = 1, 4, 5, 30, 34, 37
FIXTURES = {"route": "--average-browse-route", "quest": "--quest-nav-route",
            "wormhole": "--average-browse-wormhole", "no-route": "--departure-low-fuel",
            "singularity": "--average-browse-singularity", "network": "--quest-nav-network"}
CALLS = ("st_draw_galaxy_map_mode", "st_move_galaxy_target", "st_draw_local_chart",
         "st_move_local_target", "st_ui_load_caps_at", "st_ui_action_footer",
         "st_local_cache_try_dma", "st_local_cache_seal")


def digest(data):
    return hashlib.sha256(data).hexdigest()


class Controls:
    def __init__(self, args, rom, p, raw, output, baseline):
        self.args, self.rom, self.p, self.raw = args, rom, p, raw
        self.output, self.baseline = output, baseline
        self.names = symbols(rom.with_suffix(".noi"))
        self.game = self.api("--tracked-names-game")
        self.state = json.loads(self.api("--tracked-names-state"))
        self.quest = json.loads(self.api("--quest-nav-state"))
        self.calls = []
        self.worker = None
        for name in CALLS:
            if name not in self.names:
                assert baseline and name == "st_ui_load_caps_at", name
                continue
            bank, address = self.names[name]
            p.hook_register(bank, address, self.calls.append, name)
        self.record = {"fixture_sha256": digest(raw), "current": self.state["current"],
                       "known": self.state["known"], "metrics": {}, "captures": [],
                       "outside_footer": {}, "checks": []}

    def api(self, flag):
        return subprocess.check_output([str(self.args.planner), flag], input=self.raw[:BANK])

    def value(self, field):
        address = self.names["st_main_" + field][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def unchanged(self):
        address = self.names["st_main_game"][1]
        assert game_bytes(self.p, address, len(self.game)) == self.game, "Game/RNG changed"
        assert cartridge(self.p) == self.raw, "Navigation wrote one of the four SRAM banks"
        assert_speed(self.p)
        assert not self.p.memory[0xff4f] & 1
        if self.worker is not None:
            self.worker.verify_sample()
        else:
            assert (self.p.memory[0xff70] & 7) <= 1

    def tap(self, key, settle=40):
        press(self.p, key, settle=settle)
        self.unchanged()

    def display(self):
        return planes(self.p), pixels(self.p), bytes(self.p.memory[0xfe00:0xfea0])

    def foreground_since(self, start):
        # The existing idle worker can seal its private cache while a
        # completed screen is held for measurement. That is not a redraw.
        return [name for name in self.calls[start:] if name != "st_local_cache_seal"]

    def measure(self, key, label, budget=18):
        seen = [self.display()]
        self.p.button_press(key)
        try:
            # Match Quest Navigator. Measure the complete redraw and settled
            # OAM before the optional route light begins at idle tick 104.
            for frame in range(1, 81):
                self.p.tick(1, render=True)
                if frame == 2:
                    self.p.button_release(key)
                seen.append(self.display())
        finally:
            self.p.button_release(key)
        final = seen[-1]
        assert final != seen[0], (label, "no transition")
        elapsed = max(i + 1 for i, image in enumerate(seen) if image != final)
        assert elapsed <= budget, (label, elapsed, budget)
        self.record["metrics"][label] = elapsed
        self.unchanged()
        return elapsed

    def local_caps(self, valid):
        p = self.p
        _, caps = trade_panel_data()
        assert not p.memory[0xff40] & 0x10, "Local must use signed BG addressing"
        assert glyph_address(p, 225) == 0x8e10
        assert bytes(p.memory[0, 0x8e10:0x8e30]) == caps
        expected = bytearray(20)
        thin = 0 if os.environ["ST_LOCAL_RESIDENT_FONT_TEST"] == "1" else 96
        if valid:
            expected[0] = 225
            expected[2:7] = bytes(thin + ord(c) - 32 for c in "Route")
            expected[8:13] = bytes(thin + ord(c) - 32 for c in "Up/Dn")
        elif "st_loop_key" in self.names:
            expected[0] = 225
            expected[2:8] = bytes(thin + ord(c) - 32 for c in "Refuel")
        expected[14] = 226
        expected[16:20] = bytes(thin + ord(c) - 32 for c in "Back")
        assert bytes(p.memory[0, 0x9a20:0x9a34]) == expected
        assert bytes(p.memory[1, 0x9a20:0x9a34]) == bytes([2]) * 20
        body, heading = font_preview_data()
        # Both fonts, all eight technology digits and the chart's OBJ slots
        # retain independent allocations. The complete pattern comparison
        # below also covers raster, cursor/reticle and marker data.
        for i in range(95):
            address = glyph_address(p, thin + i)
            assert bytes(p.memory[0, address:address + 16]) == body[i * 16:(i + 1) * 16], i
        assert bytes(p.memory[0, glyph_address(p, 191):glyph_address(p, 217)]) == heading[:26 * 16]
        image = p.screen.image.convert("RGB")
        for x in (0, 14) if valid else (14,):
            crop = image.crop((x * 8, 136, (x + 1) * 8, 144))
            assert len(crop.getcolors()) >= 2, (x, "blank control cap")
            assert max(sum(c) for _, c in crop.getcolors()) - min(sum(c) for _, c in crop.getcolors()) >= 300

    def map(self, mode):
        assert self.value("page") == MAP
        local = mode == "local"
        assert bool(self.value("map_local")) == local
        selected = self.value("target")
        world = self.state["worlds"][selected]
        valid = selected != self.state["current"] and (self.value("jump_mode") or world["reachable"])
        known = selected in self.state["known"]
        rows = local_rows(self.p) if local else screen_lines(self.p)
        if local:
            assert rows[0].startswith("NAV / LOCAL"), rows
            expected = ("U/D Pick A:Go B:Port" if valid else "B: PORT") if self.baseline else (LOCAL_ROUTE_FOOTER if valid else "B: Back")
            if not valid and "st_loop_key" in self.names:
                expected = "A: Refuel B: Back"
            assert rows[17] == expected, rows
            if not self.baseline:
                self.local_caps(valid)
            if valid:
                left = ("*" if known else "") + world["name"]
                right = f"WH {world['fee']}cr" if world["wormhole"] else f"{world['distance']}pc {self.state['fuel'] - world['distance']}L"
                assert rows[15] == left.ljust(11) + right, rows
                assert rows[16].startswith(f"T{world['tech']} "), rows
        else:
            if mode == "explore":
                assert "EXPLORE SEL:VIEW" in rows, rows
            elif mode == "tech":
                assert rows[2] == "TECH LEVEL SEL: View", rows
            elif mode == "jump":
                assert self.value("jump_mode") and rows[15] == "Free single-use jump", rows
            else:
                assert rows[2] == "GALAXY MAP SEL: View", rows
            expected = "A: Service B: Back" if "st_loop_key" in self.names else "B: Back"
            if valid:
                verb = ("Jump" if self.value("jump_mode") else "Warp") if self.baseline else "Route"
                expected = f"A: {verb}" + (" Quest" if known and mode != "explore" else "") + " B: Back"
            assert rows[17] == expected, rows
            if mode != "explore" and valid:
                assert rows[14] == world["name"] + (f" T{world['tech']}" if mode == "tech" else ""), rows
                expected_cost = "Free single-use jump" if self.value("jump_mode") else f"Wormhole: {world['fee']} cr" if world["wormhole"] else f"Fuel:{world['distance']}  Left:{self.state['fuel'] - world['distance']}"
                assert rows[15] == expected_cost, rows
                if self.state["known"]:
                    column = 7 if self.baseline else 8
                    expected_flag = "Quest" if known else "     "
                    offset = 0x9a20 + column
                    assert bytes(self.p.memory[0, offset:offset + 5]) == bytes(ord(c) - 32 for c in expected_flag)
                    assert bytes(self.p.memory[1, offset:offset + 5]) == bytes([7]) * 5
        self.unchanged()
        return valid

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.output / (label + ".png")
        assert label not in self.record["outside_footer"]
        self.p.screen.image.save(path)
        ids, attrs = (bytearray(data) for data in planes(self.p))
        ids[17 * 32:17 * 32 + 20] = attrs[17 * 32:17 * 32 + 20] = bytes(20)
        patterns = [bytearray(self.p.memory[bank, 0x8000:0x9800]) for bank in (0, 1)]
        patterns[0][0xe10:0xe30] = bytes(32)  # Exactly the independently checked 225/226 cap allocation.
        visible = bytearray()
        for y in range(17):
            for x in range(20):
                at = y * 32 + x
                address = glyph_address(self.p, ids[at])
                visible.extend(self.p.memory[(attrs[at] >> 3) & 1, address:address + 16])
        self.record["outside_footer"][label] = {
            "tilemap": digest(ids), "attributes": digest(attrs),
            "bg0_patterns_except_caps": digest(patterns[0]), "bg1_patterns": digest(patterns[1]),
            "referenced_patterns": digest(visible),
            "native_rgb": digest(pixels(self.p)[:160 * 136 * 3]),
            "oam": digest(bytes(self.p.memory[0xfe00:0xfea0]))}
        rows = local_rows(self.p) if self.value("page") == MAP and self.value("map_local") else screen_lines(self.p)
        self.record["captures"].append({"file": path.name, "sha256": digest(path.read_bytes()), "screen": rows})

    def enter_local(self, key, label, budget=18):
        before = len(self.calls)
        self.measure(key, label + "_entry_frames", budget)
        calls = self.calls[before:]
        assert calls.count("st_draw_local_chart") == calls.count("st_move_local_target") == 1, calls
        assert "st_ui_action_footer" not in calls, calls
        assert calls.count("st_ui_load_caps_at") == int(not self.baseline), calls
        self.map("local"); self.capture(label)

    def cursor(self, mode, label):
        before, start, target = self.display(), len(self.calls), self.value("target")
        self.measure("down", label + "_cursor_frames", 12 if mode == "tech" else 8)
        assert self.value("target") != target
        expected = "st_move_local_target" if mode == "local" else "st_move_galaxy_target"
        assert self.foreground_since(start) == [expected], (label, self.calls[start:])
        self.map(mode); self.capture(label + "-cursor")
        self.tap("up"); self.map(mode)
        assert self.display() == before, (label, "cursor reversal changed completed scene")

    def review(self, mode, label, footer="A: Warp B: Back", average=False):
        before, target = self.display(), self.value("target")
        self.tap("a")
        assert self.value("page") == WARP and self.value("target") == target
        rows = screen_lines(self.p)
        assert rows[3] == "Target: " + self.state["worlds"][target]["name"] and rows[17] == footer, rows
        self.capture(label)
        if average:
            self.tap("select"); assert self.value("page") == AVERAGE
            assert screen_lines(self.p)[2] == "AVG: " + self.state["worlds"][target]["name"]
            self.capture(label + "-prices")
            self.tap("b"); assert self.value("page") == WARP
        self.tap("b"); self.map(mode)
        assert self.display() == before, (label, "Cancel changed chart or controls")


@contextmanager
def session(args, rom, kind, output, baseline, settle=1200):
    output.mkdir(parents=True, exist_ok=True)
    raw = subprocess.check_output([str(args.planner), FIXTURES[kind]])
    assert len(raw) == 4 * BANK and all(any(raw[i * BANK:(i + 1) * BANK]) for i in range(4))
    with TemporaryDirectory(prefix="starport-navigator-controls-") as temp:
        local = Path(temp) / "controls.gbc"
        shutil.copyfile(rom, local); local.with_suffix(".gbc.ram").write_bytes(raw)
        test = Controls(args, rom, boot(local), raw, output, baseline)
        try:
            # Early entry deliberately interrupts chart preparation. The
            # frame can end inside its private WRAM copy. Check the real
            # slice exit and audio boundary without delaying the input.
            if settle < 1200:
                test.worker = WorkerBankGuard(test.p, test.names)
            test.tap("a", settle)
            assert test.value("page") == HUB, screen_lines(test.p)
            yield test
            if test.worker is not None:
                test.worker.finish()
                assert (test.p.memory[0xff70] & 7) <= 1
        except BaseException:
            test.p.screen.image.save(output / "failure.png")
            raise
        else:
            (output / "failure.png").unlink(missing_ok=True)
        finally:
            test.p.stop(save=False)


def route(test):
    test.measure("right", "galaxy_entry_frames", 16); test.map("galaxy"); test.capture("galaxy")
    test.cursor("galaxy", "galaxy")
    test.review("galaxy", "galaxy-review", average=True)
    test.enter_local("start", "local")
    test.cursor("local", "local")
    test.review("local", "local-review", average=True)
    test.measure("start", "galaxy_scale_return_frames", 18); test.map("galaxy")
    test.measure("select", "tech_entry_frames", 18); test.map("tech"); test.capture("tech")
    test.cursor("tech", "tech")
    test.enter_local("start", "tech-local")
    test.tap("start"); test.map("tech")
    test.tap("select")
    if test.args.integrated:
        test.map("explore"); test.capture("explore")
        test.cursor("explore", "explore")
        test.review("explore", "explore-review")
        test.tap("select")
    test.map("galaxy"); test.capture("galaxy-cycle")
    test.tap("b"); assert test.value("page") == HUB
    test.enter_local("b", "port-local")
    test.tap("b"); assert test.value("page") == HUB
    test.record["checks"].append("Route opens review; Warp stays on confirmation; prices/cancel/view/scale and Port Back preserve the game and all four saves")


def quest(test, network=False):
    test.tap("select"); assert test.value("page") == REPORT
    test.tap("right"); assert test.value("page") == LOG
    identity = 1 if network else 2
    for _ in range(20):
        if test.value("quest_id") == identity:
            break
        test.tap("down")
    assert test.value("quest_id") == identity
    before = test.display()
    test.measure("right", "quest_entry_frames", 18)
    assert test.value("quest_map_return") == 1
    test.map("galaxy"); test.capture("quest-galaxy")
    if not network:
        # Exercise the five-cell quest flag's exact clearing on the existing
        # cursor-only path, including both boundaries after its one-cell move.
        for _ in range(120):
            test.tap("down"); test.map("galaxy")
            if test.value("target") not in test.state["known"]:
                break
        else:
            raise AssertionError("Fixture needs a reachable non-quest route")
        test.capture("quest-flag-cleared")
        test.tap("right"); test.map("galaxy"); test.capture("quest-flag-restored")
    test.enter_local("start", "quest-local")
    assert test.value("quest_map_return") == 1
    if not network:
        test.cursor("local", "quest-local")
    test.review("local", "quest-review", "A: Bank B: Back" if network else "A: Warp B: Back", average=True)
    test.tap("b"); assert test.value("page") == LOG
    assert not test.p.memory[0xff40] & 2, "Local sprites escaped onto the Quest Log"
    assert test.display()[:2] == before[:2], "Back did not restore the selected Quest Log card"
    test.tap("b"); assert test.value("page") == REPORT
    test.tap("b"); assert test.value("page") == HUB
    test.record["checks"].append("Back restores the selected Quest Log card from Local; marked/unmarked route previews and all cancellation paths are passive")


def wormhole(test):
    # Exact predecessor: this zero-fuel/loading-only fixture takes 21 frames
    # for its direct chart entry. Keep that diagnostic within one frame;
    # ordinary prepared/cursor budgets elsewhere are unchanged.
    test.enter_local("b", "wormhole-local", 18 if EXPECT_FAST else 22)
    world = test.state["worlds"][test.value("target")]
    assert world["wormhole"] and not test.state["fuel"]
    before, calls = test.display(), len(test.calls)
    for key in ("down", "up"):
        test.tap(key); assert test.display() == before and not test.foreground_since(calls)
    test.review("local", "wormhole-review", average=True)
    test.tap("start"); test.map("galaxy"); test.capture("wormhole-galaxy")
    test.tap("b"); assert test.value("page") == HUB
    test.record["checks"].append("Zero-fuel wormhole retains exact fee and preview; single-route directions perform no redraw or cap upload")


def no_route(test):
    for local in (False, True):
        if local:
            test.enter_local("b", "empty-local")
        else:
            test.measure("right", "empty_galaxy_entry_frames", 18)
            test.map("galaxy"); test.capture("empty-galaxy")
        before, start = test.display(), len(test.calls)
        shortcut = "st_loop_key" in test.names
        for key in ("up", "down", "left", "right") + (() if shortcut else ("a",)):
            test.tap(key)
            assert test.display() == before and not test.foreground_since(start), (key, "Disabled navigation redrew")
            assert test.value("page") == MAP
        if shortcut:
            test.tap("a"); assert test.value("page") == 44 and test.value("service_choice") == 0
            test.unchanged(); test.tap("b"); test.map("local" if local else "galaxy")
        test.tap("b"); assert test.value("page") == HUB
    test.record["checks"].append("No route preserves disabled navigation and supports cancel from the fuel quote")


def singularity(test):
    test.tap("right"); test.tap("select")
    test.map("jump"); test.capture("singularity")
    test.cursor("jump", "singularity")
    test.tap("right"); test.map("jump"); test.capture("singularity-ten-worlds")
    test.review("jump", "singularity-review", "A: Jump B: Back", average=True)
    test.tap("b"); assert test.value("page") == HUB
    test.record["checks"].append("Earned singularity selection advertises Route; only the unchanged confirmation advertises Jump; cancellation does not consume it")


def exercise(args, rom, kind, output, baseline=False):
    with session(args, rom, kind, output, baseline) as test:
        if kind == "network":
            quest(test, True)
        else:
            {"route": route, "quest": quest, "wormhole": wormhole,
             "no-route": no_route, "singularity": singularity}[kind](test)
        test.unchanged()
        record = test.record
    if kind == "route":
        record["early_entry"] = {}
        # On the exact loading-only predecessor Continue is still turbo and
        # painting the port at frame 12; frame 16 is the first sampled complete
        # normal-speed port. Double-speed Continue is already ready at 12.
        for delay in ((12 if EXPECT_FAST else 16), 30, 82, 240):
            with session(args, rom, kind, output / f"early-{delay}", baseline, delay - 2) as test:
                guard = protected(test.p)
                phase = test.names["st_local_precache_phase"][1]
                requested = test.p.memory[1, phase] if phase >= 0xd000 else test.p.memory[phase]
                test.enter_local("b", "early-local", 159)
                assert protected(test.p) == guard, "Chart touched reserved WRAM"
                early, prepared = test.record["outside_footer"]["early-local"], record["outside_footer"]["port-local"]
                # Different page histories may leave unused tile slots behind.
                # Keep the full patterns strict in the same-history ROM pair;
                # compare all scene planes, referenced patterns and OAM here.
                assert all(early[key] == prepared[key] for key in ("tilemap", "attributes", "referenced_patterns", "native_rgb", "oam")), "Early entry differs from fully prepared native scene"
                record["metrics"][f"early_{delay}_entry_frames"] = test.record["metrics"]["early-local_entry_frames"]
                record["early_entry"][str(delay)] = {"requested_phase": requested,
                    "caps_uploaded": test.calls.count("st_ui_load_caps_at"),
                    "cache_dma_attempts": test.calls.count("st_local_cache_try_dma")}
        record["checks"].append("Cold, partially prepared and ready Local entries match the complete settled native scene and retain reserved WRAM")
    (output / "report.json").write_text(json.dumps(record, indent=2) + "\n")
    print("PASS", kind, "baseline" if baseline else "candidate", record["metrics"], flush=True)
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path); parser.add_argument("planner", type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--integrated", action="store_true")
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    # This is a production control gate. Diagnostic-font callers can still
    # request the legacy allocation explicitly; workflows need only clock ENV.
    os.environ.setdefault("ST_LOCAL_RESIDENT_FONT_TEST", "1")
    args.rom, args.planner, args.output = args.rom.resolve(), args.planner.resolve(), args.output.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    report = {"rom_sha256": digest(args.rom.read_bytes()), "always_double_speed": EXPECT_FAST,
              "cap_tiles": [225, 226], "case_count": 6 if args.integrated else 5, "cases": {}}
    for kind in list(FIXTURES)[:5] + (["network"] if args.integrated else []):
        before = exercise(args, args.baseline.resolve(), kind, args.output / (kind + "-baseline"), True) if args.baseline else None
        current = exercise(args, args.rom, kind, args.output / kind)
        if before:
            assert current["fixture_sha256"] == before["fixture_sha256"]
            assert current["outside_footer"] == before["outside_footer"], (kind, "A scene changed outside the footer/cap allocation", current["outside_footer"], before["outside_footer"])
            assert current["metrics"].keys() == before["metrics"].keys()
            for label, value in current["metrics"].items():
                # The established same-clock chart gate allows one frame of
                # input/VBlank phase variation, with unchanged absolute gates.
                assert value <= before["metrics"][label] + 1, (kind, label, value, before["metrics"][label])
            current["baseline_metrics"] = before["metrics"]
        report["cases"][kind] = current
    if args.baseline:
        report["baseline_sha256"] = digest(args.baseline.read_bytes())
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print("PASS: native action caps, route review/Back semantics, all save banks, exact chart output and response budgets", flush=True)


if __name__ == "__main__":
    main()
