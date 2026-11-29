#!/usr/bin/env python3
"""Fund a retirement from a fresh career using only controller input."""
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from pyboy import PyBoy

from emulator_defeat_test import screen_lines


class Playthrough:
    def __init__(self, rom, planner):
        self.rom = rom
        self.planner = planner
        self.buttons = 0
        self.boot()

    def boot(self):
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

    def plan(self):
        # PyBoy's banked read exposes cartridge RAM without enabling it in-game.
        # Let the production decoder validate the packed GBC state and CRC.
        # The banked slice rejects 0xC000 as an exclusive end in PyBoy 2.9.
        sram = bytes(self.emulator.memory[0, 0xA000:0xBFFF])
        sram += bytes([self.emulator.memory[0, 0xBFFF]])
        result = subprocess.run([self.planner], input=sram, capture_output=True, check=False)
        assert result.returncode == 0, result.stderr.decode()
        lines = result.stdout.decode().splitlines()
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
        return lines[16].startswith("A: OPEN") and lines[17] == "START: SAVE"

    def hub_option(self, label, settle=32):
        lines = self.wait_until(self.is_hub)
        options = lines[7:16:2]
        current = next(i for i, line in enumerate(options) if line.startswith("> "))
        target = [line.removeprefix("> ") for line in options].index(label)
        self.choose(len(options), current, target)
        assert self.rows()[7 + target * 2] == f"> {label}", self.rows()
        self.press("a", settle)

    def trade(self, mode, good, goods):
        self.hub_option("MARKET")
        lines = self.wait_until(lambda rows: rows[2].startswith(("BUY", "SELL")))
        if not lines[2].startswith(mode):
            self.press("right")
        lines = self.rows()
        # Find the top commodity row independently of the optional column headings.
        first = next(i for i, line in enumerate(lines) if "Water" in line)
        current = next(i for i, line in enumerate(lines[first:first + goods]) if line.startswith(">"))
        self.choose(goods, current, good)
        lines = self.rows()
        assert lines[2].startswith(mode) and lines[first + good].startswith(">"), lines
        self.press("a")
        lines = self.wait_until(lambda rows: rows[10].startswith("Quantity: "))
        quantity, maximum = map(int, re.findall(r"\d+", lines[10]))
        for _ in range((maximum - quantity + 4) // 5):
            self.press("right")
        assert self.rows()[10] == f"Quantity: {maximum} / {maximum}", self.rows()
        self.press("a", settle=100)
        self.wait_until(lambda rows: rows[2].startswith(mode) and rows[16] == "A: Quantity")
        self.press("b")

    def warp(self, world, index, count):
        self.hub_option("GALAXY MAP", settle=64)
        self.wait_until(lambda rows: rows[2] == "GALAXY NAVIGATOR" and rows[14])
        self.choose(count, 0, index, settle=64)
        assert self.rows()[14] == world, self.rows()
        self.press("a", settle=28)
        self.wait_until(lambda rows: rows[3] == f"Target: {world}" and rows[14] == "Confirm voyage?")
        self.press("a", settle=100)
        for _ in range(200):
            lines = self.wait_until(
                lambda rows: self.is_hub(rows)
                or (rows[3] == "SPACE ENCOUNTER" and rows[17].startswith("A OK B "))
            )
            assert lines[1] == world, lines
            if self.is_hub(lines):
                return
            hostile = lines[4] == "PIRATE SHIP" or any(
                line.startswith("> ATTACK") for line in lines[13:17]
            )
            self.press("b" if hostile else "a", settle=100)
        raise AssertionError(f"Encounter did not resolve: {self.rows()}")

    def service_ship(self):
        self.hub_option("SHIPYARD")
        lines = self.wait_until(lambda rows: "SHIPYARD" in rows[2] and rows[17] == "A SELECT  B BACK")
        if self.needs_service(lines[5]):
            if not lines[8].startswith(">"):
                assert lines[9].startswith(">"), lines
                self.press("up")
            self.press("a", settle=100)
        if self.needs_service(self.rows()[6]):
            if not self.rows()[9].startswith(">"):
                self.press("down")
            assert self.rows()[9].startswith(">"), self.rows()
            self.press("a", settle=100)
        self.press("b")

    @staticmethod
    def needs_service(line):
        remaining, full = map(int, re.findall(r"\d+", line))
        return remaining < full

    def start_career(self):
        # Reduce animation wait time during replay through the normal option.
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

    def earn_retirement(self):
        expected = 1000
        for voyage in range(501):
            credits, day, goods, route = self.plan()
            assert (day, credits) == (voyage, expected), (
                f"Voyage {voyage} ended on day {day} with {credits} credits, expected {expected}"
            )
            assert f"Credits: {credits}" in self.wait_until(self.is_hub), self.rows()
            if not route:
                assert credits >= 500_000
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
        raise AssertionError("Trade income did not reach 500,000 credits after 500 voyages")

    def retire_and_resume(self, voyage, out):
        self.hub_option("CAREER")
        career = self.rows()
        assert "A: RETIRE" in career, career
        self.press("select", 40)
        assert "QUEST LOG" in self.rows() and "No open quests" in self.rows(), self.rows()
        self.press("b", 40)
        assert self.rows() == career, "Quest log did not return to the unchanged career"
        self.press("a", settle=120)
        assert "CONFIRM RETIREMENT" in self.rows(), self.rows()
        self.press("a", settle=450)
        ending = self.rows()
        assert "CAREER COMPLETE" in ending and f"Day {voyage}" in ending, ending
        self.emulator.tick(1, render=True)
        self.emulator.screen.image.save(out / "career-full-retirement.png")
        self.press("a")
        ranking = self.rows()
        assert "1. RETIRED" in ranking and "2. EMPTY" in ranking, ranking

        self.emulator.stop()
        ram = self.rom.with_suffix(".gbc.ram")
        final_save = ram.read_bytes()
        self.boot()
        self.press("a", settle=900)
        assert self.rows() == ending, self.rows()
        self.press("a")
        assert self.rows() == ranking, self.rows()
        self.emulator.stop()
        assert ram.read_bytes() == final_save, "Viewing the retirement result changed cartridge data"


def main(build_rom, planner):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-full-career-") as temp:
        rom = Path(temp) / "career.gbc"
        shutil.copyfile(build_rom, rom)
        replay = Playthrough(rom, Path(planner).resolve())
        try:
            replay.start_career()
            voyage, credits = replay.earn_retirement()
            replay.retire_and_resume(voyage, out)
        finally:
            replay.emulator.stop(save=False)
    print(f"PASS: earned {credits:,} credits over {voyage} controller voyages and restored the retirement rank "
          f"after reboot ({replay.buttons:,} button presses)")


if __name__ == "__main__":
    main(*sys.argv[1:])
