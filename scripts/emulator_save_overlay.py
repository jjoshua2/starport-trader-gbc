#!/usr/bin/env python3
"""Verify active-save Retry/Back over a Local chart and Personnel portrait.

Use four populated current-codec careers and actual controller input. The only
fault drops the new commit marker at st_save_verify, as in the existing save
regressions. Native glyph masks, contrast, untouched artwork, full restoration,
old-copy cold recovery and a successful retry are checked independently.
These injected failures are not physical-cartridge power-failure evidence.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_quest_offers_review import configure
configure(10, True)
from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (
    boot, font_preview_data, glyph_address, press, read_console_span, title_state,
)
from emulator_interrupted_save import BANK, cartridge, newest, stride
from emulator_menu_clear_latency import planes, pixels
from emulator_trade_panel_review import luminance
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
SCALE = 1 if EXPECT_FAST else 2
MESSAGE = ("    SAVE FAILED     ", " A: Retry   B: Back ")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def overlay(p, before, role):
    """Compare every changed map cell and every native glyph pixel."""
    body, _ = font_preview_data()
    expected = [bytearray(part) for part in before[0]]
    rgb = p.screen.image.convert("RGB")
    ratios = []
    for y, text in enumerate(MESSAGE, 16):
        assert len(text) == 20
        assert read_console_span(p, y) == text
        start = y * 32
        expected[0][start:start + 20] = bytes(ord(c) - 32 for c in text)
        expected[1][start:start + 20] = bytes([role]) * 20
        background = rgb.getpixel((0, y * 8))
        colors = rgb.crop((0, y * 8, 160, (y + 1) * 8)).getcolors()
        assert colors is not None and len(colors) == 2, (y, colors)
        ink = next(color for _, color in colors if color != background)
        low, high = sorted((luminance(ink), luminance(background)))
        ratio = (high + .05) / (low + .05)
        assert ratio >= 7, (y, "native text contrast", ratio)
        ratios.append(ratio)
        for x, char in enumerate(text):
            tile = ord(char) - 32
            pattern = body[tile * 16:(tile + 1) * 16]
            address = glyph_address(p, tile)
            assert bytes(p.memory[0, address:address + 16]) == pattern
            for row in range(8):
                for col in range(8):
                    mask = 1 << (7 - col)
                    active = (pattern[row * 2] | pattern[row * 2 + 1]) & mask
                    assert rgb.getpixel((x * 8 + col, y * 8 + row)) == (ink if active else background), (y, x, char, row, col)
    assert planes(p) == tuple(bytes(part) for part in expected), "Overlay changed cells outside its two rows"
    assert pixels(p)[:160 * 128 * 3] == before[1][:160 * 128 * 3], "Overlay changed chart or portrait artwork"
    return ratios


def run(args, case):
    output = args.output / case
    output.mkdir(parents=True, exist_ok=True)

    def api(command, data=None):
        return subprocess.check_output([str(args.planner), "--mercenary-preview-" + command], input=data)

    original = api("named")
    assert len(original) == 4 * BANK
    # Check all four banks really decode; the neighbors are not blank sentinels.
    for slot in range(4):
        assert api("game", original[slot * BANK:(slot + 1) * BANK])
    game = api("game", original[:BANK])
    names = symbols(args.rom.with_suffix(".noi"))
    address = names["st_main_game"][1]
    size = stride(original[:BANK])
    index, seq = newest(original[:BANK], size)
    good = slice(index * size, (index + 1) * size)
    record = {"case": case, "fixture_sha256": digest(original),
              "old_sequence": seq, "captures": []}
    attempts = []

    with TemporaryDirectory(prefix="starport-save-overlay-") as temp:
        local = Path(temp) / "overlay.gbc"
        shutil.copyfile(args.rom, local)
        local.with_suffix(".gbc.ram").write_bytes(original)
        p = boot(local)

        def live(emulator=p):
            return game_bytes(emulator, address, len(game))

        def value(name):
            pos = names["st_main_" + name][1]
            return p.memory[1, pos] if pos >= 0xd000 else p.memory[pos]

        # Compare resting portraits after the skill pulse and before the
        # next blink or badge light. These intervals use display frames
        # on both clock policies. The map keeps its original settle time.
        rest = 110 if case == "portrait" else 90 * SCALE

        def tap(key, settle=90 * SCALE):
            press(p, key, settle=settle)
            assert_speed(p)

        def snap(label):
            p.tick(1, render=True)
            path = output / (label + ".png")
            p.screen.image.save(path)
            record["captures"].append({"file": str(path.relative_to(args.output)),
                                       "sha256": digest(path.read_bytes())})

        def check_fault():
            raw = cartridge(p)
            assert live() == game, "Failed checkpoint changed the live game/RNG"
            assert raw[good] == original[good], "Failed checkpoint damaged the recoverable copy"
            assert newest(raw[:BANK], size) == (index, seq)
            assert api("game", raw[:BANK]) == game
            assert raw[BANK:] == original[BANK:], "Failed checkpoint touched another player"
            return raw

        def trigger():
            if case == "local":
                p.button_press("start")
                p.tick(180)
                p.button_release("start")
                p.tick(180 * SCALE)
            else:
                tap("start", 240 * SCALE)
            assert_speed(p)

        def drop_marker(_):
            attempts.append(1)
            p.memory[0, 0xa000 + (1 - index) * size] = 0

        def cold(raw, label):
            clone = Path(temp) / (label + ".gbc")
            shutil.copyfile(args.rom, clone)
            clone.with_suffix(".gbc.ram").write_bytes(raw)
            q = boot(clone)
            try:
                assert title_state(q) == "active"
                press(q, "a", settle=1200 * SCALE)
                assert_speed(q)
                assert live(q) == game
                assert cartridge(q) == raw, "Cold recovery unexpectedly published a checkpoint"
            finally:
                q.stop(save=False)

        try:
            tap("a", 1200 * SCALE)
            assert live() == game and cartridge(p) == original
            if case == "local":
                tap("b")
                assert value("page") == 4 and value("map_local") == 1
            else:
                tap("select"); tap("left", rest)
                assert value("page") == 36 and value("roster_selected") == 0
                assert read_console_span(p, 10) == "Ship skills Now>Hire"
            assert live() == game and cartridge(p) == original
            snap("before")
            before = (planes(p), pixels(p))
            page = value("page")
            p.hook_register(*names["st_save_verify"], drop_marker, None)
            trigger()
            assert len(attempts) == 1
            # Local preserves INFO=2 for readable text; palette 0 is its
            # technology-zero legend. Personnel retains its normal body ink.
            role = 2 if case == "local" else 0
            record["contrast"] = overlay(p, before, role)
            failed = check_fault(); snap("failed")
            cold(failed, "recover-old-copy")
            tap("b", rest)
            assert value("page") == page
            restored = (planes(p), pixels(p))
            if restored != before:
                changes = {}
                for plane, label in enumerate(("tiles", "attributes")):
                    changes[label] = [{"x": i % 32, "y": i // 32,
                                       "before": old, "after": new}
                                      for i, (old, new) in enumerate(zip(before[0][plane], restored[0][plane]))
                                      if old != new]
                changes["pixel_bytes_changed"] = sum(a != b for a, b in zip(before[1], restored[1]))
                (output / "restore-diff.json").write_text(json.dumps(changes, indent=2) + "\n")
                raise AssertionError(("Back did not restore the complete original screen", changes))
            assert check_fault() == failed
            snap("restored")
            # Repeat at another audio/animation phase before retrying.
            # Check both VRAM planes, even if a tile looks unchanged.
            if case == "portrait":
                for _ in range(120):
                    p.tick(1, render=True)
                    if p.memory[0xff40] & 2 and pixels(p) != before[1]:
                        break
                else:
                    raise AssertionError("Missing portrait activity before save")
                p.tick(2, render=True)
                assert pixels(p) != before[1]
                assert planes(p) == before[0]
            else:
                p.tick(11)
            trigger()
            assert len(attempts) == 2
            # Start interrupts the idle overlay. The warning must leave
            # the original resting pixels intact even on this path.
            overlay(p, before, role)
            tap("b", rest)
            assert value("page") == page and (planes(p), pixels(p)) == before
            assert check_fault() == failed
            trigger()
            assert len(attempts) == 3
            overlay(p, before, role); check_fault()
            p.hook_deregister(*names["st_save_verify"])
            tap("a", 1200 * SCALE)
            saved = cartridge(p)
            assert newest(saved[:BANK], size) == (1 - index, (seq + 1) % (1 << 32))
            assert saved[good] == original[good] and saved[BANK:] == original[BANK:]
            assert live() == game and api("game", saved[:BANK]) == game
            if case == "local":
                assert title_state(p) == "active", "Retry did not finish the original save-and-exit"
            else:
                assert value("page") == 1, "Retry did not finish the original manual save"
            snap("retried")
            cold(saved, "recover-new-copy")
            record.update(result="pass", failed_attempts=len(attempts),
                          new_sequence=(seq + 1) % (1 << 32),
                          saved_sha256=digest(saved))
        except BaseException:
            p.screen.image.save(output / "failure.png")
            raise
        finally:
            p.stop(save=False)
    print("PASS save overlay:", case, flush=True)
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.rom = args.rom.resolve(); args.planner = args.planner.resolve()
    records = [run(args, case) for case in ("local", "portrait")]
    report = {"rom_sha256": digest(args.rom.read_bytes()),
              "symbols_sha256": digest(args.rom.with_suffix(".noi").read_bytes()),
              "planner_sha256": digest(args.planner.read_bytes()),
              "clock": "double" if EXPECT_FAST else "loading-only", "cases": records,
              "script_sha256": digest(Path(__file__).read_bytes()), "result": "pass"}
    (args.output / "summary.json").write_text(json.dumps(report, indent=2) + "\n")
    print("PASS: Local/portrait save warnings, canonical native glyphs and contrast, exact restoration, retry and four-bank recovery")


if __name__ == "__main__":
    main()
