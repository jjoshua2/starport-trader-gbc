#!/usr/bin/env python3
"""Fund retirement or a moon victory from a fresh career using controller input."""
from pathlib import Path
import os
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from pyboy import PyBoy

from emulator_defeat_test import splash_state
from emulator_defeat_test import screen_lines, HUB_FOOTERS
from emulator_ending_art_test import check_ending_art


class Playthrough:
    def __init__(self, rom, planner):
        self.rom = rom
        self.planner = planner
        self.buttons = 0
        self.boot()

    def boot(self):
        self.market_selection = None
        self.emulator = PyBoy(str(self.rom), window="null", sound_emulated=False, fast_mode=True)
        self.emulator.set_emulation_speed(0)
        self.tick(420)

    def tick(self, frames):
        self.emulator.tick(frames, render=False)

    def press(self, key, settle=24):
        self.buttons += 1
        self.emulator.button_press(key)
        self.tick(2)
        self.emulator.button_release(key)
        self.tick(settle)

    def rows(self):
        return screen_lines(self.emulator)

    def wait_until(self, expected):
        for _ in range(50):
            lines = self.rows()
            if expected(lines):
                return lines
            self.tick(12)
        raise AssertionError(f"Expected screen did not appear: {self.rows()}")

    def snapshot(self):
        # PyBoy's banked read exposes cartridge RAM without enabling it in-game.
        # Let the production decoder validate the packed GBC state and CRC.
        # The banked slice rejects 0xC000 as an exclusive end in PyBoy 2.9.
        sram = bytes(self.emulator.memory[0, 0xA000:0xBFFF])
        sram += bytes([self.emulator.memory[0, 0xBFFF]])
        return sram

    def planner_output(self, mode=None):
        args = [self.planner] + ([mode] if mode else [])
        result = subprocess.run(args, input=self.snapshot(), capture_output=True, check=False)
        assert result.returncode == 0, result.stderr.decode()
        return result.stdout.decode().splitlines()

    def rankings(self, key="a"):
        if key=="down" and splash_state(self.emulator) is not None:
            self.press("select",settle=80)
            assert "CAREER MENU" in self.rows(),self.rows()
        self.press(key)
        # A global top-three scan validates three independent banks before
        # drawing. Wait for the complete screen, not an arbitrary frame delay.
        return self.wait_until(lambda rows: rows[1] == "CAREER RANKINGS" and rows[17] == "A: Done B: Title")

    def progress(self):
        return tuple(map(int, self.planner_output("--profile-progress")[0].split()))

    def legacy_head(self):
        return self.planner_output("--profile-progress")[1:]

    def plan(self, mode=None):
        # Let the real five-second port autosave commit after the last sale
        # or service. No START press, injected state or stale planner input.
        self.tick(360)
        lines = self.planner_output(mode)
        credits, day, goods = map(int, lines[0].split())
        assert lines[1] == self.rows()[1], "Latest cartridge snapshot is from a different world"
        return credits, day, goods, lines[2:]

    def choose(self, number, current, target, settle=24):
        forward = (target - current) % number
        backward = number - forward
        key = "down" if forward <= backward else "up"
        for _ in range(min(forward, backward)):
            self.press(key, settle)

    @staticmethod
    def is_hub(lines):
        return lines[16] in ("B:MAP HOLD ST:TITLE","HOLD START:TITLE") and lines[17] in HUB_FOOTERS

    def hub_option(self, label, settle=32):
        lines = self.wait_until(self.is_hub)
        menu_rows = (7,9,11,12,13,15)
        options = [lines[row] for row in menu_rows]
        current = next(i for i, line in enumerate(options) if line.startswith("> "))
        target = [line.removeprefix("> ") for line in options].index(label)
        self.choose(len(options), current, target)
        assert self.rows()[menu_rows[target]] == f"> {label}", self.rows()
        self.press("a", settle)

    def trade(self, mode, good, goods):
        self.hub_option("MARKET")
        lines = self.wait_until(lambda rows: rows[2].startswith(("BUY", "SELL")) and rows[14] and any(row.startswith(">") for row in rows[4:14]))
        current_selection = (lines[2].split()[0], next(i for i, row in enumerate(lines[4:14]) if row.startswith(">")))
        if self.market_selection is not None:
            assert current_selection == self.market_selection, (current_selection, self.market_selection, lines)
        if not lines[2].startswith(mode):
            self.press("right")
        lines = self.rows()
        # Find the top commodity row independently of the optional column headings.
        first = next(i for i, line in enumerate(lines) if "Water" in line)
        current = next(i for i, line in enumerate(lines[first:first + goods]) if line.startswith(">"))
        self.choose(goods, current, good)
        lines = self.rows()
        assert lines[2].startswith(mode) and lines[first + good].startswith(">"), lines
        assert not lines[16] and lines[17] == "A: Quantity B: Back", lines
        prior_cash = int(lines[2].split(":")[-1])
        price, available = map(int, lines[first + good].split()[-2:])
        self.press("a")
        lines = self.wait_until(lambda rows: rows[10].startswith("Quantity: "))
        quantity, maximum = map(int, re.findall(r"\d+", lines[10]))
        for _ in range((maximum - quantity + 4) // 5):
            self.press("right")
        assert self.rows()[10] == f"Quantity: {maximum} / {maximum}", self.rows()
        self.press("a", settle=100)
        # A maximum trade can leave the hold full, exhaust stock, or sell
        # the last owned unit. Wait for the completed market, not a promise
        # that another transaction is possible.
        after = self.wait_until(lambda rows: rows[2].startswith(mode)
            and rows[17] == "B: Back" and rows[first + good].startswith(">"))
        assert int(after[first + good].split()[-1]) == available - maximum, after
        expected_cash = prior_cash + (price * maximum if mode == "SELL" else -price * maximum)
        assert int(after[2].split(":")[-1]) == min(99999999, expected_cash), after
        self.market_selection = (mode, good)
        self.press("b")

    def warp(self, world, index, count):
        self.wait_until(self.is_hub)
        self.press("right", 64)
        self.wait_until(lambda rows: rows[2] == "GALAXY MAP SEL: View" and rows[14])
        # The planner index is relative to the first reachable world. A
        # same-port reopened map can instead begin at a remembered target.
        self.choose(count, 0, index, settle=64)
        for _ in range(count):
            if self.rows()[14] == world:
                break
            self.press("down", settle=64)
        assert self.rows()[14] == world, self.rows()
        self.press("a", settle=28)
        # Read the completed terminal, not a stale target row. The
        # legacy confirmation has its prompt at 14; the new layout has
        # an explicit cost section and graphical action row.
        self.wait_until(lambda rows: rows[3] == f"Target: {world}" and (
            (rows[0].startswith("NAVIGATOR") and rows[10] in ("VOYAGE COSTS","KNOWN QUEST TARGET")
             and rows[15]=="Confirm voyage?" and rows[17]=="A: Warp B: Back")
            or (rows[14]=="Confirm voyage?" and rows[16]=="A: WARP B: BACK")))
        self.press("a", settle=100)
        for _ in range(200):
            lines = self.wait_until(
                # Tile-map writes can straddle frame boundaries; wait for the
                # destination header as well as the page's action controls.
                lambda rows: rows[1] == world and (
                    self.is_hub(rows)
                    or (rows[0] == "SPACE ENCOUNTER" and rows[17].startswith("A ") and " B " in rows[17]))
            )
            assert lines[1] == world, lines
            if self.is_hub(lines):
                return
            hostile = lines[3] == "PIRATE SHIP" or any(
                line.startswith("> ATTACK") for line in lines[13:17]
            )
            self.press("b" if hostile else "a", settle=100)
        raise AssertionError(f"Encounter did not resolve: {self.rows()}")

    def service_ship(self):
        self.hub_option("SHIPYARD")
        lines = self.wait_until(lambda rows: "SHIPYARD" in rows[2] and rows[17] == "A: Select B: Back")
        if self.needs_service(lines[5]):
            if not lines[8].startswith(">"):
                assert lines[9].startswith(">"), lines
                self.press("up")
            self.press("a", settle=100)
            while self.rows()[3]=="FLIGHT TIP":self.press("b",settle=100)
        if self.needs_service(self.rows()[6]):
            if not self.rows()[9].startswith(">"):
                self.press("down")
            assert self.rows()[9].startswith(">"), self.rows()
            self.press("a", settle=100)
            while self.rows()[3]=="FLIGHT TIP":self.press("b",settle=100)
        self.press("b")

    @staticmethod
    def needs_service(line):
        remaining, full = map(int, re.findall(r"\d+", line))
        return remaining < full

    def start_career(self):
        # Reduce animation wait time during replay through the normal option.
        if splash_state(self.emulator) is not None:
            self.press("select",settle=80)
            assert "CAREER MENU" in self.rows(),self.rows()
        self.press("right", 40)
        self.press("a", 40)
        self.press("b", 80)
        self.press("select", 45)
        self.press("up")
        self.press("left")
        self.press("left")
        assert any("BEGINNER" in row for row in self.rows()), self.rows()
        self.press("a", settle=3500)
        assert "Credits: 1000" in self.wait_until(self.is_hub), self.rows()

    def earn_retirement(self, moon=False):
        expected = 1000
        target = 550_000 if moon else 500_000
        for voyage in range(501):
            credits, day, goods, route = self.plan("--earn-moon" if moon else None)
            assert (day, credits) == (voyage, expected), (
                f"Voyage {voyage} ended on day {day} with {credits} credits, expected {expected}"
            )
            assert f"Credits: {credits}" in self.wait_until(self.is_hub), self.rows()
            if not route:
                assert credits >= target
                return voyage, credits
            if voyage == 500:
                break
            good, index, count, expected = map(int, route[0].split())
            world = route[1]
            if good < goods:
                self.trade("BUY", good, goods)
            self.warp(world, index, count)
            if good < goods:
                self.trade("SELL", good, goods)
            self.service_ship()
        raise AssertionError(f"Trade income did not reach {target:,} credits after 500 voyages")

    def moon_and_resume(self, out):
        bought = False
        for _ in range(2 * 120 + 2):
            credits, day, goods, route = self.plan("--moon-route")
            if route == ["BUY MOON"]:
                assert not bought and credits >= 500_000
                self.press("select")
                self.press("a")
                assert "MOON FOR SALE" in self.rows(), self.rows()
                self.press("a", settle=1200)
                assert "Event completed" in self.rows(), self.rows()
                self.press("b")
                self.press("right")
                assert "Claim moon at Utopia" in self.rows(), self.rows()
                self.emulator.tick(1, render=True)
                self.emulator.screen.image.save(out / "career-full-moon-purchase.png")
                self.emulator.stop()
                self.boot()
                self.press("a", settle=1200)
                assert f"Credits: {credits - 500_000}" in self.wait_until(self.is_hub)
                assert self.progress() == (0, 0, 0, 0, 0)
                assert self.legacy_head() == ["EMPTY"]
                bought = True
            elif route == ["CLAIM MOON"]:
                assert bought
                self.press("select")
                self.press("a")
                assert "YOUR MOON" in self.rows(), self.rows()
                finale = os.environ.get("ST_TEST_MOON_FINALE") == "1"
                # This replay selects Reduced Motion at startup. The
                # paired finale test covers the animated path and skips.
                self.press("a", settle=1200)
                ending = self.rows()
                assert "MOON CLAIMED" in ending, ending
                self.emulator.tick(1, render=True)
                assert ending[11].startswith("Worth: ") and ending[14].startswith("Level: "),ending
                check_ending_art(self.emulator,"utopia" if finale else "moon")
                self.emulator.screen.image.save(out / "career-full-moon-ending.png")
                ranking = self.rankings()
                assert "1. MOON VICTORY" in ranking and "2. EMPTY" in ranking, ranking
                progress = self.progress()
                assert progress == (1, 4, 0, 1, 1), progress
                legacy = self.legacy_head()
                assert legacy == [f"2 109 {day} 1 0", ending[12]], legacy
                self.emulator.stop()
                self.boot()
                self.press("a", settle=1200)
                assert self.rows() == ending
                assert self.progress() == progress
                assert self.legacy_head() == legacy
                self.press("start")
                assert "START A NEW CAREER" in self.rows()
                self.press("b")
                assert self.rows() == ending
                self.press("start")
                self.press("a", settle=3500)
                assert "Credits: 1000" in self.wait_until(self.is_hub)
                assert self.progress() == progress
                assert self.legacy_head() == legacy
                self.emulator.stop()
                self.boot()
                assert self.rankings("down") == ranking, self.rows()
                assert self.progress() == progress
                assert self.legacy_head() == legacy
                self.emulator.stop()
                return day
            else:
                good, index, count, _ = map(int, route[0].split())
                assert good == goods
                self.warp(route[1], index, count)
                self.service_ship()
        raise AssertionError("Moon purchase/claim route exceeded the finite galaxy hop bound")

    def retire_and_resume(self, voyage, out):
        self.hub_option("CAREER")
        career = self.rows()
        assert career[17] == "A: Retire B: Back", career
        self.press("select", 40)
        assert "QUEST LOG" in self.rows() and "No open quests" in self.rows(), self.rows()
        self.press("b", 40)
        assert self.rows() == career, "Quest log did not return to the unchanged career"
        self.press("a", settle=120)
        assert "CONFIRM RETIREMENT" in self.rows(), self.rows()
        self.press("a", settle=450)
        ending = self.rows()
        assert "CAREER COMPLETE" in ending and f"Day {voyage}" in ending, ending
        assert "FIRST SCORE" in ending[15], ending
        self.emulator.tick(1, render=True)
        assert ending[11].startswith("Worth: ") and ending[14].startswith("Level: "),ending
        check_ending_art(self.emulator,"retire")
        self.emulator.screen.image.save(out / "career-full-retirement.png")
        ranking = self.rankings()
        assert "1. RETIRED" in ranking and "2. EMPTY" in ranking, ranking

        self.emulator.stop()
        ram = self.rom.with_suffix(".gbc.ram")
        final_save = ram.read_bytes()
        self.boot()
        self.press("a", settle=900)
        assert self.rows() == ending, self.rows()
        assert self.rankings() == ranking, self.rows()
        self.emulator.stop()
        assert ram.read_bytes() == final_save, "Viewing the retirement result changed cartridge data"


def main(build_rom, planner, mode=None):
    moon = mode == "--moon"
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-full-career-") as temp:
        rom = Path(temp) / "career.gbc"
        shutil.copyfile(build_rom, rom)
        replay = Playthrough(rom, Path(planner).resolve())
        try:
            replay.start_career()
            voyage, credits = replay.earn_retirement(moon=moon)
            if moon:
                day = replay.moon_and_resume(out)
            else:
                replay.retire_and_resume(voyage, out)
                day = voyage
        finally:
            replay.emulator.stop(save=False)
    print(f"PASS: earned {credits:,} credits over {voyage} controller voyages; "
          f"{'claimed moon' if moon else 'retired'} on day {day}, restored ranking after reboot "
          f"({replay.buttons:,} button presses)")


if __name__ == "__main__":
    main(*sys.argv[1:])
