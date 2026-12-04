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

from emulator_defeat_test import boot, screen_lines, title_state, open_title_menu

CLOCK = 8388608
SEEDS = (0, 17, 59, 103)
STAGES = {
    "st_game_new_commander": "begin commander initialization",
    "st_generate_galaxy": "clear and initialize commander",
    "st_find_start": "galaxy placement, stock and shuffle",
    "st_game_quotes": "select starting port and initialize ship",
    "st_campaign_init": "initial market quotes",
    "st_mercenary_init": "campaign, invasion and Wild placement",
    "st_cargo_quests_init": "mercenary initialization",
    "st_campaign_lottery_init": "cargo quest placement",
    "st_boss_init": "lottery placement",
    "st_scarab_init": "boss placement",
    "st_experiment_init": "Scarab placement",
    "st_sram_save": "experiment and loading housekeeping",
}
DETAIL = ("st_random", "st_initial_stock")
STOCK_FAST = "st_stock_for_allowed"
FAST_RNG = "st_rng_bounded8_fast"
FAST_PLACEMENT = "st_placement_row_fast"


def reference_rng(state, limit):
    """Independent reference for one bounded byte draw and every rejection."""
    a, b, c, d = state
    mask = (1 << limit.bit_length()) - 1
    while True:
        t = a ^ ((a << 1) & 255)
        a, b, c, d = b, c, d, d ^ (d >> 3) ^ t ^ (t >> 1)
        value = ((d + a) & 255) & mask
        if value <= limit:
            return bytes((a, b, c, d)), value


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
        self.detail = ("st_random", STOCK_FAST if STOCK_FAST in names else "st_initial_stock")
        if FAST_PLACEMENT in names:
            self.detail += (FAST_PLACEMENT,)
        self.placement_expected = None
        self.placement_verified = 0
        self.last = None
        self.stage_cycles = defaultdict(int)
        self.detail_cycles = defaultdict(int)
        self.calls = defaultdict(int)
        self.exits = defaultdict(int)
        self.error = None
        self.active = {}
        self.rng_expected = None
        self.rng_verified = 0
        self.direct_rng_calls = 0
        self.extra_rng_verified = 0
        self.return_hooks = set()
        self.finished = False
        self.next_stage = 0
        for name in STAGES:
            bank, addr = names[name]
            assert (bank == 0 and addr < 0x4000) or (bank > 0 and 0x4000 <= addr < 0x8000), (name, bank, addr)
            p.hook_register(bank, addr, self.checked(self.stage), name)
        for name in self.detail + ((FAST_RNG,) if FAST_RNG in names else ()):
            bank, addr = names[name]
            assert bank == 0 and addr < 0x4000, (name, bank, addr)
            p.hook_register(bank, addr, self.checked(self.enter), name)

    def checked(self, callback):
        # Cython hook dispatch does not reliably propagate callback errors.
        def invoke(context):
            if self.error is not None:
                return
            try:
                callback(context)
            except Exception as error:
                self.error = error
        return invoke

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
        if self.finished or not self.last:
            return
        if self.last[0] != "st_generate_galaxy" and name != FAST_RNG:
            return
        sp = self.p.register_file.SP
        ret = self.p.memory[sp] | self.p.memory[sp + 1] << 8
        assert 0x150 <= ret < 0x4000, (name, ret)
        assert name not in self.active, ("unexpected recursive call", name)
        self.calls[name] += 1
        self.active[name] = (ret, self.p._cycles())
        if name == FAST_RNG:
            state = self.p.memory[sp + 2] | self.p.memory[sp + 3] << 8
            limit = self.p.memory[sp + 4]
            assert 0xc000 <= state <= 0xdffc, hex(state)
            expected, value = reference_rng(bytes(self.p.memory[state:state + 4]), limit)
            self.rng_expected = (state, expected, value)
        if name == FAST_PLACEMENT:
            page, wx, wy, first, count, close = self.p.memory[sp+2:sp+8]
            base = page << 8
            assert 0xd000 <= base and base+512 <= 0xe000, (hex(base), sp)
            assert 1 <= wx <= 148 and 1 <= wy <= 108
            assert 1 <= count <= 3 and first//16 < 7 and first%16+count <= 10
            assert close in (0, 1)
            grid = bytes(self.p.memory[base:base+512])
            # Independent squared-distance row oracle; no radius tables.
            expected = close
            for cell in range(first, first+count):
                j = grid[cell]
                visited = set()
                while j < 120:
                    assert j not in visited, ("spatial link cycle", j)
                    visited.add(j)
                    dx, dy = grid[256+j]-wx, grid[384+j]-wy
                    sq = dx*dx+dy*dy
                    if sq <= 49:
                        expected = 2
                        break
                    if sq < 169:
                        expected = 1
                    j = grid[128+j]
                if expected == 2:
                    break
            self.placement_expected = (base, grid, expected, sp)
        if ret not in self.return_hooks:
            self.p.hook_register(0, ret, self.checked(self.leave), ret)
            self.return_hooks.add(ret)

    def leave(self, address):
        # SDCC call(1) can pop stack arguments in the callee, so the
        # post-return SP need not equal entry SP+2. These two routines
        # are nonrecursive and their unique fixed-bank callsites are exact.
        for name, (ret, start) in tuple(self.active.items()):
            if address == ret:
                if name == FAST_RNG:
                    state, expected, value = self.rng_expected
                    assert bytes(self.p.memory[state:state + 4]) == expected, (state, expected)
                    actual = (self.p.register_file.D << 8) | self.p.register_file.E
                    assert actual == value, (actual, value)
                    self.rng_expected = None
                    if self.last[0] == "st_generate_galaxy":
                        self.rng_verified += 1
                        if "st_random" not in self.active:
                            self.detail_cycles["st_random"] += self.p._cycles() - start
                            self.direct_rng_calls += 1
                    else:
                        self.extra_rng_verified += 1
                else:
                    if name == FAST_PLACEMENT:
                        base, grid, expected, sp = self.placement_expected
                        actual = (self.p.register_file.D << 8) | self.p.register_file.E
                        assert actual == expected, ("placement row verdict", actual, expected)
                        assert bytes(self.p.memory[base:base+512]) == grid, "placement mutated grid"
                        assert self.p.register_file.SP == sp+2, "placement stack imbalance"
                        self.placement_expected = None
                        self.placement_verified += 1
                    self.detail_cycles[name] += self.p._cycles() - start
                self.exits[name] += 1
                del self.active[name]


def run(rom, names, delay):
    with TemporaryDirectory(prefix="starport-profile-") as temp:
        local = Path(temp) / "profile.gbc"
        shutil.copyfile(rom, local)
        p = boot(local)
        try:
            assert title_state(p)=="empty"
            assert hasattr(p, "_cycles"), "Use pinned PyBoy 2.9.0"
            profile = Profile(p, names)
            p.tick(delay, render=False)
            p.button_press("start")
            p.tick(2, render=False)
            p.button_release("start")
            for frames in range(1, 1801):
                p.tick(1, render=False)
                if profile.error is not None:
                    raise RuntimeError('Profiler hook failed') from profile.error
                if profile.finished:
                    break
            else:
                raise AssertionError("Startup profiling never reached initial save")
            assert not profile.active, profile.active
            assert profile.calls[profile.detail[1]], profile.calls
            assert profile.calls == profile.exits, (profile.calls, profile.exits)
            if FAST_RNG in names:
                assert profile.rng_verified == profile.calls["st_random"] + profile.direct_rng_calls
                assert profile.rng_verified + profile.extra_rng_verified == profile.calls[FAST_RNG]
                print(f'PASS: {profile.rng_verified} generation and {profile.extra_rng_verified} other startup ROM fast RNG draws match independent state/result reference')
            if FAST_PLACEMENT in names:
                assert profile.placement_verified == profile.calls[FAST_PLACEMENT] > 0
                print(f"PASS: {profile.placement_verified} real ROM placement row verdicts, read-only grid and balanced stack")
            assert len(profile.stage_cycles) == len(STAGES) - 1, profile.stage_cycles
            total = sum(profile.stage_cycles.values())
            # Detail counters are inclusive within the generation stage,
            # never add them to the stage totals.
            print(f"PROFILE seed-delay {delay}: {total / CLOCK:.3f}s initialization")
            for label, cycles in profile.stage_cycles.items():
                print(f"  {label:39s} {cycles / CLOCK * 1000:8.2f} ms {cycles / total * 100:5.1f}%")
            generation = profile.stage_cycles[STAGES["st_find_start"]]
            for name in profile.detail:
                cycles = profile.detail_cycles[name]
                assert 0 < cycles <= generation, (name, cycles, generation)
                calls=profile.calls[name]+(profile.direct_rng_calls if name=="st_random" else 0)
                print(f"    {name:29s} {calls:6d} calls {cycles / CLOCK * 1000:8.2f} ms {cycles / generation * 100:5.1f}% of generation")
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
