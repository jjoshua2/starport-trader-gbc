#!/usr/bin/env python3
"""Check actual native notification sound, including interruption and mute.
Use the same review cartridge and controller actions as the visual
achievement test. Read-only symbol hooks count result requests; register
and PCM checks prove sound actually reaches the emulator.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys

from pyboy import PyBoy
from emulator_achievement_integrated import (
    expect, practice, port_notice, visible_map,
)
from emulator_autosave_test import buy_available
from emulator_defeat_test import open_title_menu, open_hub_option, press, screen_lines
from emulator_interrupted_save import cartridge
from profile_startup import symbols

NR22, NR52 = 0xFF17, 0xFF26
MASTER, PULSE2, MUSIC = 0x80, 0x02, 0x05


class AudioProbe:
    def __init__(self, p, muted):
        self.p = p
        self.muted = muted
        self.calls = 0
        self.heard = False

    def called(self, _):
        self.calls += 1

    def tick(self):
        self.p.tick(1)
        active = self.p.memory[NR52]
        audible = bool(self.p.sound.ndarray.any())
        if self.muted:
            assert not (active & MASTER) and not audible, "Muted notice emitted PCM"
        else:
            assert active & MASTER and not (active & MUSIC), "Wrong APU settings"
            if active & PULSE2 and self.p.memory[NR22] == 0x62 and audible:
                self.heard = True

    def wait_notice(self):
        for _ in range(500):
            self.tick()
            if port_notice(self.p):
                return
        raise AssertionError(("No committed notification", screen_lines(self.p)))

    def settle(self, frames):
        for _ in range(frames):
            self.tick()


def audio_boot(rom):
    p = PyBoy(str(rom), window="null", sound_emulated=True)
    p.set_emulation_speed(0)
    p.tick(420)
    return p


def configure(p, muted):
    open_title_menu(p)
    press(p, "right")
    expect(p, "Select: Music ON")
    press(p, "select")
    expect(p, "Select: Music OFF")
    press(p, "b")
    if muted:
        open_title_menu(p)
        press(p, "b")
        assert not (p.memory[NR52] & MASTER)


def check_cold_resume(p, names, muted):
    """Observe every delivered frame, including the initial A press.

    The controller emits its one ordinary confirmation BEFORE loading
    the saved career. Use that read-only symbol boundary, not the tone
    envelope alone, to distinguish it from any later achievement
    request, including a request suppressed by master mute.
    """
    probe = AudioProbe(p, muted)
    audio_addr = names["st_audio_play"]
    load_addr = names["st_ach_live_load"]
    calls_at_load = []

    def loaded(_):
        calls_at_load.append(probe.calls)

    p.hook_register(*audio_addr, probe.called, None)
    p.hook_register(*load_addr, loaded, None)
    p.button_press("a")
    try:
        for frame in range(1200 + 450):
            probe.tick()
            if frame == 1:
                p.button_release("a")
            assert not port_notice(p), ("Acknowledged award replayed on cold resume", frame)
            assert probe.calls <= 1 and not probe.heard, (
                "Unexpected fanfare or extra audio request on cold resume", frame, probe.calls)
        assert calls_at_load == [1], ("Resume must load once after its ordinary confirmation", calls_at_load)
        assert probe.calls == 1, ("Missing ordinary confirmation or replay", probe.calls)
        rows = screen_lines(p)
        assert any(row.startswith("Credits:") for row in rows), ("Career did not resume to port", rows)
        assert not (p.memory[NR52] & PULSE2), "Effect channel remained on after cold resume"
    finally:
        p.button_release("a")
        p.hook_deregister(*load_addr)
        p.hook_deregister(*audio_addr)


def scenario(source, names, muted):
    mode = "mute" if muted else "sound-on"
    with TemporaryDirectory(prefix="achievement-audio-" + mode) as tmp:
        local = Path(tmp) / "review.gbc"
        shutil.copyfile(source, local)
        p = audio_boot(local)
        try:
            # Follow the already accepted controller path: earn the
            # training award first, then create a career and buy cargo.
            practice(p)
            expect(p, "* FLIGHT SCHOOL! *", "Achievement earned")
            press(p, "a")
            press(p, "b")
            configure(p, muted)
            press(p, "start", settle=80)
            expect(p, "NEW COMMANDER", "Allocate 20 points")
            press(p, "a", settle=6000)
            expect(p, "Credits: 1000")
            open_hub_option(p, "MARKET")
            before = cartridge(p)
            buy_available(p)
            press(p, "b", settle=40)
            assert not port_notice(p)
            header = visible_map(p, 0, 3)
            scenery = visible_map(p, 3, 18)

            # During a quiet hub interval there is no other audio command.
            # Observe the real fanfare call and the actual output, not
            # just the notification tiles or a stale envelope register.
            probe = AudioProbe(p, muted)
            addr = names["st_audio_play"]
            p.hook_register(*addr, probe.called, None)
            try:
                probe.wait_notice()
                probe.settle(8)
                assert probe.calls == 1, ("Expected one fanfare request", probe.calls, mode)
                assert probe.heard == (not muted), ("Fanfare PCM", probe.heard, mode)
                assert visible_map(p, 3, 18) == scenery
                after_award = cartridge(p)
                assert after_award[:8192] != before[:8192], "Award was not durably saved"
                assert after_award[8192:] == before[8192:], "Foreign career changed"

                # D-pad interruption is an ordinary UI action and may
                # itself request a navigation cue. Count from after it.
                press(p, "down", settle=15)
                assert not port_notice(p) and visible_map(p, 0, 3) == header
                calls_after_input = probe.calls
                probe.heard = False
                probe.wait_notice()
                assert probe.calls == calls_after_input, "Same interrupted award replayed audio"
                probe.settle(210)
                assert not port_notice(p) and visible_map(p, 0, 3) == header
                probe.settle(450)
                assert not port_notice(p), "Acknowledged banner replayed"
                assert probe.calls == calls_after_input and not probe.heard, "Acknowledged fanfare replayed"
                assert not (p.memory[NR52] & PULSE2), "Effect channel remained on"
            finally:
                p.hook_deregister(*addr)
            p.stop(save=True)
            p = audio_boot(local)
            check_cold_resume(p, names, muted)
            print(f"PASS: {mode} genuine committed award, one request, correct PCM, "
                  "interruption/resume/acknowledgment and cold-resume silence", flush=True)
        finally:
            p.stop(save=False)


def main(source):
    names = symbols(source.with_suffix(".noi"))
    assert "st_audio_play" in names and "st_ach_live_load" in names
    scenario(source, names, False)
    scenario(source, names, True)


if __name__ == "__main__":
    main(Path(sys.argv[1]).resolve())
