#!/usr/bin/env python3
"""Actual-ROM sound authorization and rare terminal outcomes.
Read-only hooks observe private calculation and sequencer calls; no game
state, APU registers, RNG or save records are patched during play.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from contextlib import contextmanager
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_audio_test import start, MUSIC_ACTIVE
from emulator_defeat_test import graphical_footer, open_title_menu, press, screen_lines, title_state
from emulator_interrupted_save import cartridge
from profile_startup import symbols

NR22, NR43, NR52 = 0xFF17, 0xFF22, 0xFF26
PULSE, NOISE = 0x02, 0x08
WIN_NOISE, LOSS_NOISE, RESCUE_PULSE = 0x66, 0x75, 0x56


class Trace:
    """Observe exact calls; assert outside the Cython hook callbacks."""
    def __init__(self, p, names):
        self.private = False
        self.begun = self.ended = self.played = self.private_audio = 0
        self.errors = []
        for name, callback in (("st_auto_capture_begin", self.begin),
                               ("st_auto_capture_end", self.end),
                               ("st_audio_play", self.play)):
            assert name in names, ("missing linker symbol", name)
            p.hook_register(*names[name], callback, None)

    def begin(self, _):
        if self.private:
            self.errors.append("nested private round")
        self.private = True
        self.begun += 1

    def end(self, _):
        if not self.private:
            self.errors.append("private round ended without beginning")
        self.private = False
        self.ended += 1

    def play(self, _):
        self.played += 1
        if self.private:
            self.private_audio += 1

    def check(self):
        assert not self.errors and self.private_audio == 0, (self.errors, self.private_audio)
        assert not self.private and self.begun == self.ended, (self.begun, self.ended)


class Probe:
    def __init__(self, p):
        self.p = p
        self.noise = set()
        self.pulse = set()
        self.win_audible = self.loss_audible = self.rescue_audible = False

    def tick(self):
        p = self.p
        p.tick(1, render=False)
        state = p.memory[NR52]
        assert not (state & MUSIC_ACTIVE), "Music unexpectedly enabled"
        audible = bool(p.sound.ndarray.any())
        if state & NOISE:
            polynomial = p.memory[NR43]
            self.noise.add(polynomial)
            self.win_audible |= polynomial == WIN_NOISE and audible
            self.loss_audible |= polynomial == LOSS_NOISE and audible
        if state & PULSE:
            envelope = p.memory[NR22]
            self.pulse.add(envelope)
            self.rescue_audible |= envelope == RESCUE_PULSE and audible

    def action(self, button, frames=180):
        self.p.button_press(button)
        try:
            for i in range(frames):
                self.tick()
                if i == 1:
                    self.p.button_release(button)
        finally:
            self.p.button_release(button)


@contextmanager
def contact(rom, planner, fixture):
    with TemporaryDirectory(prefix="starport-committed-audio-") as directory:
        local = Path(directory) / "contact.gbc"
        shutil.copyfile(rom, local)
        data = subprocess.check_output([str(planner.resolve()), fixture])
        assert len(data) == 32768
        local.with_suffix(".gbc.ram").write_bytes(data)
        p = start(local)
        try:
            p.tick(420, render=False)
            open_title_menu(p)
            press(p, "right")
            assert "Select: Music ON" in screen_lines(p)
            press(p, "select")
            assert "Select: Music OFF" in screen_lines(p)
            press(p, "b")
            press(p, "a", settle=1200)
            assert "Battle round: 0" in screen_lines(p), screen_lines(p)
            assert not (p.memory[NR52] & (MUSIC_ACTIVE | PULSE | NOISE))
            yield p, local
        finally:
            p.stop(save=False)


def check_cancelled_wreck(rom, planner, names):
    # Real rules guarantee a nonterminal first attack and a recoverable
    # wreck on the second. Cancel only after private preparation finished.
    with contact(rom, planner, "--continuous-wreck-auto") as (p, _):
        initial = cartridge(p)
        assert "Enemy hull: 1" in screen_lines(p)
        trace = Trace(p, names)
        probe = Probe(p)
        p.button_press("select")
        try:
            for frame in range(1, 181):
                probe.tick()
                if frame == 2:
                    p.button_release("select")
                rows = screen_lines(p)
                if ("AUTO ATTACK" in rows and "Battle round: 1" in rows and
                        graphical_footer(p) == "A: Stop B: Stop" and trace.ended):
                    break
            else:
                raise AssertionError(("private terminal round not prepared", trace.ended, screen_lines(p)))
        finally:
            p.button_release("select")
        assert trace.ended == 1, (trace.ended, screen_lines(p))
        trace.check()
        assert WIN_NOISE not in probe.noise, "Win heard during private calculation"
        assert cartridge(p) == initial

        calls_before = trace.played
        cancel = Probe(p)
        cancel.action("b", 150)
        trace.check()
        rows = screen_lines(p)
        assert "Battle round: 1" in rows and "Enemy hull: 1" in rows, rows
        assert graphical_footer(p) != "A: Stop B: Stop" and "Opponent defeated" not in rows
        assert not any("Bounty" in row for row in rows), "Cancelled round leaked its bounty"
        assert WIN_NOISE not in cancel.noise, "Cancelled round leaked explosion"
        assert trace.played == calls_before, "Consumed stop emitted a new result cue"
        assert not (p.memory[NR52] & (PULSE | NOISE))
        assert cartridge(p) == initial, "Private round wrote SRAM"

        # Authorize the identical round; native noise and PCM must
        # accompany the real result, without an intermediate checkpoint.
        revealed = Probe(p)
        revealed.action("a", 180)
        rows = screen_lines(p)
        assert "Battle round: 2" in rows and "Enemy hull: 0" in rows, rows
        assert "Bounty +450 cr" in rows and "SALVAGE HOLD" in rows
        assert revealed.win_audible, ("missing authorized explosion", revealed.noise)
        assert trace.played > calls_before
        trace.check()
        assert cartridge(p) == initial
        assert not (p.memory[NR52] & (PULSE | NOISE))
        print("PASS: genuinely prepared terminal round cancelled silently; same authorized round emits real explosion", flush=True)

    # Uninterrupted automatic control proves the auto-reveal path too.
    with contact(rom, planner, "--continuous-wreck-auto") as (p, _):
        initial = cartridge(p)
        trace = Trace(p, names)
        probe = Probe(p)
        probe.action("select", 180)
        trace.check()
        assert trace.ended == 1, trace.ended
        rows = screen_lines(p)
        assert "Battle round: 2" in rows and "Enemy hull: 0" in rows, rows
        assert "Bounty +450 cr" in rows and probe.win_audible, (rows, probe.noise)
        assert cartridge(p) == initial
        print("PASS: automatic authorized terminal round emits explosion; no intermediate SRAM write", flush=True)


def check_terminal(rom, planner, rescue):
    mode = "rescue" if rescue else "defeat"
    with contact(rom, planner, "--continuous-audio-" + mode) as (p, local):
        initial = cartridge(p)
        rows = screen_lines(p)
        assert any(row.startswith("Your hull: 1/") for row in rows), rows
        probe = Probe(p)
        # Read the rescue message while it still overlays the port.
        probe.action("a", 120 if rescue else 240)
        rows = screen_lines(p)
        if rescue:
            assert "Escape pod recovered" in rows and "Credits: 500" in rows, rows
            assert any(row.startswith("Flea ") for row in rows), rows
            assert probe.rescue_audible, ("missing rescue cue", probe.pulse)
            assert LOSS_NOISE not in probe.noise, "Rescue played final defeat noise"
            for _ in range(120):
                probe.tick()
            assert "Escape pod recovered" not in screen_lines(p)
            assert LOSS_NOISE not in probe.noise
        else:
            assert "SHIP DESTROYED" in rows, rows
            assert probe.loss_audible, ("missing defeat noise", probe.noise)
            assert RESCUE_PULSE not in probe.pulse, "Defeat played rescue cue"
        assert not (p.memory[NR52] & (PULSE | NOISE))
        committed = cartridge(p)
        assert committed[:8192] != initial[:8192], "Terminal outcome was not saved"
        assert committed[8192:] == initial[8192:], "Terminal outcome changed another career"

        # Reboot the actual committed bytes, not a fabricated result.
        resumed_rom = local.with_name("cold.gbc")
        shutil.copyfile(rom, resumed_rom)
        resumed_rom.with_suffix(".gbc.ram").write_bytes(committed)
        cold = start(resumed_rom)
        try:
            cold.tick(420, render=False)
            assert title_state(cold) == ("active" if rescue else "result")
            resumed = Probe(cold)
            resumed.action("a", 240)
            rows = screen_lines(cold)
            if rescue:
                assert "Credits: 500" in rows and any(row.startswith("Flea ") for row in rows), rows
            else:
                assert "SHIP DESTROYED" in rows, rows
            assert not resumed.win_audible and not resumed.loss_audible and not resumed.rescue_audible
            assert cartridge(cold) == committed, "Viewing committed result changed save"
        finally:
            cold.stop(save=False)
        print(f"PASS: actual {mode} cue, durable checkpoint and no replay of terminal cue on cold resume", flush=True)


def main(rom, planner):
    rom, planner = rom.resolve(), planner.resolve()
    names = symbols(rom.with_suffix(".noi"))
    check_cancelled_wreck(rom, planner, names)
    check_terminal(rom, planner, True)
    check_terminal(rom, planner, False)


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:3]))
