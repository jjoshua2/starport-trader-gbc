#!/usr/bin/env python3
"""Check Average Prices destination browsing on the actual cartridge.

Use the planner matching the ROM's current save codec. --expect-baseline
records the old 13-press Exo/Japori/Utopia route and ignored direct directions.
Candidate acceptance compares that route with five actual controller presses,
then checks complete prices, navigation modes, eligibility and warning scope.
No live game, controller, WRAM or SRAM state is patched.
"""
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
from emulator_defeat_test import boot, press, read_console_span, screen_lines
from emulator_interrupted_save import BANK, cartridge
from emulator_menu_clear_latency import capture as display
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
HUB, MAP, WARP, AVERAGE = 1, 4, 5, 37
SETTLE = 80
RESOURCES = ("Nothing special", "Mineral rich", "Mineral poor", "Desert", "Sweetwater oceans",
             "Rich soil", "Poor soil", "Rich fauna", "Lifeless", "Weird mushrooms",
             "Special herbs", "Artistic populace", "Warlike populace")


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


class Browse:
    def __init__(self, p, names, initial, oracle, game, output, baseline):
        self.p, self.names, self.initial, self.oracle = p, names, initial, oracle
        self.game, self.output, self.baseline = game, output, baseline
        self.record = {"fixture_sha256": hashlib.sha256(initial).hexdigest(), "fixture": oracle,
                       "captures": [], "checks": []}
        self.mode = 0

    def value(self, field):
        address = self.names["st_main_" + field][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def tap(self, key):
        press(self.p, key, settle=SETTLE)
        assert_speed(self.p)

    def chord(self, *keys):
        for key in keys:
            self.p.button_press(key)
        self.p.tick(2)
        for key in keys:
            self.p.button_release(key)
        self.p.tick(SETTLE)
        assert_speed(self.p)

    def unchanged(self):
        expected = bytearray(self.game)
        at = self.oracle["preferences_offset"]
        preference = (self.oracle["preferences"] & ~256) | (256 if self.mode else 0)
        expected[at:at + 2] = preference.to_bytes(2, "little")
        address = self.names["st_main_game"][1]
        assert game_bytes(self.p, address, len(expected)) == expected, "Browsing changed game/RNG"
        assert cartridge(self.p) == self.initial, "Browsing wrote SRAM"

    def save_capture(self, label):
        self.p.tick(1, render=True)
        path = self.output / (label + ".png")
        self.p.screen.image.save(path)
        self.record["captures"].append({"file": path.name, "sha256": sha256(path),
                                         "screen": screen_lines(self.p)})

    def eligible(self):
        return [w["id"] for w in self.oracle["worlds"] if
                (w["id"] != self.oracle["current"] if self.value("jump_mode") else w["reachable"])]

    def next(self, key):
        worlds = self.eligible()
        return worlds[(worlds.index(self.value("target")) + (1 if key == "down" else -1)) % len(worlds)]

    def price(self, target=None):
        target = self.value("target") if target is None else target
        rows, world = screen_lines(self.p), self.oracle["worlds"][target]
        assert self.value("page") == AVERAGE and self.value("target") == target, rows
        assert self.value("average_difference") == self.mode
        assert rows[0] == "PRICE COMPARISON" and rows[2] == "AVG: " + world["name"], rows
        assert read_console_span(self.p, 1, 0, 10).strip() == self.oracle["worlds"][self.oracle["current"]]["name"], rows
        assert read_console_span(self.p, 1, 11, 9) == (" " * 9 if self.baseline else "U/D:World"), rows
        resource = "R: " + RESOURCES[world["resource"]] if world["visited"] else "Resources unknown"
        assert rows[3] == resource, rows
        assert rows[4] == ("Vs local buy (est.)" if self.mode else "Average price (est.)"), rows
        for index, good in enumerate(self.oracle["goods"]):
            price, buy = world["prices"][index], good["buy"]
            marker = "*" if price > buy and buy and good["stock"] else ""
            assert read_console_span(self.p, index + 5, 1, 11).strip() == marker + good["name"], rows
            value = "---" if not price or (self.mode and not buy) else str(price)
            if value != "---" and self.mode:
                delta = price - buy
                value = ("+" if delta > 0 else "") + str(delta)
            assert read_console_span(self.p, index + 5, 12, 8).strip() == value, (world["name"], good, rows)
        bays = self.oracle["free_bays"]
        capacity = f"Free:{bays:<3}SEL:Buy here" if "st_price_shortcut" in self.names else f"Free bays: {bays}"
        loop = "st_loop_key" in self.names
        assert rows[15] == ("* Below avg L/R: +/-" if loop else "* Buy below average"), rows
        assert rows[16] == capacity, rows
        assert rows[17] == ("A: Route B: Back" if loop else "A: Compare B: Back"), rows
        self.unchanged()

    def move(self, key):
        target = self.next(key)
        self.tap(key)
        self.price(target)

    def warp(self, warning=False):
        rows = screen_lines(self.p)
        assert self.value("page") == WARP and rows[3] == "Target: " + self.oracle["worlds"][self.value("target")]["name"], rows
        action = "Leave" if warning else "Jump" if self.value("jump_mode") else "Warp"
        assert rows[17] == f"A: {action} B: Back", rows
        assert ("WILD NEEDS BEAM" in rows) == warning, rows
        assert self.value("warp_error") == (11 if warning else 0)
        self.unchanged()

    def old_roundtrip(self):
        expected, target = display(self.p), self.value("target")
        self.tap("b"); self.warp()
        self.tap("b")
        assert self.value("page") == MAP and self.value("target") == target
        self.tap("a"); self.warp()
        self.tap("select"); self.price(target)
        assert display(self.p) == expected, "Direct price screen differs from map-route redraw"

    def map_mode_roundtrip(self, label):
        assert self.value("page") == MAP
        local, jump, target = self.value("map_local"), self.value("jump_mode"), self.value("target")
        next_target = self.next("down")
        self.tap("down"); expected = display(self.p)
        self.tap("up"); assert self.value("target") == target
        self.tap("a"); self.tap("select"); self.price(target)
        self.move("down")
        self.tap("b"); self.warp()
        self.tap("b")
        assert (self.value("map_local"), self.value("jump_mode"), self.value("target")) == (local, jump, next_target)
        assert display(self.p) == expected, (label, "B lost map view or browsed target")
        self.save_capture(label)


@contextmanager
def session(args, names, fixture, label):
    initial = subprocess.check_output([str(args.planner), "--average-browse-" + fixture])
    assert len(initial) == 4 * BANK
    oracle = json.loads(subprocess.check_output([str(args.planner), "--average-browse-state"], input=initial[:BANK]))
    game = subprocess.check_output([str(args.planner), "--average-browse-game"], input=initial[:BANK])
    output = args.output / label
    output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-average-browse-") as tmp:
        rom = Path(tmp) / "browse.gbc"
        shutil.copyfile(args.rom, rom)
        rom.with_suffix(".gbc.ram").write_bytes(initial)
        p = boot(rom)
        b = Browse(p, names, initial, oracle, game, output, args.expect_baseline)
        try:
            press(p, "a", settle=1200)
            assert b.value("page") == HUB, screen_lines(p)
            b.unchanged()
            yield b
            b.unchanged()
            b.record["result"] = "pass"
            b.record["checks"].append("Full live game unchanged except intentional price-mode preference; all four SRAM banks unchanged")
        except Exception:
            b.save_capture("failure")
            raise
        finally:
            p.stop(save=False)


def old_route(args, names):
    screens = []
    with session(args, names, "route", "map-route") as b:
        keys = []
        for index, target in enumerate((27, 41, 109)):
            step = ("right", "a", "select") if not index else ("b", "b", "down", "a", "select")
            for key in step:
                b.tap(key); keys.append(key)
            b.price(target); screens.append(display(b.p))
            b.save_capture(b.oracle["worlds"][target]["name"])
        assert len(keys) == 13
        b.record["controller_presses"] = keys
        b.record["checks"].append("Exo, Japori and Utopia through the existing 13-press map route")
    return b.record, screens


def route(args, names, reference):
    with session(args, names, "route", "direct-route") as b:
        keys = ["right", "a", "select", "down", "down"]
        for i, key in enumerate(keys):
            b.tap(key)
            if i >= 2:
                target = 27 if args.expect_baseline else (27, 41, 109)[i - 2]
                b.price(target)
                assert display(b.p) == reference[0 if args.expect_baseline else i - 2]
                b.save_capture(f"press-{i + 1}-{b.oracle['worlds'][target]['name']}")
        b.record["controller_presses"] = keys
        if args.expect_baseline:
            b.tap("up"); b.price(27)
            assert display(b.p) == reference[0]
            b.record["checks"].append("Baseline U/D ignored; five presses still show only Exo")
        else:
            b.record["checks"].append("Five presses show Exo, Japori and Utopia with complete map-route display equality")
            assert [b.oracle["worlds"][i]["name"] for i in b.eligible()] == ["Exo", "Japori", "Utopia", "Yew"]
            for key in ("down", "down", "up", "up"):
                b.move(key)
            b.old_roundtrip()
            loop = "st_loop_key" in names
            if loop:
                b.p.button_press("a"); b.p.tick(100); b.p.button_release("a"); b.p.tick(SETTLE)
                b.warp(); b.tap("select"); b.price()
            for key in (("left", "right") if loop else ("a", "left", "right")):
                # Each mode key toggles once even when held. Destination rebuilds
                # must retain the selected comparison and use its own cache.
                toggles, last_mode = [], b.value("average_difference")
                b.p.button_press(key)
                for _ in range(70):
                    b.p.tick(1)
                    current_mode = b.value("average_difference")
                    if current_mode != last_mode:
                        toggles.append(current_mode); last_mode = current_mode
                b.p.button_release(key); b.p.tick(SETTLE)
                assert toggles == [1], (key, "held mode action repeated", toggles)
                b.mode = 1; b.price()
                b.move("down"); b.old_roundtrip()
                b.save_capture("difference-" + key)
                b.tap("left" if loop else "a"); b.mode = 0; b.price()
            held = {}
            for key in ("up", "down"):
                seen = [b.value("target")]
                b.p.button_press(key)
                for _ in range(100):
                    expected = b.next(key)
                    b.p.tick(1)
                    if b.value("target") != seen[-1]:
                        assert b.value("target") == expected
                        seen.append(b.value("target"))
                b.p.button_release(key); b.p.tick(SETTLE)
                assert len(seen) >= 4, (key, seen)
                b.price(); b.old_roundtrip(); held[key] = seen
            b.record["held_target_sequences"] = held
            expected = b.next("up")
            b.chord("up", "down"); b.price(expected)
            b.chord("b", "down", "left"); b.warp()
            assert b.value("target") == expected and b.mode == 0
            b.tap("select")
            # A held direction cannot resume repeating after leaving Prices.
            b.p.button_press("down"); b.p.tick(2)
            b.p.button_press("b")
            for _ in range(SETTLE):
                b.p.tick(1)
                if b.value("page") == WARP:
                    break
            b.p.button_release("b")
            b.p.tick(SETTLE); b.warp(); stopped = b.value("target")
            b.tap("b"); b.p.tick(60)
            assert b.value("page") == MAP and b.value("target") == stopped
            b.p.button_release("down"); b.p.tick(SETTLE)
            b.tap("start"); assert b.value("map_local") == 1
            b.map_mode_roundtrip("local-return")
            b.tap("start"); b.tap("select")
            assert screen_lines(b.p)[2] == "TECH LEVEL SEL: View"
            b.map_mode_roundtrip("technology-return")
            if "st_ach_review_target" in names:
                b.tap("select"); b.map_mode_roundtrip("exploration-return")
            b.record["checks"].extend(["All ten prices, markers, known/unknown resources and all comparison toggles",
                "Forward/reverse wrap and held directions; action buttons remain edge-triggered",
                "B and Up chord priority; held direction disarmed across pages",
                "B returns to the browsed target in the originating local/galaxy view"])
    return b.record


def eligibility(args, names, fixture):
    with session(args, names, fixture, fixture) as b:
        b.tap("right")
        if fixture == "singularity":
            assert b.oracle["fuel"] == 0 and b.oracle["experiment"] == 13
            b.tap("select"); assert b.value("jump_mode") == 1
            assert len(b.eligible()) == 119 and b.oracle["current"] not in b.eligible()
        b.tap("a"); b.warp()
        if fixture in ("wild", "wormhole"):
            b.tap("a"); b.warp(warning=True)
        b.tap("select"); b.price()
        b.save_capture("initial")
        if fixture in ("fuel", "wormhole"):
            assert len(b.eligible()) == 1
            if fixture == "fuel":
                assert b.oracle["fuel"] == 8 < b.oracle["capacity"] == 14
            else:
                world = b.oracle["worlds"][b.value("target")]
                assert b.oracle["fuel"] == 0 and world["wormhole"] and world["distance"] > 0
            expected, target = display(b.p), b.value("target")
            for key in ("up", "down"):
                b.p.button_press(key); b.p.tick(100); b.p.button_release(key); b.p.tick(SETTLE)
                b.price(target); assert display(b.p) == expected
            b.tap("b"); b.warp(warning=fixture == "wormhole")
            b.save_capture("same-destination-return")
            b.record["checks"].append("Actual remaining fuel / directed wormhole singleton; held U/D is a visual and state no-op")
            if fixture == "wormhole":
                b.record["checks"].append("Same-target no-op retains the real pending Wild dismissal warning")
        elif fixture == "wild":
            b.move("down"); b.tap("b"); b.warp()
            b.save_capture("changed-target-clears-warning")
            b.tap("a"); b.warp(warning=True)
            b.save_capture("first-a-warns-again")
            b.record["checks"].append("Changed target clears stale warning; first A warns again without dismissing Wild or traveling")
        else:
            start = b.value("target")
            for key in ("up", "down", "down"):
                b.move(key); b.old_roundtrip()
            assert start == b.oracle["current"] + 1
            b.tap("b"); b.tap("b")
            for _ in range(120):
                if b.value("target") == 0:
                    break
                b.tap("up")
            assert b.value("target") == 0
            b.tap("a"); b.tap("select"); b.price(0)
            b.move("up"); b.price(119)
            b.move("down"); b.price(0)
            assert b.oracle["worlds"][0]["distance"] > b.oracle["fuel"]
            b.save_capture("zero-fuel-distant-world")
            b.tap("b"); b.warp()
            assert screen_lines(b.p)[9] == "No fuel or time cost"
            b.tap("b"); assert b.value("jump_mode") == 1 and b.value("target") == 0
            b.record["checks"].append("Earned singularity reaches distant worlds with zero fuel, skips current port, wraps 0/119, and retains Jump mode")
    return b.record


def market_shortcuts(args, names):
    with session(args, names, "route", "market") as b:
        b.tap("left"); b.tap("down"); b.tap("down")
        assert "L/R Tabs  SEL:Prices" in screen_lines(b.p)
        b.save_capture("buy")
        b.tap("select"); b.price(27)
        b.move("down"); b.price(41)
        b.save_capture("compare")
        b.tap("select")
        assert b.value("good") == 2 and b.value("tab_sell") == 0
        b.tap("select"); b.price(41)
        b.tap("b"); b.tap("b")
        assert b.value("page") == HUB
        # Open in reverse order. B now leads back to the route.
        b.tap("right"); b.tap("a"); b.tap("select"); b.price(41)
        b.tap("select"); b.tap("up"); b.tap("up")
        assert b.value("good") == 0
        b.tap("a"); assert "Buy: Water" in screen_lines(b.p)
        b.tap("b"); b.tap("b"); b.price(41)
        b.tap("select"); b.tap("a"); b.unchanged()
        # Check the purchase against the production trade function at the
        # home port. Wait for the normal idle save and verify all four banks.
        expected = subprocess.check_output([str(args.planner), "--average-browse-buy-water"],
                                           input=b.initial[:BANK])
        b.tap("a"); b.p.tick(700)
        saved = cartridge(b.p)
        assert saved[BANK:] == b.initial[BANK:]
        assert subprocess.check_output([str(args.planner), "--average-browse-game"], input=saved[:BANK]) == expected
        b.initial, b.game = saved, expected
        b.oracle = json.loads(subprocess.check_output([str(args.planner), "--average-browse-state"], input=saved[:BANK]))
        b.tap("b"); b.price(41)
        b.tap("b"); b.warp()
        b.record["checks"].append("Buy and Prices both ways, cursor, cancel, local Water purchase and same destination")
    return b.record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/average-browse"))
    parser.add_argument("--expect-baseline", action="store_true")
    parser.add_argument("--rom-source-revision")
    args = parser.parse_args()
    args.rom, args.planner = args.rom.resolve(), args.planner.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    files = ("scripts/emulator_average_browse.py", "tests/average_prices_fixture.h",
             "tests/emulator_career_planner.c", "tests/emulator_quest_planner.c", "src/main.c", "src/galaxy_render.c")
    summary = {"rom_sha256": sha256(args.rom), "symbols_sha256": sha256(args.rom.with_suffix(".noi")),
               "rom_source_revision": args.rom_source_revision, "planner_sha256": sha256(args.planner),
               "clock": "always-double" if EXPECT_FAST else "loading-only",
               "mode": "baseline-negative-control" if args.expect_baseline else "acceptance",
               "test_checkout_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
               "test_checkout_files_sha256": {name: sha256(ROOT / name) for name in files}, "cases": {}}
    names = symbols(args.rom.with_suffix(".noi"))
    summary["cases"]["map-route"], reference = old_route(args, names)
    summary["cases"]["direct-route"] = route(args, names, reference)
    if not args.expect_baseline:
        if "st_price_shortcut" in names:
            summary["cases"]["market"] = market_shortcuts(args, names)
            print("PASS: Buy and Prices both ways with an actual local purchase and autosave", flush=True)
        if "st_loop_land" in names:
            from emulator_trading_loop import run as check_trading_loop
            check_trading_loop(args.rom, args.planner)
        for fixture in ("fuel", "wormhole", "wild", "singularity"):
            summary["cases"][fixture] = eligibility(args, names, fixture)
            print(f"PASS: Average Prices {fixture} eligibility/warning and unchanged game/SRAM", flush=True)
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PASS: " + ("baseline 13-press map route; direct U/D ignored" if args.expect_baseline else
          "Average Prices 13 to 5 presses, complete price/resource parity, modes, wrap, holds and Back targets"), flush=True)
    print(f"AVERAGE BROWSE: {summary['clock']}; {summary['rom_sha256']}", flush=True)


if __name__ == "__main__":
    main()
