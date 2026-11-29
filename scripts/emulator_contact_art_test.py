#!/usr/bin/env python3
"""Check original campaign contact sprites and reduced motion in PyBoy."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_campaign_test import open_contracts, start_career, warp_to
from emulator_defeat_test import boot, press, screen_lines


SHIP_BOX = (128, 41, 144, 57)
BEACON_BOX = (145, 39, 153, 47)


def arrive_at_contact(build_rom, rom, selection, contact):
    shutil.copyfile(build_rom, rom)
    emulator = boot(rom)
    start_career(emulator)  # The campaign helper enables reduced motion.
    open_contracts(emulator)
    for _ in range(selection):
        press(emulator, "down")
    press(emulator, "a", settle=520)
    rows = screen_lines(emulator)
    assert rows[9] == "Status: ACTIVE", rows
    for _ in range(3):
        press(emulator, "b")
    warp_to(emulator, rows[12], contact=contact)
    return emulator


def sprite_colors(emulator):
    sprite = emulator.screen.image.convert("RGB").crop(SHIP_BOX)
    return {sprite.getpixel((x, y)) for y in range(sprite.height) for x in range(sprite.width)}


def beacon_frames(emulator):
    frames = set()
    for _ in range(12):
        frames.add(emulator.screen.image.crop(BEACON_BOX).tobytes())
        emulator.tick(4)
    return frames


def check_courier_art(build_rom, rom, out):
    emulator = arrive_at_contact(build_rom, rom, 1, "DISTRESS BEACON")
    try:
        colors = sprite_colors(emulator)
        assert any(0 < r < g == b for r, g, b in colors), colors
        frozen = beacon_frames(emulator)
        assert len(frozen) == 1, "Reduced motion animated the courier's transponder"
        emulator.screen.image.save(out / "morning-tern-wreck.png")
    finally:
        emulator.stop()

    emulator = boot(rom)
    try:
        press(emulator, "right")
        assert "Reduced motion: ON" in screen_lines(emulator)
        press(emulator, "a")
        assert "Reduced motion: OFF" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "a", settle=900)
        assert "DISTRESS BEACON" in screen_lines(emulator), screen_lines(emulator)
        assert sprite_colors(emulator) == colors, "The saved wreck artwork changed"
        animated = beacon_frames(emulator)
        assert len(animated) == 2 and frozen <= animated, "The courier's transponder did not pulse"
    finally:
        emulator.stop(save=False)


def check_corsair_art(build_rom, rom, out):
    emulator = arrive_at_contact(build_rom, rom, 2, "RUST CORSAIR")
    try:
        colors = sprite_colors(emulator)
        assert any(r >= 200 and 90 <= g <= 140 and 40 <= b <= 80 for r, g, b in colors), colors
        emulator.screen.image.save(out / "rust-corsair-flagship.png")
    finally:
        emulator.stop(save=False)


def main(build_rom):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-contact-art-") as temp:
        check_courier_art(build_rom, Path(temp) / "courier.gbc", out)
        check_corsair_art(build_rom, Path(temp) / "corsair.gbc", out)
    print("PASS: both campaign contact sprites, courier pulses, and static reduced motion")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
