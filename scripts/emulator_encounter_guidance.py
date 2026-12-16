#!/usr/bin/env python3
"""Native encounter availability, exact controls and passive-state isolation.

The fixtures use each cartridge's production codec. Input is controller-only;
symbols provide read-only full-game/call observations, never memory injection.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (
    font_preview_data, glyph_address, graphical_footer, screen_lines,
    trade_panel_data,
)
from emulator_encounter_actions import boot, press
from emulator_interrupted_save import cartridge
from emulator_quest_offers_review import configure
from emulator_trade_panel_review import luminance
from profile_startup import symbols

LABELS = ("Pass", "Retreat", "Attack", "Inspect", "Bribe", "Surrender",
          "Buy", "Sell", "Salvage", "Board", "Surrender", "Give",
          "Jettison", "Meet", "Drink", "Take", "Take")
CASES = [f"{kind}-{posture}-{arms}" for kind in ("police", "pirate", "trader")
         for posture in ("neutral", "hostile", "fleeing", "surrender")
         for arms in ("unarmed", "armed") if kind != "police" or posture != "surrender"]
CASES += [f"customs-{posture}-{arms}" for posture in ("neutral", "hostile", "fleeing")
          for arms in ("unarmed", "armed")]
CASES += [f"{kind}-neutral-{arms}" for kind in ("ahab", "conrad", "huie")
          for arms in ("unarmed", "armed")]
CASES += [f"ahab-{posture}-{arms}" for posture in ("hostile", "fleeing")
          for arms in ("unarmed", "armed")]
CASES += ["police-pass-unarmed", "mantis-hostile-unarmed", "mantis-hostile-armed",
          "trader-boarding-unarmed", "trader-wreck-unarmed", "marie", "bottle",
          "bribe-poor", "bribe-exact", "bribe-reserve"]


def footer_packet(a, b):
    row = bytearray(20)
    if a:
        row[0] = 95
        row[2:2 + len(a)] = bytes(ord(ch) - 32 for ch in a)
    if b:
        x = 18 - len(b)
        assert not a or x >= len(a) + 2, (a, b)
        row[x] = 96
        row[x + 2:] = bytes(ord(ch) - 32 for ch in b)
    return bytes(row)


def footer(p, a, b):
    """Check every footer cell, actual glyph pattern and native RGB pixel."""
    p.tick(1, render=True)
    expected = footer_packet(a, b)
    at = 0x9800 + 17 * 32
    assert bytes(p.memory[0, at:at + 20]) == expected, (a, b, screen_lines(p))
    assert bytes(p.memory[1, at:at + 20]) == bytes([4]) * 20
    assert not p.memory[0xff4f] & 1, "Footer left VBK on attributes"
    body, _ = font_preview_data()
    _, caps = trade_panel_data()
    image = p.screen.image.convert("RGB")
    colors = image.crop((0, 136, 160, 144)).getcolors()
    assert len(colors) == (2 if a or b else 1), (a, b, colors)
    bg = image.getpixel((0, 136))
    fg = max((rgb for _, rgb in colors), key=luminance)
    if a or b:
        # All eight cinematic palettes are owned. Preserve the established
        # HUD palette in both manual and wide layouts, not another art slot.
        assert (bg, fg) in (((16, 48, 96), (192, 240, 248)),
                            ((32, 72, 112), (248, 232, 176))), colors
        assert (luminance(fg) + .05) / (luminance(bg) + .05) >= 7.5, colors
    for x, tile in enumerate(expected):
        shape = caps[16 * (tile - 95):16 * (tile - 94)] if tile in (95, 96) else body[16 * tile:16 * (tile + 1)]
        ptr = glyph_address(p, tile)
        assert bytes(p.memory[0, ptr:ptr + 16]) == shape, (a, b, x, tile)
        for y in range(8):
            for bit in range(8):
                ink = bool((shape[2 * y] | shape[2 * y + 1]) & (128 >> bit))
                assert image.getpixel((x * 8 + bit, 136 + y)) == (fg if ink else bg), (a, b, x, y, bit)
    return image.crop((0, 136, 160, 144)).tobytes()


def maps(p, first=0, last=18):
    return tuple(bytes(p.memory[bank, 0x9800 + y * 32:0x9800 + y * 32 + 20])
                 for bank in (0, 1) for y in range(first, last))


class Check:
    def __init__(self, rom, planner, output):
        self.rom, self.planner, self.output = rom.resolve(), planner.resolve(), output
        self.names = symbols(self.rom.with_suffix(".noi"))
        self.address = self.names["st_main_game"][1]
        self.scale = 1 if EXPECT_FAST else 2
        self.latencies, self.results = [], []
        output.mkdir(parents=True, exist_ok=True)

    def command(self, name, raw=None):
        return subprocess.check_output([str(self.planner), "--enc-guidance-" + name], input=raw)

    def state(self, raw):
        return json.loads(self.command("state", raw))

    def run(self, name):
        payload = self.command(name)
        assert len(payload) == 32768
        saved = self.command("game", payload[:8192])
        meta = self.state(saved)
        assert len(saved) == meta["game_bytes"]
        with TemporaryDirectory(prefix="starport-enc-guidance-") as temp:
            local = Path(temp) / "contact.gbc"
            shutil.copyfile(self.rom, local)
            local.with_suffix(".gbc.ram").write_bytes(payload)
            p = boot(local)
            calls = Counter()
            target = "st_game_encounter_action_evidence" if "st_game_encounter_action_evidence" in self.names else "st_game_encounter_action"

            def called(_):
                calls["action"] += 1

            def game():
                return game_bytes(p, self.address, len(saved))

            def value(symbol):
                return p.memory[self.names[symbol][1]]

            def unchanged():
                assert game() == saved, (name, "passive input changed game/RNG/round/record")
                assert cartridge(p) == payload, (name, "passive input wrote SRAM")
                assert not calls, (name, "passive input dispatched transaction", calls)
                assert not value("st_main_enc_auto"), (name, "passive input started auto")
                assert_speed(p)

            def capture(label):
                p.tick(1, render=True)
                p.screen.image.save(self.output / f"{name}-{label}.png")

            def labels(index):
                act = meta["actions"][index]
                return (None if meta["status"][index] else LABELS[act],
                        None if meta["back"] == 255 else LABELS[meta["back"]])

            def focus(index):
                while value("st_main_enc_choice") != index:
                    next_index = (value("st_main_enc_choice") + 1) % len(meta["actions"])
                    packet = footer_packet(*labels(next_index))
                    p.button_press("down")
                    for frame in range(1, 25):
                        p.tick(1, render=False)
                        if (value("st_main_enc_choice") == next_index and
                                bytes(p.memory[0, 0x9a20:0x9a34]) == packet):
                            break
                    else:
                        raise AssertionError((name, "cursor never finished", screen_lines(p)))
                    p.button_release("down")
                    p.tick(12 * self.scale, render=False)
                    self.latencies.append(frame)
                    assert frame <= 12, (name, "cursor latency", frame)
                footer(p, *labels(index))

            try:
                press(p, "a", 1200 * self.scale)
                assert "SPACE ENCOUNTER" in screen_lines(p), (name, screen_lines(p))
                p.hook_register(*self.names[target], called, None)
                unchanged()
                art = maps(p, 0, 10)
                patterns = bytes(p.memory[1, 0x8000:0x9800])
                capture("entry")
                if "unarmed" in name and 2 in meta["actions"]:
                    assert "SEL" not in screen_lines(p)[12]
                    press(p, "select", 90 * self.scale)
                    assert value("st_main_enc_choice") == meta["actions"].index(2)
                    assert not value("st_main_enc_confirm")
                    assert screen_lines(p)[12] == "No weapons installed"
                    unchanged()
                elif 2 in meta["actions"] and meta["confirm"][meta["actions"].index(2)]:
                    press(p, "select", 90 * self.scale)
                    assert value("st_main_enc_choice") == meta["actions"].index(2)
                    assert value("st_main_enc_confirm") == 3
                    footer(p, "Attack", "Cancel")
                    unchanged()
                    press(p, "b", 90 * self.scale)
                    assert not value("st_main_enc_confirm")
                    unchanged()
                elif 2 not in meta["actions"]:
                    before = maps(p)
                    press(p, "select", 90 * self.scale)
                    unchanged()
                    assert maps(p) == before
                for index, action in enumerate(meta["actions"]):
                    focus(index)
                    rows = screen_lines(p)
                    assert rows[13 + index].startswith("> "), (name, index, rows)
                    assert maps(p, 0, 10) == art, (name, "cursor changed contact art/HUD")
                    assert bytes(p.memory[1, 0x8000:0x9800]) == patterns, (name, "cursor reuploaded art")
                    unchanged()
                    capture(f"action-{action}")
                    if meta["status"][index]:
                        reason = "No weapons installed" if action == 2 else "Not enough credits"
                        assert rows[12] == reason, (name, rows)
                        if action == 4:
                            assert rows[11] == f"Cost: {meta['bribe']} cr", rows
                        before = maps(p)
                        press(p, "a", 90 * self.scale)
                        p.button_press("a")
                        p.tick(240 * self.scale)
                        p.button_release("a")
                        p.tick(60 * self.scale)
                        if action == 2:
                            press(p, "select", 90 * self.scale)
                        unchanged()
                        assert not value("st_main_enc_confirm")
                        assert maps(p) == before, (name, "disabled input changed menu")
                        footer(p, *labels(index))
                        capture("refused")
                    elif meta["confirm"][index]:
                        before = maps(p)
                        press(p, "a", 90 * self.scale)
                        assert value("st_main_enc_confirm") == action + 1
                        footer(p, LABELS[action], "Cancel")
                        unchanged()
                        capture(f"confirm-{action}")
                        press(p, "b", 90 * self.scale)
                        assert not value("st_main_enc_confirm")
                        assert value("st_main_enc_choice") == index
                        footer(p, *labels(index))
                        assert maps(p) == before, (name, "cancel changed full/partial display")
                        unchanged()
                    elif action in (12, 16):
                        before = maps(p)
                        press(p, "a", 90 * self.scale)
                        assert "Quantity:" in " ".join(screen_lines(p)), (name, screen_lines(p))
                        unchanged()
                        capture(f"quantity-{action}")
                        # Remain in the dialog past the idle art window. The
                        # suspended contact still owns its sprite patterns.
                        p.tick(125, render=False)
                        press(p, "b", 90 * self.scale)
                        assert value("st_main_enc_choice") == index
                        footer(p, *labels(index))
                        assert maps(p) == before
                        assert bytes(p.memory[1, 0x8000:0x9800]) == patterns, (name, "orbital return changed art")
                        unchanged()
                if meta["back"] == 255:
                    before = maps(p)
                    press(p, "b", 90 * self.scale)
                    unchanged()
                    assert maps(p) == before, (name, "unoffered B shortcut changed screen")
                elif meta["back"] == 1 and meta["confirm"][meta["actions"].index(1)]:
                    press(p, "b", 90 * self.scale)
                    assert value("st_main_enc_confirm") == 2
                    footer(p, "Retreat", "Cancel")
                    unchanged()
                    press(p, "b", 90 * self.scale)
                    unchanged()

                # Execute a real valid action after the passive matrix. A is
                # always one round, even with Continuous selected. Host twins
                # prove exact RNG and outcome, not merely the on-screen round.
                commit = None
                if name in ("bribe-exact", "bribe-reserve"):
                    commit = 4
                    if name == "bribe-reserve":
                        assert meta["spendable"] < meta["bribe"] == meta["credits"]
                elif name == "ahab-neutral-unarmed" or (name.startswith(("ahab-", "conrad-", "huie-")) and "neutral-armed" in name):
                    commit = 13
                elif name == "marie":
                    commit = 15
                elif name == "bottle":
                    commit = 14
                elif name == "mantis-hostile-unarmed":
                    commit = 11
                elif "surrender-unarmed" in name and 9 in meta["actions"]:
                    commit = 9
                elif "unarmed" not in name and 2 in meta["actions"] and not name.startswith("bribe-"):
                    commit = 2
                elif meta["back"] == 0:
                    commit = 0
                if commit is not None:
                    expected = self.command("apply-" + str(commit), saved)
                    assert expected != saved, (name, "invalid acceptance fixture", commit)
                    focus(meta["actions"].index(commit))
                    press(p, "b" if commit == 0 else "a", 90 * self.scale)
                    if meta["confirm"][meta["actions"].index(commit)]:
                        assert game() == saved
                        footer(p, LABELS[commit], "Cancel")
                        press(p, "a", 600 * self.scale)
                    else:
                        p.tick(600 * self.scale)
                    assert calls["action"] == 1, (name, calls)
                    assert game() == expected, (name, commit, "action differs from full host state")
                    assert not value("st_main_enc_auto"), (name, "manual A started repetition")
                    assert cartridge(p)[8192:] == payload[8192:]
                    if self.state(expected)["active"]:
                        assert cartridge(p) == payload, (name, "unresolved contact wrote SRAM")
                        after = self.state(expected)
                        idx = value("st_main_enc_choice")
                        assert idx < len(after["actions"])
                        footer(p, None if after["status"][idx] else LABELS[after["actions"][idx]],
                               None if after["back"] == 255 else LABELS[after["back"]])
                    capture("accepted")
                self.results.append({"case": name, "actions": meta["actions"], "committed": commit})
                print("PASS:", name, "native actions, exact passive game/SRAM, acceptance", commit, flush=True)
            finally:
                p.stop(save=False)

    def cadence(self, mode, period):
        payload = self.command("auto-" + mode)
        saved = self.command("game", payload[:8192])
        with TemporaryDirectory(prefix="starport-enc-cadence-") as temp:
            local = Path(temp) / "combat.gbc"
            shutil.copyfile(self.rom, local)
            local.with_suffix(".gbc.ram").write_bytes(payload)
            p = boot(local)
            try:
                press(p, "a", 1200 * self.scale)
                press(p, "a", 90 * self.scale)
                assert "Battle round: 1" in screen_lines(p)
                assert not p.memory[self.names["st_main_enc_auto"][1]]
                footer(p, "Attack", "Retreat")
                assert cartridge(p) == payload
                p.button_press("select")
                p.tick(2, render=False)
                p.button_release("select")
                for _ in range(300 * self.scale):
                    p.tick(1, render=False)
                    if p.memory[self.names["st_main_enc_auto"][1]] and graphical_footer(p) == "A: Stop B: Stop":
                        break
                else:
                    raise AssertionError((mode, screen_lines(p)))
                footer(p, "Stop", "Stop")
                assert "Hold Right: Fast" in screen_lines(p)
                p.screen.image.save(self.output / f"auto-{mode}.png")
                seen, previous = [], None
                for frame in range(1, 8 * period + 300 * self.scale):
                    p.tick(1, render=False)
                    row = next((r for r in screen_lines(p) if r.startswith("Battle round: ")), "")
                    if row:
                        current = int(row.split(": ")[1])
                        if previous is None:
                            previous = current
                        elif current != previous:
                            assert current == previous + 1, (mode, previous, current)
                            seen.append(frame)
                            previous = current
                            if len(seen) == 4:
                                break
                assert len(seen) == 4, (mode, seen, screen_lines(p))
                intervals = [b - a for a, b in zip(seen, seen[1:])]
                assert all(abs(n - period) <= 1 for n in intervals), (mode, period, intervals)
                p.button_press("b")
                p.tick(2, render=False)
                p.button_release("b")
                p.tick(100 * self.scale)
                assert not p.memory[self.names["st_main_enc_auto"][1]]
                assert "AUTO ATTACK" not in screen_lines(p)
                footer(p, "Attack", "Retreat")
                assert cartridge(p) == payload
                rounds = int(next(r for r in screen_lines(p) if r.startswith("Battle round: ")).split(": ")[1])
                expected = saved
                for _ in range(rounds):
                    expected = self.command("apply-2", expected)
                assert game_bytes(p, self.address, len(saved)) == expected, (mode, "Stop failed full-game rollback")
                p.screen.image.save(self.output / f"auto-{mode}-stopped.png")
                self.results.append({"cadence": mode, "frames": intervals})
                print("PASS:", mode, "manual one round, automatic intervals", intervals, "B stops without saving", flush=True)
            finally:
                p.stop(save=False)

    def finish(self):
        record = {"rom_sha256": hashlib.sha256(self.rom.read_bytes()).hexdigest(),
                  "clock": "double" if EXPECT_FAST else "loading-only",
                  "cursor_frames": self.latencies, "checks": self.results}
        (self.output / "results.json").write_text(json.dumps(record, indent=2) + "\n")
        print(f"PASS: encounter guidance; cursor {min(self.latencies)}-{max(self.latencies)} frames; {len(self.results)} cases")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/encounter-guidance-native"))
    parser.add_argument("--case", action="append", choices=CASES)
    parser.add_argument("--skip-cadence", action="store_true")
    args = parser.parse_args()
    configure(10, True)
    check = Check(args.rom, args.planner, args.output)
    for name in args.case or CASES:
        check.run(name)
    if not args.skip_cadence:
        for mode, period in (("fast", 14), ("medium", 30), ("slow", 45), ("captain", 30)):
            check.cadence(mode, period)
    check.finish()


if __name__ == "__main__":
    main()
