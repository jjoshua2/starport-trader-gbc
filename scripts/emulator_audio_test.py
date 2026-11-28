#!/usr/bin/env python3
"""Verify Game Boy Color sound cues and the title screen mute control."""
import sys

from pyboy import PyBoy


NR51 = 0xFF25
NR52 = 0xFF26
CHANNEL_2_STEREO = 0x22
CHANNEL_2_ACTIVE = 0x02
MASTER_ENABLE = 0x80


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


def main(rom):
    emu = PyBoy(rom, window="null", sound_emulated=True)
    emu.set_emulation_speed(0)
    try:
        for _ in range(420):
            emu.tick(render=False)
            if emu.memory[NR51] == CHANNEL_2_STEREO:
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
    finally:
        emu.stop(save=False)
    print("PASS: Game Boy APU title motif and menu feedback, mute, and unmute")


if __name__ == "__main__":
    main(sys.argv[1])
