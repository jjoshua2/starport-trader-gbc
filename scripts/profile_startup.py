#!/usr/bin/env python3
"""Measure real emulated CPU cycles on the shipping ROM, not wall-clock time.

GBDK -Wl-j emits .noi symbols. PyBoy's pinned 2.9.0 debugger hook API
patches breakpoints only inside the emulator: no profiling instructions,
save ABI changes, or extra cartridge memory. _cycles is the emulator
cycle counter; measurements are restricted to the verified turbo interval.
"""
from collections import defaultdict
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys

from emulator_defeat_test import boot, screen_lines

CLOCK = 8388608
SEEDS = (0, 17, 59, 103)
STAGES = {
    "st_game_new_commander": "begin commander initialization",
    "st_generate_galaxy": "clear and initialize commander",
    "st_find_start": "galaxy placement, stock and shuffle",
    "st_game_quotes": "select starting port and initialize ship",
    "st_campaign_init": "initial market quotes",
    "st_sram_save": "quest setup and loading housekeeping",
}
DETAIL = ("st_random", "st_initial_stock")


def symbols(path):
    result = {}
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[0] == "DEF":
            try:
                address = int(parts[2], 16)
            except ValueError:
                continue
            if parts[1].startswith("_"):
                result[parts[1][1:]] = (address >> 16, address & 0xffff)
    return result


class Profile:
    def __init__(self, p, names):
        self.p = p
        self.names = names
        self.last = None
        self.stage_cycles = defaultdict(int)
        self.detail_cycles = defaultdict(int)
        self.calls = defaultdict(int)
        self.active = {}
        self.return_hooks = set()
        self.finished = False
        self.next_stage = 0
        for name in STAGES:
            bank, addr = names[name]
            assert (bank == 0 and addr < 0x4000) or (bank > 0 and 0x4000 <= addr < 0x8000), (name, bank, addr)
            p.hook_register(bank, addr, self.stage, name)
        for name in DETAIL:
            bank, addr = names[name]
            assert bank == 0 and addr < 0x4000, (name, bank, addr)
            p.hook_register(bank, addr, self.enter, name)

    def stage(self, name):
        if self.finished:
            return
        now = self.p._cycles()
        assert name == tuple(STAGES)[self.next_stage], (name, self.next_stage)
        self.next_stage += 1
        assert self.p.memory[0xff4d] & 0x80, ("stage outside turbo", name)
        if self.last is not None:
            previous, start = self.last
            self.stage_cycles[STAGES[name]] += now - start
        else:
            assert name == "st_game_new_commander", name
        self.last = (name, now)
        if name == "st_sram_save":
            # Stop before the initial SRAM commit. All measured stages
            # are inside one double-speed interval and exclude screen redraw.
            self.finished = True

    def enter(self, name):
        # Only profile these fixed-bank routines during galaxy creation.
        # Their direct callers in that phase also live in fixed ROM.
        if self.finished or not self.last or self.last[0] != "st_generate_galaxy":
            return
        sp = self.p.register_file.SP
        ret = self.p.memory[sp] | self.p.memory[sp + 1] << 8
        assert 0x150 <= ret < 0x4000, (name, ret)
        assert name not in self.active, ("unexpected recursive call", name)
        self.calls[name] += 1
        self.active[name] = (ret, (sp + 2) & 0xffff, self.p._cycles())
        if ret not in self.return_hooks:
            self.p.hook_register(0, ret, self.leave, ret)
            self.return_hooks.add(ret)

    def leave(self, address):
        for name, (ret, sp, start) in tuple(self.active.items()):
            if address == ret and self.p.register_file.SP == sp:
                self.detail_cycles[name] += self.p._cycles() - start
                del self.active[name]


def run(rom, names, delay):
    with TemporaryDirectory(prefix="starport-profile-") as temp:
        local = Path(temp) / "profile.gbc"
        shutil.copyfile(rom, local)
        p = boot(local)
        try:
            assert "START: NEW GAME" in screen_lines(p)
            assert hasattr(p, "_cycles"), "Use pinned PyBoy 2.9.0"
            profile = Profile(p, names)
            p.tick(delay, render=False)
            p.button_press("start")
            p.tick(2, render=False)
            p.button_release("start")
            for frames in range(1, 1801):
                p.tick(1, render=False)
                if profile.finished:
                    break
            else:
                raise AssertionError("Startup profiling never reached initial save")
            assert not profile.active, profile.active
            assert all(profile.calls[name] for name in DETAIL), profile.calls
            assert len(profile.stage_cycles) == len(STAGES) - 1, profile.stage_cycles
            total = sum(profile.stage_cycles.values())
            # Detail counters are inclusive within the generation stage,
            # never add them to the stage totals.
            print(f"PROFILE seed-delay {delay}: {total / CLOCK:.3f}s initialization")
            for label, cycles in profile.stage_cycles.items():
                print(f"  {label:39s} {cycles / CLOCK * 1000:8.2f} ms {cycles / total * 100:5.1f}%")
            generation = profile.stage_cycles[STAGES["st_find_start"]]
            for name in DETAIL:
                cycles = profile.detail_cycles[name]
                assert 0 < cycles <= generation, (name, cycles, generation)
                print(f"    {name:29s} {profile.calls[name]:6d} calls {cycles / CLOCK * 1000:8.2f} ms {cycles / generation * 100:5.1f}% of generation")
            remaining = generation - sum(profile.detail_cycles.values())
            assert remaining >= 0, remaining
            print(f"    remaining generation work     {remaining / CLOCK * 1000:8.2f} ms {remaining / generation * 100:5.1f}%")
            return profile.stage_cycles, profile.detail_cycles
        finally:
            p.stop(save=False)


def main():
    rom = Path(sys.argv[1])
    names = symbols(rom.with_suffix(".noi"))
    missing = (set(STAGES) | set(DETAIL)) - names.keys()
    assert not missing, f"Missing GBDK symbols: {sorted(missing)}"
    stage_totals, detail_totals = defaultdict(int), defaultdict(int)
    for delay in SEEDS:
        stages, details = run(rom, names, delay)
        for key, value in stages.items():
            stage_totals[key] += value
        for key, value in details.items():
            detail_totals[key] += value
    print("PROFILE MEAN across four starts")
    for label, cycles in stage_totals.items():
        print(f"  {label:39s} {cycles / len(SEEDS) / CLOCK * 1000:8.2f} ms")
    for label, cycles in detail_totals.items():
        print(f"    {label:37s} {cycles / len(SEEDS) / CLOCK * 1000:8.2f} ms")


if __name__ == "__main__":
    main()
