#!/usr/bin/env python3
"""Verify ship-trade disclosure against real purchases and current save codecs.

Mixed-loadout cases start with --equipment-overview and buy two Water through
the ordinary Market controls. The production quote/transaction is the oracle;
native game memory is only read. No runtime patches or automatic trades.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_crew_test import assert_loadout_diagrams
from emulator_defeat_test import (boot, press, screen_lines, open_hub_option,
    glyph_address, trade_panel_data)
from emulator_interrupted_save import BANK, cartridge, newest, stride
from emulator_menu_clear_latency import planes, pixels
from emulator_ship_transfer import choose_hull, field, quote
from emulator_showroom_response import enter_showroom
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
HUB, MARKET, TRADE, SHIP, SHOWROOM, CONFIRM, OVERVIEW = 1, 2, 3, 6, 7, 8, 42
CASES = (
    ("ordinary-empty", "--ship-quote-clean", False, 2, "Firefly", 0, False),
    ("ordinary-cargo", "--ship-quote-clean", True, 2, "Firefly", 0, False),
    ("mixed-keep", "--equipment-overview", True, 9, "Wasp", 7, False),
    ("mixed-sell", "--equipment-overview", True, 9, "Wasp", 0, False),
    ("no-fit", "--equipment-overview", True, 0, "Flea", 0, False),
    ("zero-refund", "--equipment-overview", False, 0, "Flea", 0, True),
)
ITEM_NAMES = (("Pulse laser", "Beam laser", "Military laser", "Morgan's laser"),
              ("Energy", "Reflective", "Lightning"),
              ("5 extra cargo bays", "Auto-repair system", "Navigating system",
               "Targeting system", "Cloaking device", "Fuel compactor"))


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


class Review:
    def __init__(self, args, local, raw, output):
        self.args, self.local, self.output = args, local, output
        self.names = symbols(args.rom.with_suffix(".noi"))
        self.game = self.api("game", raw[:BANK])
        self.original = self.saved = raw
        self.p = boot(local)
        self.record = {"fixture_sha256": digest(raw), "initial": self.state(),
                       "captures": [], "quotes": [], "metrics": {}}

    def api(self, command, raw):
        return subprocess.check_output([str(self.args.planner), "--ship-disclosure-" + command], input=raw)

    def state(self):
        return json.loads(self.api("state", self.game))

    def value(self, name):
        address = self.names["st_main_" + name][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def live(self):
        address = self.names["st_main_game"][1]
        return game_bytes(self.p, address, len(self.game))

    def unchanged(self):
        assert self.live() == self.game, "Review changed game, equipment, cargo, basis or RNG"
        actual = cartridge(self.p)
        if actual != self.saved:
            (self.output / "expected.ram").write_bytes(self.saved)
            (self.output / "unexpected.ram").write_bytes(actual)
        assert actual == self.saved, ("Review wrote a family career",
            [(i, a, b) for i, (a, b) in enumerate(zip(self.saved, actual)) if a != b][:40])
        assert_speed(self.p)

    def tap(self, key, settle=40):
        press(self.p, key, settle=settle); assert_speed(self.p)

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.output / (label + ".png")
        assert path.name not in {item["file"] for item in self.record["captures"]}
        self.p.screen.image.save(path)
        self.record["captures"].append({"file": path.name, "sha256": digest(path.read_bytes()),
                                         "screen": screen_lines(self.p)})

    def art(self):
        maps = tuple(bytes(self.p.memory[bank, 0x9800+32*y:0x9800+32*y+20])
                     for bank in (0, 1) for y in range(2, 10))
        return maps, self.p.screen.image.convert("RGB").crop((0, 16, 160, 80)).tobytes()

    def measure(self, key, label):
        seen = [(planes(self.p), pixels(self.p))]
        self.p.button_press(key)
        try:
            # Stay before the retained showroom's later decorative glint.
            # The normal complete-frame gate is still twelve frames.
            for frame in range(1, 41):
                self.p.tick(1, render=True)
                if frame == 2: self.p.button_release(key)
                seen.append((planes(self.p), pixels(self.p)))
        finally:
            self.p.button_release(key)
        assert seen[-1] != seen[0], (label, "No display transition")
        elapsed = max(i+1 for i, value in enumerate(seen) if value != seen[-1])
        assert elapsed < 40, (label, "Display did not settle")
        if EXPECT_FAST: assert elapsed <= 12, (label, elapsed)
        self.record["metrics"][label] = elapsed

    def checkpoint(self, expected):
        assert self.live() == expected, "Committed game differs from existing transaction"
        self.game = expected; self.saved = cartridge(self.p)
        assert self.saved[BANK:] == self.original[BANK:], "Another player's bank changed"
        assert self.api("game", self.saved[:BANK]) == self.game

    def buy_water(self):
        self.tap("left"); assert self.value("page") == MARKET
        assert self.value("good") == 0 and self.value("tab_sell") == 0
        self.tap("a"); assert self.value("page") == TRADE and self.value("quantity") == 1
        self.tap("up"); assert self.value("quantity") == 2
        expected = self.api("water", self.game)
        self.capture("water-quote")
        self.tap("a", settle=1200)
        self.checkpoint(expected)
        assert self.state()["cargo"][0][0] == 2 and self.state()["cargo"][0][1] > 0
        self.tap("b"); assert self.value("page") == HUB

    def equipment(self, label):
        assert self.value("page") == SHIP
        self.tap("select"); assert self.value("page") == OVERVIEW
        rows, state = screen_lines(self.p), self.state()
        assert rows[0] == "INSTALLED EQUIPMENT"
        assert_loadout_diagrams(self.p, rows)
        for category, values in enumerate((state["weapons"], state["shields"], state["gadgets"])):
            capacity = int(rows[(3, 7, 11)[category]][-1])
            for slot, item in enumerate(values):
                value = item[0] if category == 1 else item
                if slot >= capacity: text = "(not available)"
                elif value < 0: text = "(empty)"
                elif category == 1: text = f"{ITEM_NAMES[1][value]} {item[1]}/{(100,200,350)[value]}"
                else: text = ITEM_NAMES[category][value]
                assert rows[(4, 8, 12)[category]+slot] == f"{slot+1} {text}", rows
        self.unchanged(); self.capture(label); self.tap("b")

    def review(self, hull, name, keep, art):
        assert self.value("page") == CONFIRM and self.value("ship_keep") == keep
        state, rows = self.state(), screen_lines(self.p)
        expected = json.loads(self.api("quote", bytes([hull, keep]) + self.game))
        assert expected["status"] == 0
        heading = name
        if hull == 9:
            heading = name.ljust(12) + ("C35 F18" if keep & 4 else "C35 F14")
        elif hull == 0:
            heading = name.ljust(12) + "C10 F20"
        assert rows[0].startswith("CONFIRM TRADE") and rows[1] == heading, rows
        assert self.art() == art, "Confirmation changed the full showroom illustration"
        assert quote(rows) == expected["delta"]
        rare = any(count[0] for count in expected["counts"])
        if rare:
            assert rows[0] == ("CONFIRM TRADE   L/R" if expected["available"] else "CONFIRM TRADE")
            labels = ("Morgan's laser", "Lightning shield", "Fuel compactor")
            compact = ("Morgan laser", "Lightning", "Fuel comp.")
            row = 10
            for i, (owned, fits) in enumerate(expected["counts"]):
                if not owned: continue
                action = "NO SLOT" if not fits else "SELL" if not keep & (1 << i) else \
                         f"KEEP {fits}/{owned}" if owned > 1 else "KEEP"
                width = 20-len(action)
                label = labels[i] if len(labels[i]) < width else compact[i]
                if i == 0 and width == 12: label = "Morgan"
                assert len(label) < width, "Item and outcome need a blank cell"
                assert rows[row] == label.ljust(width) + action, rows
                attrs = bytes(self.p.memory[1, 0x9800+32*row:0x9800+32*row+20])
                assert attrs[:width] == bytes(width)
                assert attrs[width:] == bytes([3 if keep & (1 << i) else 4])*len(action)
                row += 1
            assert all(not rows[y] for y in range(row, 13))
            assert field(rows[14], "Cash:") == state["credits"]
            assert field(rows[15], "After:") == expected["after"]
            assert rows[16] == ("Cargo/rest gear sold" if state["hold"] else "Other gear sold"), rows
            assert bytes(self.p.memory[1, 0x9a00:0x9a14]) == bytes([4])*20
        else:
            assert rows[11] == ("Cargo & gear sold" if state["hold"] else "Fitted gear sold"), rows
            assert field(rows[12], "Cash:") == state["credits"]
            assert field(rows[14], "After:") == expected["after"]
            assert rows[16] == "Complete trade?"
        assert rows[17] == "A: Confirm B: Cancel"
        _, caps = trade_panel_data()
        for tile in (95, 96):
            address = glyph_address(self.p, tile)
            assert bytes(self.p.memory[0, address:address+16]) == caps[(tile-95)*16:(tile-94)*16]
        assert bytes(self.p.memory[1, 0x9a20:0x9a34]) == bytes(20)
        self.unchanged()
        return expected

    def trade(self, hull, name, keep):
        open_hub_option(self.p, "SHIPYARD"); self.equipment("before-equipment")
        enter_showroom(self.p); choose_hull(self.p, name)
        art = self.art(); self.capture("showroom")
        self.measure("a", "review-entry")
        available = self.value("ship_keep")
        self.review(hull, name, available, art); self.capture("initial-review")
        # Review is still separate from committing: a held opening A cannot buy.
        self.tap("b"); self.p.button_press("a"); self.p.tick(100)
        self.p.button_release("a"); self.p.tick(40)
        self.review(hull, name, available, art)
        # Every permitted rare-item combination uses its unchanged real quote.
        choices = [mask for mask in range(8) if not mask & ~available]
        for _ in choices:
            previous = self.value("ship_keep"); self.tap("right")
            current = choices[(choices.index(previous)+1) % len(choices)]
            q = self.review(hull, name, current, art)
            self.record["quotes"].append({"keep": current, **q})
        assert self.value("ship_keep") == available
        self.tap("left"); self.review(hull, name, choices[-2] if len(choices)>1 else 0, art)
        self.tap("right"); self.review(hull, name, available, art)
        # Back wins even if A stays down after B releases.
        self.p.button_press("a"); self.p.button_press("b"); self.p.tick(8)
        self.p.button_release("b"); self.p.tick(60)
        assert self.value("page") == SHOWROOM
        self.p.button_release("a"); self.p.tick(40); self.unchanged()
        self.tap("a")
        for _ in range(8):
            if self.value("ship_keep") == keep: break
            self.tap("right")
        assert self.value("ship_keep") == keep
        expected_quote = self.review(hull, name, keep, art); self.capture("committed-review")
        expected = self.api("trade", bytes([hull, keep]) + self.game)
        before = self.saved
        self.p.button_press("a"); self.p.tick(100); self.p.button_release("a"); self.p.tick(1200)
        assert self.value("page") == SHIP
        self.checkpoint(expected)
        assert self.saved != before
        assert newest(self.saved[:BANK], stride(self.saved[:BANK]))[1] == \
               (newest(before[:BANK], stride(before[:BANK]))[1]+1) % (1 << 32)
        state = self.state()
        assert state["ship"] == hull and state["credits"] == expected_quote["after"]
        assert state["hold"] == 0 and state["cargo"] == [[0,0]]*10
        self.record["after"] = state; self.record["cartridge_sha256"] = digest(self.saved)
        self.equipment("after-equipment")
        # Integrated notices wait for Hub. Let a real Shipwright/other earned
        # notice finish before cold resume; compare the entire resulting bank
        # to the existing codec with only earned flags acknowledged. The exact
        # one-checkpoint transaction assertion above remains independent.
        settled = self.api("settled", self.saved[:BANK]) + self.saved[BANK:]
        self.tap("b", settle=1200); assert self.value("page") == HUB
        assert self.live() == self.game
        assert cartridge(self.p) == settled, "Unexpected game/profile write while acknowledging an earned award"
        self.record["notice_checkpoint"] = settled != self.saved
        self.saved = settled
        self.record["settled_cartridge_sha256"] = digest(self.saved)
        self.p.stop(save=False); self.local.with_suffix(".gbc.ram").write_bytes(self.saved)
        self.p = boot(self.local); self.tap("a", settle=1200); self.unchanged()
        open_hub_option(self.p, "SHIPYARD"); self.equipment("cold-resume-equipment")
        self.unchanged()


def run_case(args, case, fixtures):
    label, fixture, water, hull, name, keep, capped = case
    output = args.output / label; output.mkdir(parents=True, exist_ok=True)
    raw = fixtures[fixture][:BANK]
    if capped:
        raw = subprocess.check_output([str(args.planner), "--ship-disclosure-cap"], input=raw)
    raw += b"".join(fixtures[key][:BANK] for key in
                     ("--ship-quote-clean", "--equipment-overview", "--ship-transfer-three"))
    assert len(raw) == 4*BANK and all(any(raw[i*BANK:(i+1)*BANK]) for i in range(4))
    with TemporaryDirectory(prefix="starport-ship-disclosure-") as temporary:
        local = Path(temporary) / "trade.gbc"
        shutil.copyfile(args.rom, local); local.with_suffix(".gbc.ram").write_bytes(raw)
        test = Review(args, local, raw, output)
        try:
            test.tap("a", settle=1200); assert test.value("page") == HUB; test.unchanged()
            if water: test.buy_water()
            if label == "mixed-keep": assert test.state()["credits"] == 366426
            test.trade(hull, name, keep)
            if label == "mixed-keep":
                assert test.state()["credits"] == 242705
                assert test.state()["weapons"] == [3,-1,-1]
                assert test.state()["shields"] == [[2,275],[-1,0],[-1,0]]
                assert test.state()["gadgets"] == [5,-1,-1]
            if label == "zero-refund":
                assert test.record["quotes"][0]["delta"] == 0 and test.state()["credits"] == 99999999
            test.record["result"] = "pass"
            for name in ("failure.png", "expected.ram", "unexpected.ram"):
                (output / name).unlink(missing_ok=True)
            return test.record
        except BaseException:
            test.p.screen.image.save(output / "failure.png")
            raise
        finally:
            test.p.stop(save=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path); parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/ship-trade-disclosure"))
    args = parser.parse_args(); args.rom = args.rom.resolve(); args.planner = args.planner.resolve()
    fixtures = {flag: subprocess.check_output([str(args.planner), flag]) for flag in
                ("--ship-quote-clean", "--equipment-overview", "--ship-transfer-two", "--ship-transfer-three")}
    files = ("src/shipyard_ui.c", "src/shipyard.c", "src/ship_showcase.c", "src/main.c",
             "tests/ship_disclosure_fixture.h", "tests/showroom_fixture.h",
             "scripts/emulator_ship_trade_disclosure.py", "scripts/emulator_ship_transfer.py")
    result = {"rom_sha256": digest(args.rom.read_bytes()),
              "symbols_sha256": digest(args.rom.with_suffix(".noi").read_bytes()),
              "planner_sha256": digest(args.planner.read_bytes()),
              "source_sha256": {p: digest((ROOT/p).read_bytes()) for p in files},
              "clock": "double" if EXPECT_FAST else "loading-only", "cases": {}}
    for case in CASES:
        result["cases"][case[0]] = run_case(args, case, fixtures)
        print("PASS ship-trade disclosure:", case[0], flush=True)
    result["result"] = "pass"
    (args.output / "summary.json").write_text(json.dumps(result, indent=2) + "\n")
    print("PASS: disclosed sales/retention, real cargo purchase/trade, quotes, artwork, cancellation and cold saves", flush=True)


if __name__ == "__main__":
    main()
