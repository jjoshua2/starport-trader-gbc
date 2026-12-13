#!/usr/bin/env python3
"""Check the Game Boy Color soundtrack, effects and sound settings."""
from pathlib import Path
import re
import shutil
import sys
from tempfile import TemporaryDirectory

from pyboy import PyBoy

from emulator_defeat_test import open_title_menu, assert_title_slot
from emulator_defeat_test import open_hub_option, press, screen_lines, save_and_exit_port
from emulator_interrupted_save import cartridge


NR51 = 0xFF25
NR52 = 0xFF26
NR12 = 0xFF12
NR22 = 0xFF17
BORROW_ENVELOPE = 0x42
REPAY_ENVELOPE = 0x43
DENIED_ENVELOPE = 0x61
SAVE_ENVELOPE = 0x46
STEREO_CHANNELS_ALL = 0xFF
CHANNEL_4_ACTIVE = 0x08
NR43 = 0xFF22
WARP_NOISE = 0x55
COMBAT_NOISE = 0x2B
CHANNEL_2_ACTIVE = 0x02
MUSIC_ACTIVE = 0x05
MASTER_ENABLE = 0x80
# Independent expected envelope and loop length in delivered VBlanks.
THEMES = {
    "dock": (0x36, 3456), "encounter": (0x43, 1536),
    "title": (0x45, 1792), "navigation": (0x37, 2560),
    "quest": (0x35, 2048), "victory": (0x55, 896),
    "retirement": (0x46, 1408), "defeat": (0x34, 1536),
}


def check_score_lengths():
    """No implicit zero-fill notes, invalid pitches, drift or repeated halves."""
    src = Path(__file__).resolve().parents[1] / "src"
    source = (src / "audio_score.h").read_text()
    songs = re.findall(r"SONG\((\w+),\s*(\d+),\s*(0x[\da-f]+),", source)
    assert [name for name, _, _ in songs] == list(THEMES)
    bass_frames = {}
    for name, speed, envelope in songs:
        bass_frames[name] = 0
        body = source.split("static const STBar " + name + "[] = {")[1].split("};")[0]
        bars = re.findall(r"\{\{([^}]+)\},\s*\{([^}]+)\},\s*\{([^}]+)\}, (\w+)\}", body)
        assert len(bars) == body.count("{{"), name
        assert (int(envelope, 16), len(bars) * 16 * int(speed)) == THEMES[name], name
        for i, (lead, bass, reply, rhythm) in enumerate(bars):
            for voice, length, pattern in [
                    (lead, 16, r"[HR]|[A-G][sb]?[3-5]|P\([A-G][sb]?[3-5]\)"),
                    (bass, 8, r"[HR]|[A-G][sb]?[2-4]"),
                    (reply, 8, r"R|[A-G][sb]?[3-5]")]:
                notes = [note.strip() for note in voice.split(",")]
                assert len(notes) == length and notes[0] != "H", (name, i, notes)
                assert all(re.fullmatch(pattern, note) for note in notes), (name, i, notes)
            # Each bass slot covers two steps. A tie preserves either a
            # sounding note or a rest. Each bar starts with an explicit slot.
            sounding = False
            for key in map(str.strip, bass.split(",")):
                if key != "H":
                    sounding = key != "R"
                if sounding:
                    bass_frames[name] += 2 * int(speed)
        for voice in zip(*bars):
            assert voice[:len(bars)//2] != voice[len(bars)//2:], (name, "repeated part", voice)
    effects = (src / "audio.c").read_text()
    cues = re.findall(r"static const STFx (\w+)\[\] = \{([^}]+)\}", effects)
    table = effects.split("static const STCue cues")[1].split("};")[0]
    entries = re.findall(r"CUE\((\w+),", table)
    # The source includes the review-only cue after the 57 cartridge cues.
    assert len(entries) == 58 and entries[-1] == "achievement"
    assert sorted(entries) == sorted(name for name, _ in cues)
    # Reject a reordered directory even if the cue count still matches.
    ids = re.findall(r"^    ST_AUDIO_(\w+),", (src / "audio.h").read_text(), re.M)
    aliases = {"TITLE": "title_call", "QUEST": "quest_call", "SAVE": "saved"}
    assert entries == [aliases.get(name, name.lower()) for name in ids]
    for name, body in cues:
        gates = re.findall(r"(?:PIN|BELL|BODY|GAP|GLIDE)\((?:\w+,)?(\d+)(?:,0x\w+)?\)", body)
        assert 0 < len(gates) == body.count("(") < 256, name
        assert all(0 < int(t) < 64 for t in gates), name
    return bass_frames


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


def expect_effect(emu, button, envelope):
    """Observe a particular result envelope while the action redraws."""
    seen = False
    patches = []
    audible = False
    emu.button_press(button)
    for i in range(180):
        emu.tick(render=False)
        if i == 2:
            emu.button_release(button)
        patch = emu.memory[NR22]
        if emu.memory[NR52] & CHANNEL_2_ACTIVE and (not patches or patch != patches[-1]):
            patches.append(patch)
        if patch == envelope:
            seen = True
            audible |= bool(emu.sound.ndarray.any())
    assert seen and audible, (button, hex(envelope), screen_lines(emu))
    # A foreground-only player can lose middle notes during redraw.
    if envelope == BORROW_ENVELOPE:
        assert patches == [0x42, 0x32, 0x21], (button, patches)
    if envelope == REPAY_ENVELOPE:
        assert patches == [0x43, 0x32, 0x31], (button, patches)


def start(rom):
    emu = PyBoy(str(rom), window="null", sound_emulated=True)
    emu.set_emulation_speed(0)
    return emu


def check_music(emu, envelope):
    for _ in range(240):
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
            if emu.memory[NR51] == STEREO_CHANNELS_ALL:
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
        assert emu.memory[NR22] in (0, 0x23), "Title motif did not yield to the score"
        check_music(emu, THEMES["title"][0])
        emu.tick(THEMES["title"][1] + 10, render=False)
        check_music(emu, THEMES["title"][0])
        open_title_menu(emu)
        tap(emu, "b")
        assert not (emu.memory[NR52] & MASTER_ENABLE), "Title B did not mute audio"
        assert not tap(emu, "select"), "Muted commander setup played a cue"
        assert not tap(emu, "left"), "Muted point removal played a cue"
        assert not tap(emu, "right"), "Muted completion played a cue"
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
        check_music(emu, THEMES["dock"][0])
        emu.tick(THEMES["dock"][1] + 10, render=False)
        check_music(emu, THEMES["dock"][0])

        open_hub_option(emu, "MARKET")
        check_music(emu, THEMES["dock"][0])
        press(emu, "b")
        for _ in range(12):
            open_hub_option(emu, "GALAXY MAP")
            check_music(emu, THEMES["navigation"][0])
            press(emu, "a")
            check_music(emu, THEMES["navigation"][0])
            press(emu, "a", settle=900)
            if "SPACE ENCOUNTER" in screen_lines(emu):
                check_music(emu, THEMES["encounter"][0])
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
        open_title_menu(emu)
        press(emu, "right")
        assert "Select: Music ON" in screen_lines(emu)
        press(emu, "select")
        assert "Select: Music OFF" in screen_lines(emu)
        press(emu, "b")
        tap(emu, "b")  # Master mute and unmute must preserve music-off.
        tap(emu, "b")
        press(emu, "start", settle=6000)
        assert "Credits: 1000" in screen_lines(emu)
        assert not tick_for_audio(emu, 90), "Music still played with the music setting off"
        assert tap(emu, "down"), "Turning off music removed menu effects"
        assert not (emu.memory[NR52] & MUSIC_ACTIVE), "Music channels stayed active"
        open_hub_option(emu, "BANK")
        # A real borrow, then repayment; a further repayment is unavailable.
        expect_effect(emu, "a", BORROW_ENVELOPE)
        expect_effect(emu, "select", REPAY_ENVELOPE)
        expect_effect(emu, "select", DENIED_ENVELOPE)
        press(emu, "b")
        expect_effect(emu, "start", SAVE_ENVELOPE)
        assert not (emu.memory[NR52] & MUSIC_ACTIVE)
    finally:
        emu.stop(save=False)


def expect_noise(emu, button, polynomial):
    """Real controller action, independently active pulse/noise channels."""
    active = 0
    overlap = audible = False
    emu.button_press(button)
    for i in range(120):
        emu.tick(render=False)
        if i == 2:
            emu.button_release(button)
        state = emu.memory[NR52]
        if state & CHANNEL_4_ACTIVE:
            active += 1
            assert emu.memory[NR43] == polynomial, (hex(emu.memory[NR43]), hex(polynomial))
            overlap |= bool(state & CHANNEL_2_ACTIVE)
            audible |= bool(emu.sound.ndarray.any())
        assert not (state & MUSIC_ACTIVE), "Music leaked into the practice drill"
    assert 1 <= active <= 20, ("Noise length", active)
    assert overlap and audible, "Noise did not layer with the pulse effect"
    assert not (emu.memory[NR52] & CHANNEL_4_ACTIVE), "Noise channel stuck on"


def check_practice_noise(rom, muted=False):
    """Deterministic flight drill, no fabricated encounter or memory writes."""
    emu = start(rom)
    try:
        emu.tick(420, render=False)
        open_title_menu(emu)
        if muted:
            press(emu, "b")
            assert not (emu.memory[NR52] & MASTER_ENABLE)
        press(emu, "right")
        press(emu, "select")
        assert "Select: Music OFF" in screen_lines(emu)
        before = cartridge(emu)
        for button in ("down", "left", "a", "a", "right", "a"):
            press(emu, button)
        assert any("WARP TO" in line for line in screen_lines(emu))
        if muted:
            assert not tap(emu, "a"), "Muted warp produced audio"
            assert not (emu.memory[NR52] & (MASTER_ENABLE | CHANNEL_4_ACTIVE))
            emu.tick(180, render=False)
            assert "TRAINING PORT B" in screen_lines(emu)
            assert cartridge(emu) == before
            return
        expect_noise(emu, "a", WARP_NOISE)
        assert "TRAINING PORT B" in screen_lines(emu)
        # Sell the one unit, service the training ship, fit the laser.
        for button in ("left", "right", "a", "a", "a", "a", "a", "a"):
            press(emu, button)
        assert "PRACTICE CONTACT" in screen_lines(emu), screen_lines(emu)
        expect_noise(emu, "a", COMBAT_NOISE)
        assert "AUTO PAUSED" in screen_lines(emu)
        assert cartridge(emu) == before, "Audio practice changed a real save"
        assert not tick_for_audio(emu, 30), "Effects stayed audible after the drill action"
    finally:
        emu.stop(save=False)


def check_persistence(rom):
    bank=8192
    settings=bank-2
    selector=bank-1
    ram=rom.with_suffix(".gbc.ram")
    # Save one real career before testing presentation settings. No UI
    # preference or selector write may alter any career record.
    emu=start(rom)
    emu.tick(420)
    press(emu,"start",settle=6000)
    save_and_exit_port(emu,settle=1200)
    before=cartridge(emu)
    open_title_menu(emu)
    press(emu,"b")
    assert not (emu.memory[NR52]&MASTER_ENABLE)
    press(emu,"right")
    press(emu,"select")
    press(emu,"a")
    assert "Select: Music OFF" in screen_lines(emu)
    assert "Reduced motion: ON" in screen_lines(emu)
    press(emu,"b")
    press(emu,"up")
    press(emu,"down")
    press(emu,"a",settle=1200)
    assert_title_slot(emu,1)
    after=cartridge(emu)
    assert after[:settings]==before[:settings] and after[bank:]==before[bank:]
    assert after[settings]==0x9c and after[selector]==0xa9, after[settings:bank]
    emu.stop(save=False)
    ram.write_bytes(after)
    emu=start(rom)
    emu.tick(420)
    open_title_menu(emu)
    assert "B: SOUND OFF" in screen_lines(emu)
    assert not (emu.memory[NR52]&MASTER_ENABLE)
    assert_title_slot(emu,1)
    press(emu,"right")
    assert "Select: Music OFF" in screen_lines(emu)
    assert "Reduced motion: ON" in screen_lines(emu)
    assert "Start: Credits" in screen_lines(emu)
    press(emu,"start")
    rows=screen_lines(emu)
    for label in ("CREDITS & LICENSE","STARPORT TRADER","Trader, Palm 1.2.2",
                  "(C) 2000-2005","Pieter Spronck","GPL-2.0-or-later",
                  "No warranty.","Source with ROM.","Left: Back","B: Back"):
        assert label in rows, (label,rows)
    press(emu,"a")  # Credits cannot start a game or toggle settings.
    assert "CREDITS & LICENSE" in screen_lines(emu)
    press(emu,"select")
    assert "CREDITS & LICENSE" in screen_lines(emu)
    press(emu,"left")
    assert "FLIGHT CONTROLS" in screen_lines(emu)
    press(emu,"start")
    press(emu,"b")
    assert "FLIGHT CONTROLS" in screen_lines(emu)
    assert "Select: Music OFF" in screen_lines(emu)
    assert "Reduced motion: ON" in screen_lines(emu)
    assert cartridge(emu)==after, "Passive boot/credits/browsing wrote SRAM"
    press(emu,"b")
    press(emu,"b")
    assert emu.memory[NR52]&MASTER_ENABLE
    press(emu,"right")
    assert "Select: Music OFF" in screen_lines(emu), "Unmute changed music"
    emu.stop(save=False)
    # Any one flipped bit in either codeword must be rejected. The other
    # field remains independent and neither fault may repair/write on boot.
    for offset in (settings,selector):
        for bit in range(8):
            raw=bytearray(after)
            raw[offset]^=1<<bit
            ram.write_bytes(raw)
            emu=start(rom)
            emu.tick(420)
            assert_title_slot(emu,0 if offset==selector else 1)
            rows=screen_lines(emu)
            assert ("B: SOUND ON" in rows)==(offset==settings),rows
            press(emu,"right")
            rows=screen_lines(emu)
            assert ("Select: Music ON" in rows)==(offset==settings),rows
            assert ("Reduced motion: ON" in rows)==(offset==selector),rows
            assert cartridge(emu)==bytes(raw), "Invalid metadata changed SRAM on boot"
            emu.stop(save=False)
    print("PASS: cartridge audio/motion, independent selector, 16 single-bit faults and cold boot without record writes")


def main(build_rom):
    check_score_lengths()
    with TemporaryDirectory(prefix="starport-audio-") as temp:
        rom = Path(temp) / "soundtrack.gbc"
        shutil.copyfile(build_rom, rom)
        check_dock_and_encounter(rom)
        check_music_off(rom)
        check_practice_noise(rom)
        check_practice_noise(rom, muted=True)
        persistent=Path(temp)/"persistent.gbc"
        shutil.copyfile(build_rom,persistent)
        check_persistence(persistent)
    print("PASS: title/menu cues, looping scene music, bank/save effects, pulse+noise drill, music toggle and mute")


if __name__ == "__main__":
    main(sys.argv[1])
