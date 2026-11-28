#!/usr/bin/env python3
"""Check the Game Boy Color soundtrack, effects and sound settings."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from pyboy import PyBoy

from emulator_defeat_test import open_hub_option, press, screen_lines


NR51 = 0xFF25
NR52 = 0xFF26
NR12 = 0xFF12
STEREO_CHANNELS_1_TO_3 = 0x77
CHANNEL_2_ACTIVE = 0x02
MUSIC_ACTIVE = 0x05
MASTER_ENABLE = 0x80
DOCK_ENVELOPE = 0x35
ENCOUNTER_ENVELOPE = 0x23


def tick_for_audio(emu, frames):
    audible = False
    for _ in range(frames):
        emu.tick(render=False)
        audible |= bool(emu.sound.ndarray.any())
    return audible


def tap(emu, button):
    emu.button_press(button)
    audible = tick_for_audio(emu, 3)
    emu.button_release(button)
    # A title redraw uploads background tiles across multiple frames.
    return tick_for_audio(emu, 45) or audible


def start(rom):
    emu = PyBoy(str(rom), window="null", sound_emulated=True)
    emu.set_emulation_speed(0)
    return emu


def check_music(emu, envelope):
    for _ in range(120):
        emu.tick(render=False)
        if emu.memory[NR12] == envelope and (emu.memory[NR52] & MUSIC_ACTIVE) == MUSIC_ACTIVE:
            assert tick_for_audio(emu, 12), "Music channels did not produce samples"
            return
    raise AssertionError(f"Music with envelope 0x{envelope:02x} did not start in both channels")


def check_dock_and_encounter(rom):
    emu = start(rom)
    try:
        for _ in range(420):
            emu.tick(render=False)
            if emu.memory[NR51] == STEREO_CHANNELS_1_TO_3:
                break
        else:
            raise AssertionError("Title did not initialize Game Boy audio")

        assert emu.memory[NR52] & MASTER_ENABLE, "APU was not enabled by default"
        for _ in range(120):
            emu.tick(render=False)
            if emu.memory[NR52] & CHANNEL_2_ACTIVE:
                break
        else:
            raise AssertionError("Title did not start its motif after loading the mural")

        assert tick_for_audio(emu, 24), "Title motif produced no audio samples"
        emu.tick(45, render=False)
        assert not tick_for_audio(emu, 2), "Title motif did not end in silence"
        tap(emu, "b")
        assert not (emu.memory[NR52] & MASTER_ENABLE), "Title B did not mute audio"
        assert not tap(emu, "select"), "Muted commander setup played a cue"
        assert not tap(emu, "b"), "Returning to the title played a muted cue"
        assert tap(emu, "b"), "Unmuting did not play the confirmation cue"
        assert emu.memory[NR52] & MASTER_ENABLE, "APU stayed off after unmuting"
        assert tap(emu, "select"), "Navigating after unmuting produced no audio"

        press(emu, "up")
        press(emu, "right")
        press(emu, "right")
        assert any("IMPOSSIBLE" in line for line in screen_lines(emu))
        press(emu, "a", settle=6000)
        assert "Credits: 1000" in screen_lines(emu)
        check_music(emu, DOCK_ENVELOPE)
        emu.tick(970, render=False)  # One complete 960-frame loop.
        check_music(emu, DOCK_ENVELOPE)

        open_hub_option(emu, "MARKET")
        check_music(emu, DOCK_ENVELOPE)
        press(emu, "b")
        for _ in range(12):
            open_hub_option(emu, "GALAXY MAP")
            press(emu, "a")
            press(emu, "a", settle=900)
            if "SPACE ENCOUNTER" in screen_lines(emu):
                check_music(emu, ENCOUNTER_ENVELOPE)
                break
            open_hub_option(emu, "SHIPYARD")
            press(emu, "a")
            press(emu, "b")
        else:
            raise AssertionError("No encounter to verify its music")
    finally:
        emu.stop(save=False)


def check_music_off(rom):
    emu = start(rom)
    try:
        emu.tick(420, render=False)
        press(emu, "right")
        assert "SEL: MUSIC ON" in screen_lines(emu)
        press(emu, "select")
        assert "SEL: MUSIC OFF" in screen_lines(emu)
        press(emu, "b")
        tap(emu, "b")  # Master mute and unmute must preserve music-off.
        tap(emu, "b")
        press(emu, "start", settle=6000)
        assert "Credits: 1000" in screen_lines(emu)
        assert not tick_for_audio(emu, 90), "Music still played with the music setting off"
        assert tap(emu, "down"), "Turning off music removed menu effects"
        assert not (emu.memory[NR52] & MUSIC_ACTIVE), "Music channels stayed active"
    finally:
        emu.stop(save=False)


def main(build_rom):
    with TemporaryDirectory(prefix="starport-audio-") as temp:
        rom = Path(temp) / "soundtrack.gbc"
        shutil.copyfile(build_rom, rom)
        check_dock_and_encounter(rom)
        check_music_off(rom)
    print("PASS: title and menu cues, looping dock and encounter music, music toggle and mute")


if __name__ == "__main__":
    main(sys.argv[1])
