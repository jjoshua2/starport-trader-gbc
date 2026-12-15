#!/usr/bin/env python3
"""Actual equipment Manage controls, separate transactions and current saves.

The shared showroom fixture and production buy/sale APIs supply the oracle.
--expect-baseline requires the former blocked A and twelve-press menu route;
--baseline ROM records that same route alongside the seven-press candidate.
No live memory writes, automatic trades or failure injection.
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
from emulator_crew_test import select_shipyard, assert_gear_counts, assert_loadout_diagrams
from emulator_defeat_test import boot, press, screen_lines, open_hub_option
from emulator_interrupted_save import BANK, cartridge
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
HUB, SHIP, BUY, BUY_CONFIRM, SELL, SELL_CONFIRM, OVERVIEW = 1, 6, 9, 10, 11, 12, 42
OK, NO_FUNDS, NO_SPACE, UNAVAILABLE, NO_SLOT, DEBT = 0, 2, 3, 8, 9, 12
CASES = ("upgrade", "controls", "first-sellable", "no-capacity", "cargo", "funds", "debt")
NAMES = (("Pulse laser", "Beam laser", "Military laser", "Morgan's laser"),
         ("Energy shield", "Reflective shield", "Lightning shield"),
         ("5 extra cargo bays", "Auto-repair system", "Navigating system",
          "Targeting system", "Cloaking device", "Fuel compactor"))


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


class Equipment:
    def __init__(self, args, rom, local, p, raw, output, baseline):
        self.args, self.rom, self.local, self.p = args, rom, local, p
        self.names = symbols(rom.with_suffix(".noi"))
        self.original = self.saved = raw
        self.game = self.api("game", raw[:BANK])
        self.output, self.baseline, self.trace = output, baseline, None
        self.record = {"fixture_sha256": hashlib.sha256(raw).hexdigest(),
                       "fixture": self.state(), "captures": [], "checkpoints": [],
                       "metrics": {}, "checks": []}

    def api(self, command, raw):
        return subprocess.check_output([str(self.args.planner), "--equipment-manage-" + command], input=raw)

    def state(self, game=None):
        return json.loads(self.api("state", self.game if game is None else game))

    def value(self, name):
        address = self.names["st_main_" + name][1]
        return self.p.memory[1, address] if address >= 0xd000 else self.p.memory[address]

    def flag(self, expected):
        if not self.baseline:
            assert self.value("gear_manage_return") == expected

    def live(self):
        address = self.names["st_main_game"][1]
        return game_bytes(self.p, address, len(self.game))

    def unchanged(self):
        assert self.live() == self.game, "Passive equipment controls changed the game"
        assert cartridge(self.p) == self.saved, "Passive equipment controls wrote SRAM"
        assert_speed(self.p)

    def note(self, key):
        if self.trace is not None:
            self.trace.append({"key": key, "page": self.value("page"),
                "buy_category": self.value("gear_category"), "buy_item": self.value("gear_item"),
                "sell_category": self.value("sell_category"), "sell_slot": self.value("gear_slot"),
                "credits": self.state(self.live())["credits"]})

    def tap(self, key, settle=96):
        press(self.p, key, settle=settle); assert_speed(self.p); self.note(key)

    def hold(self, *keys, frames=100, settle=96):
        for key in keys: self.p.button_press(key)
        try:
            self.p.tick(frames)
        finally:
            for key in keys: self.p.button_release(key)
        self.p.tick(settle); assert_speed(self.p); self.note("+".join(keys))

    def display(self):
        return planes(self.p), pixels(self.p)

    def measure(self, key, label):
        seen = [self.display()]
        self.p.button_press(key)
        try:
            for frame in range(1, 97):
                self.p.tick(1, render=True)
                if frame == 2: self.p.button_release(key)
                seen.append(self.display())
        finally:
            self.p.button_release(key)
        final = seen[-1]
        assert final != seen[0], (label, "no transition")
        # Time to the complete final picture, including the initial bright
        # segments. Later frames may pulse only inside those six tiles.
        elapsed = seen.index(final)
        changed = False
        for maps, image in seen[elapsed:]:
            assert maps == final[0], label
            if image == final[1]:
                continue
            changed = True
            for offset, (a, b) in enumerate(zip(image, final[1])):
                if a != b:
                    y, x = divmod(offset // 3, 160)
                    assert 48 <= x < 96 and 120 <= y < 128, (label, x, y)
        if not self.baseline:
            assert changed, (label, "missing equipment animation")
        assert elapsed < 96, (label, "screen did not settle")
        if not self.baseline and EXPECT_FAST:
            assert elapsed <= 12, (label, "Manage interaction exceeded 12 frames", elapsed)
        self.record["metrics"][label] = elapsed
        assert_speed(self.p); self.note(key)

    def capture(self, label):
        self.p.tick(1, render=True)
        path = self.output / (label + ".png")
        assert path.name not in {item["file"] for item in self.record["captures"]}
        self.p.screen.image.save(path)
        self.record["captures"].append({"file": path.name, "sha256": sha256(path), "screen": screen_lines(self.p)})

    def no_action(self, key="a"):
        before = self.display(); self.tap(key)
        assert self.display() == before, "Blocked/read-only A changed the display"
        self.unchanged()

    def open_buy(self, category=2, item=2):
        assert self.value("page") == HUB
        open_hub_option(self.p, "SHIPYARD"); select_shipyard(self.p, "BUY EQUIPMENT")
        if category: self.tap("left" if category == 2 else "right")
        for _ in range(item): self.tap("down")
        self.buy(category, item); self.unchanged()

    def buy(self, category=2, item=2, confirm=False, fresh=False):
        assert self.value("page") == (BUY_CONFIRM if confirm else BUY)
        assert (self.value("gear_category"), self.value("gear_item")) == (category, item)
        state, rows = self.state(), screen_lines(self.p)
        gear = state["equipment"][category]; status = gear["buy_status"][item]
        manage = status == NO_SLOT and any(s["status"] == OK for s in gear["sales"])
        assert rows[0] == state["world"] + " BUY GEAR" and rows[4] == NAMES[category][item], rows
        assert rows[3] == f"Catalog {item + 1}/{len(gear['buy_status'])}", rows
        assert rows[10] == f"Credits: {state['credits']}", rows
        assert rows[11] == f"Free slots: {gear['capacity'] - sum(s >= 0 for s in gear['slots'])}/{gear['capacity']}", rows
        expected = "A: Confirm B: Cancel" if confirm else "A: Select B: Back" if status == OK else \
            "A: Manage B: Back" if manage and not self.baseline else "B: Back"
        assert rows[17] == expected, rows
        assert bytes(self.p.memory[1, 0x9a20:0x9a34]) == bytes([7]) * 20
        if status in (NO_FUNDS, NO_SLOT, DEBT):
            assert rows[15] == {NO_FUNDS: "NOT ENOUGH CREDITS", NO_SLOT: "NO EQUIPMENT SLOTS", DEBT: "REPAY DEBT FIRST"}[status], rows
        if confirm:
            assert status == OK and rows[1] == "PURCHASE QUOTE" and rows[14] == "Confirm purchase?", rows
        elif fresh:
            assert rows[14] == ("Review purchase" if status == OK else ""), rows
        if category == 2 and item == 2:
            assert rows[6] == "Cost: 14250", rows
        self.flag(0)
        return status, manage

    def sell(self, slot, category=2, confirm=False, fresh=False):
        assert self.value("page") == (SELL_CONFIRM if confirm else SELL)
        assert (self.value("sell_category"), self.value("gear_slot")) == (category, slot)
        state, rows = self.state(), screen_lines(self.p)
        gear = state["equipment"][category]; quote = gear["sales"][slot]
        assert quote["status"] == OK
        assert rows[0] == state["world"] + " SELL GEAR" and rows[3] == f"Slot {slot + 1}/3", rows
        assert rows[4] == NAMES[category][gear["slots"][slot]], rows
        assert rows[10:13] == [f"Credits: {state['credits']}", f"Refund: {quote['refund']}",
                              f"After: {state['credits'] + quote['refund']}"], rows
        assert rows[17] == ("A: Confirm B: Cancel" if confirm else "A: Select B: Back"), rows
        if confirm: assert rows[1] == "SALE QUOTE" and rows[14] == "Confirm sale?", rows
        elif fresh: assert rows[14] == "Review sale", rows

    def enter_sale(self, held=False, measure=False):
        assert self.buy() == (NO_SLOT, True)
        if self.baseline:
            self.tap("b"); assert self.value("page") == SHIP
            self.tap("down"); assert self.value("ship_menu") == 4
            self.measure("a", "ordinary_sell_entry_frames") if measure else self.tap("a")
            assert self.value("sell_category") == 0
            self.tap("left")
        else:
            if held: self.hold("a")
            elif measure: self.measure("a", "manage_entry_frames")
            else: self.tap("a")
            self.flag(1)
        self.sell(0, fresh=True); self.unchanged()

    def return_buy(self, measure=False):
        self.measure("b", "sell_back_frames") if measure else self.tap("b")
        if self.baseline:
            assert self.value("page") == SHIP
            self.tap("up"); assert self.value("ship_menu") == 3
            self.tap("a")
        self.buy(fresh=True); self.unchanged()

    def transaction(self, command, held=False):
        expected = self.api(command, self.game)
        if held: self.hold("a", frames=100, settle=1200)
        else: self.tap("a", settle=1200)
        assert self.live() == expected, (command, "transaction differs from the production API")
        self.game = expected; self.saved = cartridge(self.p)
        assert self.saved[BANK:] == self.original[BANK:], "Another captain's bank changed"
        assert self.api("game", self.saved[:BANK]) == self.game
        self.p.tick(360, render=False); self.unchanged()
        self.saved_record(command)

    def saved_record(self, label):
        self.record["checkpoints"].append({"label": label, "state": self.state(),
            "game_sha256": hashlib.sha256(self.game).hexdigest(),
            "cartridge_sha256": hashlib.sha256(self.saved).hexdigest(),
            "other_banks_sha256": hashlib.sha256(self.saved[BANK:]).hexdigest()})

    def overview(self, final=False):
        before = self.display(); page = self.value("page")
        self.tap("select"); assert self.value("page") == OVERVIEW
        rows = screen_lines(self.p)
        assert rows[0] == "INSTALLED EQUIPMENT"
        assert rows[4:7] == ["1 Morgan's laser", "2 Military laser", "3 (not available)"], rows
        assert rows[8:11] == ["1 Lightning 275/350", "2 Reflective 100/200", "3 (not available)"], rows
        assert rows[12:15] == (["1 5 extra cargo bays", "2 Fuel compactor", "3 Navigating system"] if final else
                              ["1 5 extra cargo bays", "2 Auto-repair system", "3 Fuel compactor"]), rows
        assert rows[16].endswith("/18"), rows
        assert_gear_counts(rows, ("2/2", "2/2", "3/3")); assert_loadout_diagrams(self.p, rows)
        self.capture("fitted-final" if final else "nested-fitted")
        self.no_action(); self.tap("b")
        assert self.value("page") == page and self.display() == before
        if page == SELL: self.flag(0 if self.baseline else 1)
        self.unchanged()

    def cold_resume(self):
        assert self.value("page") == BUY
        self.tap("b"); assert self.value("page") == SHIP
        self.tap("b"); assert self.value("page") == HUB
        self.tap("start", settle=1200)
        self.saved = cartridge(self.p)
        assert self.saved[BANK:] == self.original[BANK:]
        assert self.api("game", self.saved[:BANK]) == self.game == self.live()
        self.p.tick(360, render=False); self.unchanged(); self.saved_record("explicit-checkpoint")
        self.p.stop(save=False)
        self.local.with_suffix(".gbc.ram").write_bytes(self.saved)
        self.p = boot(self.local); self.tap("a", settle=1200)
        assert self.value("page") == HUB
        self.flag(0); self.unchanged(); self.saved_record("cold-resume")
        open_hub_option(self.p, "SHIPYARD"); select_shipyard(self.p, "SELL EQUIPMENT")
        assert self.value("page") == SELL
        self.flag(0); self.tap("b")
        assert self.value("page") == SHIP, "Ordinary Sell Back retained a stale Buy context"
        self.unchanged()


@contextmanager
def session(args, rom, kind, output, baseline):
    raw = subprocess.check_output([str(args.planner), "--equipment-manage-" + kind])
    assert len(raw) == 4 * BANK and all(any(raw[b * BANK:(b + 1) * BANK]) for b in range(4))
    output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-equipment-manage-") as temp:
        local = Path(temp) / "equipment.gbc"
        shutil.copyfile(rom, local); local.with_suffix(".gbc.ram").write_bytes(raw)
        test = Equipment(args, rom, local, boot(local), raw, output, baseline)
        try:
            test.tap("a", settle=1200)
            assert test.value("page") == HUB
            test.unchanged()
            yield test
            test.p.tick(360, render=False); test.unchanged()
            test.record["result"] = "pass"
            (output / "failure.png").unlink(missing_ok=True)
        except BaseException:
            test.p.screen.image.save(output / "failure.png")
            raise
        finally:
            test.p.stop(save=False)


def upgrade(test):
    test.open_buy(); test.capture("full-buy")
    if test.baseline: test.no_action()
    test.trace = []
    test.enter_sale(measure=True)
    test.tap("down"); test.sell(1, fresh=True)
    test.tap("a"); test.sell(1, confirm=True); test.unchanged(); test.capture("sale-quote")
    if not test.baseline:
        assert screen_lines(test.p)[15] == "Repair 8>5", screen_lines(test.p)
    test.transaction("sell")
    assert test.state()["credits"] == 372125
    assert test.state()["equipment"][2]["slots"] == [0, 5, -1]
    test.capture("after-sale")
    test.return_buy(measure=True)
    test.capture("desired-purchase-return")
    test.tap("a"); test.buy(confirm=True); test.unchanged(); test.capture("purchase-quote")
    if not test.baseline:
        rows = screen_lines(test.p)
        assert rows[15] == "Pilot 5>8" and rows[12] == "After: 357875", rows
    test.transaction("buy")
    trace, test.trace = test.trace, None
    assert [step["key"] for step in trace] == (["b", "down", "a", "left", "down", "a", "a", "b", "up", "a", "a", "a"] if test.baseline else
                                              ["a", "down", "a", "a", "b", "a", "a"])
    assert test.state()["credits"] == 357875 and test.state()["equipment"][2]["slots"] == [0, 5, 2]
    test.record["upgrade_presses"] = len(trace); test.record["upgrade_trace"] = trace
    test.overview(final=True); test.cold_resume()
    test.record["checks"].append("Exact measured menu route, 366500 -> 372125 -> 357875 credits; separate API-exact sale/purchase, fitted result, checkpoint/cold resume and three neighbor banks")


def controls(test):
    test.open_buy(); original = test.display()
    test.tap("up"); assert test.buy(2, 1) == (UNAVAILABLE, False)
    assert screen_lines(test.p)[15] == "ALREADY INSTALLED"
    test.no_action(); test.tap("down"); assert test.display() == original
    if test.baseline: test.no_action()
    test.enter_sale(held=True); test.overview(); test.return_buy()
    assert test.display() == original
    test.enter_sale(); test.tap("right"); test.sell(0, category=0, fresh=True)
    test.return_buy(); assert test.display() == original
    test.hold("a", "b", frames=2)
    assert test.value("page") == SHIP
    test.flag(0); test.unchanged(); test.tap("a"); test.buy(fresh=True)
    test.enter_sale(); test.tap("down"); test.sell(1, fresh=True)
    for chord in (False, True):
        test.tap("a"); test.sell(1, confirm=True)
        if chord: test.hold("a", "b", frames=2)
        else: test.tap("b")
        test.sell(1, fresh=True); test.unchanged()
    test.capture("sale-cancelled")
    test.tap("a"); test.sell(1, confirm=True); test.transaction("sell", held=True)
    test.sell(1); assert screen_lines(test.p)[4] == "Fuel compactor"
    if not test.baseline:
        assert screen_lines(test.p)[15] == "Fuel 18>15"
    test.return_buy(); test.capture("fresh-purchase-after-sale")
    test.hold("a"); test.buy(confirm=True); test.unchanged()
    test.capture("held-a-purchase-quote")
    test.hold("a", "b", frames=2); test.buy(fresh=True); test.unchanged()
    test.tap("a"); test.buy(confirm=True); test.tap("b"); test.buy(fresh=True); test.unchanged()
    test.cold_resume()
    test.record["checks"].append("Held A performs one screen/action; B wins confirmation chords; both cancels preserve game/SRAM; independent Buy selection, nested Overview and ordinary Sell return survive cold resume")


def boundary(test, kind):
    category, item = (1, 0) if kind == "no-capacity" else (2, 2)
    test.open_buy(category, item)
    gear = test.state()["equipment"][category]
    assert gear["buy_status"][item] == NO_SLOT
    if kind == "no-capacity":
        assert gear["capacity"] == 0 and [s["status"] for s in gear["sales"]] == [UNAVAILABLE] * 3
    elif kind == "cargo":
        assert [s["status"] for s in gear["sales"]] == [NO_SPACE, UNAVAILABLE, UNAVAILABLE]
    elif kind == "first-sellable":
        assert [s["status"] for s in gear["sales"]] == [NO_SPACE, OK, OK]
    test.capture("blocked-buy")
    if kind in ("no-capacity", "cargo") or test.baseline:
        test.no_action()
    if kind == "first-sellable" and not test.baseline:
        before = test.display(); test.tap("a")
        test.sell(1, fresh=True); test.flag(1); test.unchanged(); test.capture("first-sellable-slot")
        test.tap("b"); test.buy(fresh=True)
        assert test.display() == before
    if kind in ("funds", "debt"):
        test.enter_sale(); test.tap("down"); test.sell(1, fresh=True)
        test.tap("a"); test.sell(1, confirm=True); test.transaction("sell")
        test.return_buy()
        assert test.buy()[0] == (NO_FUNDS if kind == "funds" else DEBT)
        assert test.state()["credits"] == (5625 if kind == "funds" else 372125)
        assert test.state()["debt"] == (100 if kind == "debt" else 0)
        test.capture("purchase-still-blocked"); test.no_action(); test.cold_resume()
    test.unchanged()
    test.record["checks"].append("Actual quote statuses govern Manage; blocked categories cannot trade, first sellable slot is selected, and freed slots do not bypass funds/debt")


def run_case(args, rom, kind, output, baseline):
    with session(args, rom, "full" if kind in ("upgrade", "controls") else kind, output, baseline) as test:
        if kind == "upgrade": upgrade(test)
        elif kind == "controls": controls(test)
        else: boundary(test, kind)
    return test.record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path); parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/equipment-manage"))
    parser.add_argument("--baseline", type=Path)
    parser.add_argument("--expect-baseline", action="store_true")
    parser.add_argument("--rom-source-revision")
    args = parser.parse_args(); args.planner = args.planner.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    names = symbols(args.rom.with_suffix(".noi"))
    if not args.expect_baseline:
        assert "st_main_gear_manage_return" in names, "Candidate lacks Manage context"
    files = ("scripts/emulator_equipment_manage.py", "tests/equipment_manage_fixture.h",
             "tests/showroom_fixture.h", "tests/initial_save_fixture.h",
             "tests/emulator_career_planner.c", "tests/emulator_quest_planner.c",
             "scripts/emulator_crew_test.py", "scripts/emulator_defeat_test.py",
             "src/main.c", "src/main_render.c", "src/main_screen.h", "src/equipment_navigation.c",
             "src/equipment_ui.c", "src/equipment_ui.h", "src/ui_controls.c", "src/ui_controls.h")
    summary = {"rom_sha256": sha256(args.rom), "symbols_sha256": sha256(args.rom.with_suffix(".noi")),
        "planner_sha256": sha256(args.planner), "rom_source_revision": args.rom_source_revision,
        "test_checkout_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
        "test_checkout_files_sha256": {f: sha256(ROOT / f) for f in files},
        "clock": "always-double" if EXPECT_FAST else "loading-only", "integrated": "st_ach_live_load" in names,
        "candidate_interaction_budget_frames": 12 if EXPECT_FAST else None,
        "mode": "baseline-negative-control" if args.expect_baseline else "acceptance", "cases": {}}
    for kind in CASES:
        summary["cases"][kind] = run_case(args, args.rom, kind, args.output / kind, args.expect_baseline)
        print("PASS equipment Manage:", kind, flush=True)
    if args.baseline:
        summary["baseline_rom_sha256"] = sha256(args.baseline)
        summary["baseline_symbols_sha256"] = sha256(args.baseline.with_suffix(".noi"))
        summary["baseline_upgrade"] = run_case(args, args.baseline, "upgrade", args.output / "baseline-upgrade", True)
    summary["result"] = "pass"
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PASS: baseline blocked A and twelve-press upgrade; separate confirmations and passive saves"
          if args.expect_baseline else
          "PASS: seven-press equipment upgrade, contextual Manage/Back, separate confirmations, exact transactions and current-codec cold resume",
          flush=True)


if __name__ == "__main__":
    main()
