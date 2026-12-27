#!/usr/bin/env python3
"""Actual pirate payments, native nonmodal notices and private-round isolation.

Fixtures and expected full-game results use the production engine/codecs.
All cartridge actions use buttons. Symbols are read-only observations; no
memory injection or forced encounter outcomes. --baseline-rom additionally
compares the complete resulting games, SRAM and retained scene maps with the
unchanged previous cartridge, rather than refreshing source-hash fixtures.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (check_port_notice, font_preview_data, glyph_address,
                                 graphical_footer, read_console_span, screen_lines)
from emulator_encounter_actions import boot, press
from emulator_interrupted_save import cartridge, newest, stride
from emulator_quest_offers_review import configure
from emulator_trade_panel_review import luminance
from profile_startup import symbols

MANUAL = ["paid-wreck", "paid-arrival", "paid-service", "paid-next",
          "boundary-wreck", "ineligible-wreck", "partial-wreck", "zero-wreck",
          "large-wreck", "other-trader", "other-police", "other-mantis",
          "other-monster", "other-dragonfly", "other-scarab"]
AUTOMATIC = ["auto-" + name for name in
             ("paid-wreck", "paid-arrival", "paid-next", "paid-service",
              "ineligible-wreck", "partial-wreck", "zero-wreck")]
AUTOMATIC += ["auto-fast-paid-wreck", "auto-slow-paid-wreck"]
CASES = MANUAL + AUTOMATIC


def exact_notice(p, text, row, compact=False):
    """Check all 20 cells, canonical glyphs and every native RGB text pixel."""
    assert len(text) <= 20
    p.tick(1, render=True)
    width = len(text) if compact else 20
    if compact:
        check_port_notice(p, text)
    cells = bytes(ord(ch) - 32 for ch in text.ljust(width))
    at = 0x9800 + row * 32
    assert bytes(p.memory[0, at:at + width]) == cells, (text, row, screen_lines(p))
    assert bytes(p.memory[1, at:at + width]) == bytes([4]) * width
    assert not p.memory[0xff4f] & 1
    body, _ = font_preview_data()
    picture = p.screen.image.convert("RGB")
    colors = picture.crop((0, row * 8, width * 8, (row + 1) * 8)).getcolors()
    assert len(colors) == 2, (text, colors)
    bg = min((rgb for _, rgb in colors), key=luminance)
    fg = max((rgb for _, rgb in colors), key=luminance)
    contrast = (luminance(fg) + .05) / (luminance(bg) + .05)
    assert contrast >= 4.5, (text, contrast)
    for x, tile in enumerate(cells):
        shape = body[16 * tile:16 * (tile + 1)]
        ptr = glyph_address(p, tile)
        assert bytes(p.memory[0, ptr:ptr + 16]) == shape, (text, x, tile)
        for y in range(8):
            for bit in range(8):
                ink = bool((shape[y * 2] | shape[y * 2 + 1]) & (128 >> bit))
                assert picture.getpixel((x * 8 + bit, row * 8 + y)) == (fg if ink else bg)
    return round(contrast, 3)


class Check:
    def __init__(self, rom, planner, output, baseline=None):
        self.rom, self.planner = rom.resolve(), planner.resolve()
        self.output, self.baseline = output, baseline.resolve() if baseline else None
        self.scale = 1 if EXPECT_FAST else 2
        self.results = []
        output.mkdir(parents=True, exist_ok=True)

    def command(self, name, raw=None):
        return subprocess.check_output([str(self.planner), "--bounty-" + name], input=raw)

    def state(self, raw):
        return json.loads(self.command("state", raw))

    def step(self, raw, action=2):
        data = self.command("step-" + str(action), raw)
        assert len(data) == len(raw) + 3
        return data[0], int.from_bytes(data[1:3], "little"), data[3:]

    def run(self, name, cancel=False, baseline=False):
        automatic = name.startswith("auto-")
        assert automatic or not cancel
        rom = self.baseline if baseline else self.rom
        names = symbols(rom.with_suffix(".noi"))
        address = names["st_main_game"][1]
        payload = self.command(name)
        assert len(payload) == 32768
        saved = self.command("game", payload[:8192])
        start = self.state(saved)
        assert len(saved) == start["game_bytes"]
        first = saved
        if automatic:
            result, paid, first = self.step(saved)
            assert result == 0 and paid == 0, (name, result, paid)
        result, paid, final = self.step(first)
        assert result == 3
        # Independent public-rule expectation, including both cap boundaries.
        expected_paid = min(start["bounty_quote"], 99999999 - start["credits"]) \
            if start["kind"] == 1 and start["record"] >= -5 else 0
        literal = 0 if any(part in name for part in ("other-", "ineligible-", "zero-")) else \
            7 if "partial-" in name else 1500 if "large-" in name else 25
        assert paid == expected_paid == literal, (name, paid, expected_paid, literal)
        end = self.state(final)
        if "service" in name:
            assert start["credits"] == 1000 and paid == 25 and end["credits"] == 997
        label = name + ("-cancel" if cancel else "") + ("-baseline" if baseline else "")
        with TemporaryDirectory(prefix="starport-bounty-") as temp:
            local = Path(temp) / "bounty.gbc"
            shutil.copyfile(rom, local)
            local.with_suffix(".gbc.ram").write_bytes(payload)
            p = boot(local)
            calls = Counter()
            starts = []
            target = "st_game_encounter_action_evidence" if "st_game_encounter_action_evidence" in names else "st_game_encounter_action"

            def called(_):
                calls["action"] += 1

            def value(symbol, machine=None):
                if machine is None:
                    machine = p
                # A frame boundary can land inside the hub chart worker
                # with scratch WRAM selected. Globals live in bank 1.
                at = names[symbol][1]
                return machine.memory[1, at] if 0xd000 <= at < 0xe000 else machine.memory[at]

            def word(symbol):
                at = names[symbol][1]
                return int.from_bytes(bytes(p.memory[at:at + 2]), "little")

            def game():
                return bytes(p.memory[address:address + len(saved)])

            def began(_):
                starts.append(word("sys_time") & 255)

            def wait(predicate, budget=700):
                for frame in range(1, budget * self.scale + 1):
                    p.tick(1, render=False)
                    if predicate():
                        return frame
                raise AssertionError((label, "timed out", calls, screen_lines(p)))

            def no_notice():
                assert not any("Bounty +" in row for row in screen_lines(p)), (label, screen_lines(p))

            def shot(suffix):
                p.tick(1, render=True)
                p.screen.image.save(self.output / f"{label}-{suffix}.png")

            def tap(button):
                p.button_press(button)
                p.tick(2, render=False)
                p.button_release(button)

            try:
                press(p, "a", 1200 * self.scale)
                assert "SPACE ENCOUNTER" in screen_lines(p)
                assert game() == saved and cartridge(p) == payload
                assert not value("st_main_enc_auto") and not value("st_main_enc_confirm")
                assert_speed(p)
                no_notice()
                p.hook_register(*names[target], called, None)
                p.hook_register(*names["st_auto_begin"], began, None)
                index = start["actions"].index(2)
                while value("st_main_enc_choice") != index:
                    press(p, "down", 20 * self.scale)
                assert game() == saved and cartridge(p) == payload and not calls
                tap("select" if automatic else "a")
                wait(lambda: calls["action"] or value("st_main_enc_confirm"))
                if value("st_main_enc_confirm"):
                    wait(lambda: graphical_footer(p) == "A: Attack B: Cancel")
                    p.tick(6 * self.scale, render=False)
                    assert not calls and game() == saved and cartridge(p) == payload
                    press(p, "b", 30 * self.scale)
                    assert not value("st_main_enc_confirm") and not calls and game() == saved
                    tap("select" if automatic else "a")
                    wait(lambda: value("st_main_enc_confirm") and graphical_footer(p) == "A: Attack B: Cancel")
                    p.tick(6 * self.scale, render=False)
                    tap("a")
                interval = None
                if automatic:
                    # The actual engine has finished the second winning turn,
                    # but feedback still shows the preceding accepted round.
                    wait(lambda: calls["action"] == 2 and game() == final)
                    assert calls["action"] == 2
                    assert value("st_main_enc_auto") == 2 and value("st_main_enc_feedback") == 0
                    assert cartridge(p) == payload
                    no_notice()
                    assert len(starts) == 1
                    started = starts[0]
                    if cancel:
                        tap("b")
                        wait(lambda: not value("st_main_enc_auto") and graphical_footer(p) == "A: Attack B: Retreat")
                        p.tick(30 * self.scale, render=False)
                        assert game() == first and cartridge(p) == payload, (label, "cancel changed full game/SRAM")
                        assert calls["action"] == 2, (label, "B issued another action")
                        assert value("st_main_enc_last_action") == 2
                        no_notice()
                        shot("stopped")
                        # A retained manual action authorizes the same round once.
                        tap("a")
                    else:
                        wait(lambda: value("st_main_enc_feedback") == 3)
                        interval = (word("sys_time") - started) & 255
                        period = 14 if "fast-" in name else 45 if "slow-" in name else 30
                        assert period <= interval <= period + 1, (label, "reveal cadence", interval, period)
                text = f"Bounty +{paid} cr" if paid and not baseline else "Opponent defeated"
                row = 12 if end["active"] else 6
                compact = not end["active"] and not baseline
                if not baseline and "st_loop_land" in names and name in ("other-monster", "other-dragonfly", "other-scarab"):
                    # A claimable reward now precedes the landing receipt.
                    wait(lambda: value("st_main_page") in (33, 1) and value("st_main_enc_feedback") == 3)
                    p.tick(40 * self.scale, render=False)
                    if value("st_main_page") == 33:
                        assert screen_lines(p)[17] == "A: Accept B: Back"
                        tap("b")
                wait(lambda: value("st_main_enc_feedback") == 3 and
                     read_console_span(p, row, width=len(text)) == text)
                p.tick(30 * self.scale, render=False)
                assert not value("st_main_enc_auto") and not value("st_main_enc_confirm")
                assert value("st_main_enc_last_action") == 2
                assert calls["action"] == (3 if cancel else 2 if automatic else 1), (label, calls)
                assert game() == final, (label, "full game/RNG differs from transaction oracle", self.state(game()), end)
                assert cartridge(p)[8192:] == payload[8192:]
                if end["active"]:
                    assert cartridge(p) == payload, (label, "unresolved voyage was saved")
                else:
                    assert cartridge(p) != payload and self.command("game", cartridge(p)[:8192]) == final
                contrast = exact_notice(p, text, row, compact)
                if not paid:
                    no_notice()
                shot("result")
                after = cartridge(p)
                # Idle feedback never consumes a confirmation or writes SRAM.
                if compact:
                    p.tick(65, render=False)
                    check_port_notice(p, text)
                    wait(lambda: value("st_main_enc_feedback") == 1, budget=180)
                    p.tick(3, render=False)
                    check_port_notice(p)
                    shot("restored")
                else:
                    p.tick(180 * self.scale, render=False)
                    assert read_console_span(p, row).rstrip() == text
                assert game() == final and cartridge(p) == after
                # A newly earned integrated achievement may acknowledge its
                # own existing port toast after 180 displayed frames, using
                # the ordinary deferred save. Settle those profile updates
                # before testing a cold resume and complete SRAM equality.
                acknowledgments = 0
                if not end["active"]:
                    p.tick(1500 * self.scale, render=False)
                    settled = cartridge(p)
                    acknowledgments = newest(settled, stride(settled))[1] - newest(after, stride(after))[1]
                    assert 0 <= acknowledgments <= (2 if "st_ach_live_encounter" in names else 0)
                    assert game() == final and self.command("game", settled[:8192]) == final
                    assert settled[8192:] == payload[8192:]
                    if compact:
                        check_port_notice(p)
                    else:
                        assert read_console_span(p, row).rstrip() == text
                    p.tick(180 * self.scale, render=False)
                    assert cartridge(p) == settled and game() == final
                    after = settled
                scene = tuple(bytes(p.memory[bank, 0x9800 + y * 32:0x9800 + y * 32 + 20])
                              for bank in (0, 1) for y in range(18) if y != row)
                if name in ("paid-wreck", "auto-paid-wreck") and not cancel:
                    # A power cycle before Start still resumes the earlier
                    # voyage checkpoint: neither payment nor notice is saved.
                    cold = boot(local)
                    try:
                        press(cold, "a", 1200 * self.scale)
                        assert bytes(cold.memory[address:address + len(saved)]) == saved
                        assert cartridge(cold) == payload
                        assert not any("Bounty +" in line for line in screen_lines(cold))
                        assert not value("st_main_enc_auto", cold)
                        cold.tick(1, render=True)
                        cold.screen.image.save(self.output / f"{label}-uncheckpointed.png")
                    finally:
                        cold.stop(save=False)
                # In-flight checkpoints save the payment, not a UI receipt.
                if end["active"]:
                    press(p, "start", 600 * self.scale)
                    assert game() == final and self.command("game", cartridge(p)[:8192]) == final
                    assert cartridge(p)[8192:] == payload[8192:]
                    assert read_console_span(p, row).rstrip() == text
                committed = cartridge(p)
                p.hook_deregister(*names[target])
                p.hook_deregister(*names["st_auto_begin"])
                p.stop()
                p = boot(local)
                press(p, "a", 1200 * self.scale)
                assert game() == final and cartridge(p) == committed, (
                    label, "resume", self.state(game()), end,
                    [(i, a, b) for i, (a, b) in enumerate(zip(game(), final)) if a != b][:25],
                    cartridge(p) == committed, screen_lines(p))
                assert not value("st_main_enc_auto") and not value("st_main_enc_confirm")
                assert value("st_main_enc_feedback") == 1
                no_notice()
                shot("resumed")
                # Passing a saved wreck uses the existing B shortcut, pays no
                # second bounty, and reaches its usual next contact or hub.
                if end["active"] and end["phase"] == 3:
                    action = 8 if name == "paid-wreck" else 0
                    out, second_paid, passed = self.step(final, action)
                    assert out == (11 if action == 8 else 1) and second_paid == 0
                    if action == 8:
                        press(p, "down", 30 * self.scale)
                        assert graphical_footer(p) == "A: Salvage B: Pass"
                    press(p, "a" if action == 8 else "b", 700 * self.scale)
                    assert game() == passed and cartridge(p)[8192:] == payload[8192:]
                    assert self.state(passed)["credits"] == end["credits"]
                    no_notice()
                record = {"case": name, "cancel": cancel, "baseline": baseline,
                          "paid": paid, "credits_before": start["credits"], "credits_after": end["credits"],
                          "active": end["active"], "kind": end["kind"], "phase": end["phase"],
                          "notice": text, "row": row, "contrast": contrast, "reveal_frames": interval,
                          "achievement_acknowledgment_saves": acknowledgments}
                self.results.append(record)
                print("PASS:", label, text, "credits", end["credits"], "reveal", interval,
                      "full game/RNG, four SRAM banks, native pixels and cold resume", flush=True)
                return final, after, scene
            finally:
                p.stop(save=False)

    def finish(self):
        record = {"rom_sha256": hashlib.sha256(self.rom.read_bytes()).hexdigest(),
                  "clock": "double" if EXPECT_FAST else "loading-only", "checks": self.results}
        if self.baseline:
            record["baseline_rom_sha256"] = hashlib.sha256(self.baseline.read_bytes()).hexdigest()
        (self.output / "results.json").write_text(json.dumps(record, indent=2) + "\n")
        print("PASS: bounty feedback;", len(self.results), "native cases", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, type=Path)
    parser.add_argument("--planner", required=True, type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/bounty-feedback-native"))
    parser.add_argument("--baseline-rom", type=Path)
    parser.add_argument("--case", action="append", choices=CASES)
    args = parser.parse_args()
    configure(10, True)
    check = Check(args.rom, args.planner, args.output, args.baseline_rom)
    for name in args.case or CASES:
        for cancel in ((False, True) if name.startswith("auto-") else (False,)):
            current = check.run(name, cancel)
            if args.baseline_rom:
                previous = check.run(name, cancel, baseline=True)
                assert current == previous, (name, cancel, "baseline full-game/SRAM/retained-scene parity")
    check.finish()


if __name__ == "__main__":
    main()
