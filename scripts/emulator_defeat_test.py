#!/usr/bin/env python3
"""Play into a combat defeat and verify the result after a cartridge restart."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from pyboy import PyBoy
from emulator_ending_art_test import check_ending_art


def boot(rom):
    emulator = PyBoy(str(rom), window="null", sound_emulated=False, fast_mode=True)
    emulator.set_emulation_speed(0)
    emulator.tick(420)
    return emulator


def press(emulator, button, settle=240):
    emulator.button_press(button)
    emulator.tick(2)
    emulator.button_release(button)
    emulator.tick(settle)


def screen_lines(emulator):
    # GBDK's console map stores ASCII glyphs starting at tile 0 for space.
    rows = []
    for row in range(18):
        first_tile = 0x9800 + row * 32
        tiles = emulator.memory[first_tile : first_tile + 20]
        rows.append("".join(chr(tile + 0x20) for tile in tiles).strip())
    # The dock viewport occupies reserved columns 15..19, not text.
    # Verify its exact VRAM bank/palette and tile range before masking it.
    # During a partial frame its data may be incomplete, so expose those
    # tiles until the complete native art is present.
    dock = 9 if rows[17]=="START:SAVE SEL:INFO" else 5 if rows[3]=="SERVICE SHIP" else None
    if dock is not None:
        for y in range(dock,dock+6):
            offset=0x9800+32*y+15
            art=bytes(emulator.memory[0,offset:offset+5])
            attr=bytes(emulator.memory[1,offset:offset+5])
            if attr==b"\x0f"*5 and all(91<=v<=96 or 100<=v<=123 for v in art):
                rows[y]="".join(chr(v+0x20) for v in emulator.memory[0,offset-15:offset]).strip()
    return rows


def open_hub_option(emulator, label):
    for _ in range(6):
        if f"> {label}" in screen_lines(emulator):
            press(emulator, "a")
            return
        press(emulator, "down", settle=80)
    raise AssertionError(f"Spaceport menu selection {label!r} missing: {screen_lines(emulator)}")


def fight_until_defeat(emulator):
    press(emulator, "select")
    press(emulator, "up")
    press(emulator, "right")
    press(emulator, "right")
    assert "IMPOSSIBLE" in "".join(screen_lines(emulator)), "Failed to choose Impossible"
    press(emulator, "a", settle=6000)

    for voyage in range(1, 21):
        open_hub_option(emulator, "SHIPYARD")
        press(emulator, "a")  # Refill fuel. Leave damage from previous fights.
        while screen_lines(emulator)[3]=="FLIGHT TIP":press(emulator,"b")
        press(emulator, "b")
        open_hub_option(emulator, "GALAXY MAP")
        press(emulator, "a")
        press(emulator, "a", settle=900)
        for _ in range(100):
            rows = screen_lines(emulator)
            if "SHIP DESTROYED" in rows:
                return voyage
            if "SPACE ENCOUNTER" not in rows:
                break
            if rows[12].endswith("B CANCEL"):
                press(emulator, "a")
            else:
                press(emulator, "b" if "A OK B PASS ST SAVE" in rows else "select")
        else:
            raise AssertionError(f"Encounter never resolved on voyage {voyage}: {rows}")
    raise AssertionError("Fighting through twenty voyages never destroyed the ship")


def main(build_rom):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-defeat-") as temp:
        rom = Path(temp) / "defeat.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        voyage = fight_until_defeat(emulator)
        ending = screen_lines(emulator)
        assert ending[11].startswith("Worth: ") and ending[14]=="Level: IMPOSSIBLE",ending
        art=check_ending_art(emulator,"defeat")
        emulator.screen.image.save(out / "defeat-ending.png")
        press(emulator, "a")
        rankings = screen_lines(emulator)
        assert "1. SHIP LOST" in rankings and "2. EMPTY" in rankings, rankings
        emulator.screen.image.save(out / "defeat-rankings.png")
        emulator.stop()
        ram = Path(f"{rom}.ram")
        saved_result = ram.read_bytes()

        emulator = boot(rom)
        assert "A: LAST RESULT" in screen_lines(emulator)
        assert "A: CONTINUE" not in screen_lines(emulator)
        press(emulator, "a", settle=900)
        assert screen_lines(emulator) == ending, "Last Result did not restore the exact defeat result"
        assert check_ending_art(emulator,"defeat")==art
        press(emulator, "start")
        assert "START A NEW CAREER" in screen_lines(emulator)
        press(emulator, "b")
        assert screen_lines(emulator) == ending, "Canceling a new career did not restore the result"
        press(emulator, "a")
        assert screen_lines(emulator) == rankings, "Continuing changed the recorded defeat rankings"
        emulator.stop()
        assert ram.read_bytes() == saved_result, "Viewing a saved defeat changed the cartridge save"
    print(f"PASS: controller defeat on voyage {voyage}, exact result and single ranking after restart")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
