#!/usr/bin/env python3
"""Inspect consecutive rendered frames of real combat/cinematic handoffs.

The invariant is visible artwork ownership: continuing manual rounds retain
the orbit, and a departing mural never becomes a screen of console glyphs.
Fixtures use the production save codec; all actions use controller input.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image, ImageDraw

from emulator_defeat_test import open_title_menu, screen_lines
from emulator_encounter_actions import boot, press
from emulator_interrupted_save import cartridge
from emulator_quest_offers_review import configure


def mural(p):
    cells = [0x9800 + y * 32 + x for y in (5, 6, 7) for x in range(20)]
    return tuple(bytes(p.memory[bank, at] for at in cells) for bank in (0, 1))


def capture(rom, planner, output, name, fixture, retain=False, reduced=False,
            checkpoint=False):
    target = output / name
    target.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-scene-handoff-") as temp:
        local = Path(temp) / "game.gbc"
        shutil.copyfile(rom, local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner), fixture]))
        p = boot(local)
        try:
            if reduced:
                open_title_menu(p)
                press(p, "right")
                press(p, "a")
                press(p, "b")
            press(p, "a", 1200)
            assert "SPACE ENCOUNTER" in screen_lines(p), screen_lines(p)
            before = cartridge(p)
            tiles, attrs = mural(p)
            assert all(attr & 8 for attr in attrs), "Fixture lacks native orbit"
            pictures, measurements = [], []
            for frame in range(121 if checkpoint else 49):
                if frame == 1:
                    p.button_press("a")
                if frame == 3:
                    p.button_release("a")
                if frame:
                    p.tick(1, render=True)
                image = p.screen.image.convert("RGB").copy()
                pictures.append(image)
                current_tiles, current_attrs = mural(p)
                wrong_bank = sum(bool(old_attr & 8) and not(new_attr & 8)
                                 and old_tile == new_tile and old_tile != 0
                                 for old_tile, old_attr, new_tile, new_attr in
                                 zip(tiles, attrs, current_tiles, current_attrs))
                if retain:
                    assert (current_tiles, current_attrs) == (tiles, attrs), (
                        name, frame, "Continuing round erased/rebuilt the orbit")
                # A later valid text page can coincidentally share a few tile
                # IDs. The reproduced fault switches the entire 60-cell mural
                # to ASCII; ten matching cells is already a visible cluster.
                assert wrong_bank < 10, (name, frame, wrong_bank, screen_lines(p))
                measurements.append({"frame": frame, "wrong_bank_cells": wrong_bank})
            after = cartridge(p)
            assert after[8192:] == before[8192:], "Changed another player's slot"
            if not checkpoint:
                assert after == before, "Manual combat wrote a checkpoint"
            rows = screen_lines(p)
            if retain:
                assert "Battle round: 1" in rows, rows
            elif not checkpoint:
                assert any("SALVAGE" in row for row in rows), rows
            indices = (0, 2, 4, 6, 8, 12, 16, len(pictures) - 1)
            sheet = Image.new("RGB", (4 * 168 + 8, 2 * 168 + 8), "#152131")
            draw = ImageDraw.Draw(sheet)
            for index, frame in enumerate(indices):
                x, y = 8 + index % 4 * 168, 8 + index // 4 * 168
                draw.text((x, y), f"Frame {frame}", fill="white")
                sheet.paste(pictures[frame], (x, y + 16))
                pictures[frame].save(target / f"frame-{frame:03d}.png")
            sheet.save(target / "native-sequence.png")
            # GIF delays have 10 ms resolution. Alternate 20/20/10 ms so
            # three native frames remain 50 ms instead of slowing to 60.
            pictures[0].save(target / "sequence.gif", save_all=True,
                             append_images=pictures[1:], loop=0, optimize=False,
                             duration=[20 if n % 3 != 2 else 10 for n in range(len(pictures))])
            result = {"name": name, "fixture": fixture, "reduced_motion": reduced,
                      "retained_orbit": retain, "frames": len(pictures),
                      "maximum_wrong_bank_cells": max(m["wrong_bank_cells"] for m in measurements),
                      "sram_unchanged": before == after, "final_rows": rows}
            (target / "frames.json").write_text(json.dumps(measurements, indent=2) + "\n")
            print(json.dumps(result), flush=True)
            return result
        finally:
            p.stop(save=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--integrated", action="store_true")
    parser.add_argument("--output", type=Path, default=Path("build/cinematic-transitions"))
    args = parser.parse_args()
    configure(10, True)
    rom, planner = args.rom.resolve(), args.planner.resolve()
    cases = [("manual-attack", "--enc-guidance-pirate-hostile-armed", True, False, False),
             ("manual-attack-reduced", "--enc-guidance-pirate-hostile-armed", True, True, False),
             ("manual-wreck", "--bounty-paid-wreck", False, False, False),
             ("manual-wreck-reduced", "--bounty-paid-wreck", False, True, False)]
    if not args.integrated:
        cases += [("manual-morgan", "--continuous-style-morgan", True, False, False),
                  ("manual-shield", "--continuous-shield-only", True, False, False),
                  ("escape-pod-rescue", "--continuous-audio-rescue", False, False, True),
                  ("fatal-defeat", "--continuous-audio-defeat", False, False, True)]
    results = [capture(rom, planner, args.output, *case) for case in cases]
    (args.output / "summary.json").write_text(json.dumps({
        "rom_sha256": hashlib.sha256(rom.read_bytes()).hexdigest(),
        "profile": "integrated" if args.integrated else "ordinary", "results": results,
    }, indent=2) + "\n")


if __name__ == "__main__":
    main()
