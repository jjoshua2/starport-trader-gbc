#!/usr/bin/env python3
"""Named family titles, unchanged artwork, direct controls and current saves.

The existing ROM PLANNER OUTPUT invocation remains valid. --expect-baseline
requires the old uncued title and blank menu-name row while exercising the
same real family controls. --baseline ROM adds a matched menu-entry timing
comparison; it does not substitute baseline screens for candidate assertions.
--integrated-loading retains that newly covered profile's measured 14-frame
baseline; the existing ordinary and integrated-double gate remains 12 frames.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
from emulator_wram import game_bytes
import argparse
from binascii import crc_hqx
from contextlib import contextmanager
import hashlib
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess

from emulator_clock_policy import EXPECT_FAST, speed_matches
from emulator_defeat_test import (boot, press, screen_lines, HUB_FOOTERS, splash_state,
                                 splash_slot, save_and_exit_port, font_preview_data,
                                 glyph_address, preview_font_active)
from emulator_interrupted_save import BANK, cartridge
from emulator_menu_clear_latency import planes, pixels
from emulator_title_art_review import arrays, verify_art, motion_frames, ROOT
from profile_startup import symbols

NAMES = ("ORION VALE", "ABCDEFGHIJKLMNOPQRST", "", "MIRA VOSS")
PROMPTS = (1, 1, 0, 2)


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def selector(slot):
    return 0xa0 | slot | ((slot ^ 3) << 2)


def unreadable(bank, name="ORION VALE"):
    # Retain the existing corrupt-name refusal check: alter only the
    # commander byte in genuine records, then retain valid payload CRCs.
    raw = bytearray(bank)
    size = 14 + int.from_bytes(raw[6:8], "little")
    changed = 0
    for offset in (0, size):
        if raw[offset:offset + 4] != b"STG1":
            continue
        end = offset + size
        pos = raw.find(name.encode() + b"\0", offset + 14, end)
        assert pos >= 0, "missing fixture commander"
        raw[pos] = 1
        raw[offset + 12:offset + 14] = crc_hqx(raw[offset + 4:offset + 12] + raw[offset + 14:end], 0xffff).to_bytes(2, "little")
        changed += 1
    assert changed
    return raw


@contextmanager
def loaded(rom, raw):
    with TemporaryDirectory(prefix="starport-title-family-") as tmp:
        local = Path(tmp) / "slots.gbc"
        shutil.copyfile(rom, local)
        local.with_suffix(".gbc.ram").write_bytes(raw)
        p = boot(local)
        try:
            yield p
        finally:
            p.stop(save=False)


def direct_resume(p, key, limit=12):
    p.button_press(key)
    try:
        for frame in range(1, limit + 1):
            p.tick(1, render=False)
            if frame == 2:
                p.button_release(key)
            rows = screen_lines(p)
            if rows[17] in HUB_FOOTERS and "> MARKET" in rows and speed_matches(p):
                return frame
        raise AssertionError((key, f"direct resume exceeded {limit} frames", rows))
    finally:
        p.button_release(key)


def menu_fields(p, slot, name, baseline=False, failed=False):
    rows = screen_lines(p)
    assert rows[1] == "CAREER MENU" and rows[3] == f"Active slot: {slot + 1}", rows
    shown = "" if baseline or failed else name
    expected = bytes(ord(c) - 32 for c in shown.ljust(20))
    assert bytes(p.memory[0, 0x9840:0x9854]) == expected, ("captain row", shown, rows)
    assert bytes(p.memory[1, 0x9840:0x9854]) == bytes([0 if baseline else 2]) * 20
    assert rows[17] == "LEFT: TITLE", rows
    if failed:
        assert rows[7] == "SAVE UNREADABLE", rows
    if not baseline:
        assert preview_font_active(p)
        body, _ = font_preview_data()
        for tile in set(expected):
            address = glyph_address(p, tile)
            assert bytes(p.memory[0, address:address + 16]) == body[16 * tile:16 * (tile + 1)]


def menu_entry(p, slot, name, baseline=False):
    # Measure the last incomplete full map/attribute/pixel frame, not an
    # early heading or a fixed wait. Menu artwork is static after entry.
    def frame_hash():
        maps = planes(p)
        return hashlib.sha256(maps[0] + maps[1] + pixels(p)).digest()
    frames = [frame_hash()]
    p.button_press("select")
    try:
        for frame in range(1, 81):
            p.tick(1, render=True)
            if frame == 2:
                p.button_release("select")
            frames.append(frame_hash())
    finally:
        p.button_release("select")
    menu_fields(p, slot, name, baseline)
    final = frames[-1]
    assert frames[0] != final
    settled = max(i + 1 for i, image in enumerate(frames) if image != final)
    assert settled < 80, ("menu failed to settle", slot)
    assert speed_matches(p)
    return settled


class TitleCheck:
    def __init__(self, args):
        self.args = args
        self.art = arrays(ROOT / "src/title_art_tiles.h", True)
        self.names = symbols(args.rom.with_suffix(".noi"))
        self.pilot = "st_begin_commander" in self.names
        if args.integrated_loading:
            assert not EXPECT_FAST and "st_ach_live_load" in self.names, "14-frame bound is only for the integrated loading-only ROM"
        self.resume_limit = 14 if args.integrated_loading else 12
        self.record = {"captures": [], "direct_resume_frames": {}, "menu_frames": [], "checks": []}

    def art_check(self, p, slot, prompt, animated=True):
        verify_art(p, self.art, prompt, animated, slot=None if self.args.expect_baseline else slot,
                   legacy_cue=self.args.expect_baseline, slot_keys=self.pilot)
        assert splash_state(p) == ("empty", "active", "result", "unreadable")[prompt]
        assert splash_slot(p) == (None if self.args.expect_baseline else slot)

    def capture(self, p, label):
        p.tick(1, render=True)
        path = self.args.output / (label + ".png")
        p.screen.image.save(path)
        self.record["captures"].append({"file": path.name, "sha256": sha256(path)})

    def menu(self, p, slot, name):
        frames = menu_entry(p, slot, name, self.args.expect_baseline)
        self.record["menu_frames"].append({"slot": slot + 1, "name": name, "frames": frames})

    def state(self, raw, slot):
        return json.loads(subprocess.check_output([str(self.args.planner), "--title-captain-state"],
                          input=raw[slot * BANK:(slot + 1) * BANK]))

    def name(self, raw, slot):
        return bytes.fromhex(self.state(raw, slot)["name"]).split(b"\0", 1)[0].decode("ascii")

    def live_identity(self, p, raw, slot):
        expected = subprocess.check_output([str(self.args.planner), "--title-captain-game"],
                                           input=raw[slot * BANK:(slot + 1) * BANK])
        address = self.names["st_main_game"][1]
        assert game_bytes(p, address, len(expected)) == expected, "Wrong captain or changed resumed game"

    def family(self, initial):
        selected = {0: bytes(initial)}
        with loaded(self.args.rom, initial) as p:
            self.art_check(p, 0, 1)
            self.capture(p, "slot-1-initial-title")
            frames, self.record["motion"] = motion_frames(p, self.art, prompt=1,
                slot=None if self.args.expect_baseline else 0, legacy_cue=self.args.expect_baseline, slot_keys=self.pilot)
            frames[0].save(self.args.output / "title-motion.gif", save_all=True,
                           append_images=frames[1:], duration=67, loop=0)
            assert cartridge(p) == initial
            self.menu(p, 0, NAMES[0]); self.capture(p, "slot-1-initial-menu")
            # Merely highlighting another family member must not select it.
            press(p, "up"); press(p, "down"); press(p, "b")
            menu_fields(p, 0, NAMES[0], self.args.expect_baseline)
            press(p, "left"); self.art_check(p, 0, 1)
            assert cartridge(p) == initial
            for current, target in ((0, 1), (1, 2), (2, 3), (3, 0)):
                self.menu(p, current, NAMES[current])
                press(p, "up")
                assert "SELECT CAREER SLOT" in screen_lines(p)
                for _ in range((target - current) % 4):
                    press(p, "down")
                press(p, "a")
                initial[BANK - 1] = selector(target)
                menu_fields(p, target, NAMES[target], self.args.expect_baseline)
                self.capture(p, f"slot-{target + 1}-menu")
                press(p, "left"); self.art_check(p, target, PROMPTS[target])
                assert cartridge(p) == initial, "Slot selection changed a career"
                selected[target] = cartridge(p)
                self.capture(p, f"slot-{target + 1}-title")
            # Keep the existing real settings route and still-frame gate.
            self.menu(p, 0, NAMES[0]); press(p, "right")
            assert "FLIGHT CONTROLS" in screen_lines(p)
            press(p, "a"); assert "Reduced motion: ON" in screen_lines(p)
            press(p, "b"); menu_fields(p, 0, NAMES[0], self.args.expect_baseline)
            press(p, "left"); self.art_check(p, 0, 1, animated=False)
            p.tick(1, render=True); still = pixels(p)
            p.tick(128, render=True); self.art_check(p, 0, 1, animated=False)
            assert pixels(p) == still, "Reduced-motion title animates"
            changed = cartridge(p)
            assert changed[:BANK - 2] == initial[:BANK - 2] and changed[BANK - 1:] == initial[BANK - 1:]
            self.capture(p, "reduced-motion")
        self.record["checks"].extend(["Two named active careers, full 20-character name, empty slot and named result selected with real controls",
            "Slot-picker cancellation and all passive navigation preserve careers; selection changes only its metadata byte",
            "Every art cell/pattern outside the exact cue, moon phases, lamp flicker, synchronized glint, shuttle motion and Reduced Motion preserved"])
        return selected

    def cold_actions(self, selected):
        if self.pilot:
            with loaded(self.args.rom, selected[0]) as p:
                press(p, "up")
                assert "> SLOT 1: ACTIVE" in screen_lines(p), screen_lines(p)
                press(p, "up")
                assert "> SLOT 4: RESULT" in screen_lines(p)
                press(p, "b")
                self.art_check(p, 0, 1)
                assert cartridge(p) == selected[0]
                press(p, "down")
                press(p, "down")
                self.capture(p, "choose-other-captain")
                assert "> SLOT 2: ACTIVE" in screen_lines(p)
                assert cartridge(p) == selected[0]
                press(p, "a", settle=900)
                assert "Credits: 7654" in screen_lines(p)
                assert cartridge(p) == selected[1]
        for slot in (0, 1, 3):
            raw = selected[slot]
            for key in ("a", "start"):
                with loaded(self.args.rom, raw) as p:
                    self.art_check(p, slot, PROMPTS[slot])
                    if slot != 3:
                        frames = direct_resume(p, key, self.resume_limit)
                        self.record["direct_resume_frames"][f"slot-{slot + 1}-{key}"] = frames
                        assert f"Credits: {4321 if not slot else 7654}" in screen_lines(p)
                        print(f"TITLE_DIRECT_RESUME slot {slot + 1} {key}: {frames}f", flush=True)
                    else:
                        press(p, key, settle=900)
                        rows = screen_lines(p)
                        assert "MOON CLAIMED" in rows and "Credits: 1234" in rows, rows
                    self.live_identity(p, raw, slot)
                    assert cartridge(p) == raw, "Passive resume/result viewing changed SRAM"
                    self.capture(p, f"slot-{slot + 1}-cold-{key}")
                    if slot == 3:
                        press(p, "b"); self.art_check(p, slot, 2)
                        self.menu(p, slot, NAMES[slot])
                        assert cartridge(p) == raw
        self.record["checks"].append(f"Cold A/START restores the exact selected captain within {self.resume_limit} frames or views its named result without saving/scoring")

    def first_lesson(self, raw):
        with loaded(self.args.rom, raw) as p:
            press(p, "start")
            assert "FLIGHT SCHOOL 1/6" in screen_lines(p)
            for key in ["a"] * 7 + ["right"] + ["a"] * 7 + ["b"]:
                press(p, key, settle=40)
            assert "SAFE AT PORT" in screen_lines(p)
            assert cartridge(p) == raw
            press(p, "start")
            assert "Next: Skill points" in screen_lines(p)
            trained = cartridge(p)
            assert trained[:2*BANK] == raw[:2*BANK] and trained[3*BANK:] == raw[3*BANK:]
            assert trained != raw
            press(p, "a")
            assert "Left frees a point" in screen_lines(p)
            for key in ("left", "down", "right"):
                press(p, key)
            rows = screen_lines(p)
            assert "PILOT: 4" in rows and ">FIGHTER: 6" in rows and "Used: 20/20 Left: 0" in rows, rows
            self.capture(p, "allocate-skills")
            assert cartridge(p) == trained
        with loaded(self.args.rom, trained) as p:
            press(p, "a")
            assert "NEW COMMANDER" in screen_lines(p)
            assert cartridge(p) == trained
        self.record["checks"].append("Complete first flight, reallocate a point, reboot with only the slot's training token")

    def new_careers(self, selected):
        for slot in (2, 1):
            raw = selected[slot]
            with loaded(self.args.rom, raw) as p:
                self.art_check(p, slot, PROMPTS[slot])
                if slot == 1:
                    self.menu(p, slot, NAMES[slot]); press(p, "start")
                    if self.pilot:
                        assert "Allocate 20 points" in screen_lines(p)
                        press(p, "a")
                    assert "career in slot 2?" in screen_lines(p)
                    press(p, "b")
                    if self.pilot:
                        assert "NEW COMMANDER" in screen_lines(p)
                        press(p, "b")
                    menu_fields(p, slot, NAMES[slot], self.args.expect_baseline)
                    press(p, "left"); self.art_check(p, slot, 1)
                    assert cartridge(p) == raw, "Replacement cancellation changed SRAM"
                    self.menu(p, slot, NAMES[slot]); press(p, "start")
                if self.pilot:
                    if slot == 2:
                        press(p, "a")
                        assert "FLIGHT SCHOOL 1/6" in screen_lines(p)
                        assert "B: Skip to skills" in screen_lines(p)
                        self.capture(p, "first-flight")
                        press(p, "b")
                    assert "Left frees a point" in screen_lines(p)
                    assert cartridge(p) == raw
                    if slot == 1:
                        press(p, "a")
                        assert "career in slot 2?" in screen_lines(p)
                press(p, "a", settle=1800)
                assert screen_lines(p)[17] in HUB_FOOTERS and "Credits: 1000" in screen_lines(p)
                after = cartridge(p)
                assert after[:slot * BANK] == raw[:slot * BANK] and after[(slot + 1) * BANK:] == raw[(slot + 1) * BANK:]
                assert after[slot * BANK:(slot + 1) * BANK] != raw[slot * BANK:(slot + 1) * BANK]
                name = self.name(after, slot)
                assert name and name != NAMES[slot]
                save_and_exit_port(p)
                self.art_check(p, slot, 1)
                saved = cartridge(p)
                assert self.name(saved, slot) == name
                assert saved[:slot * BANK] == raw[:slot * BANK] and saved[(slot + 1) * BANK:] == raw[(slot + 1) * BANK:]
                self.menu(p, slot, name); self.capture(p, f"slot-{slot + 1}-new-name")
                assert cartridge(p) == saved
            with loaded(self.args.rom, saved) as p:
                self.art_check(p, slot, 1); self.menu(p, slot, name)
                assert cartridge(p) == saved
            self.record.setdefault("created_names", {})[str(slot + 1)] = name
        self.record["checks"].append("Empty-slot creation and confirmed active replacement affect only their slot; cancel and cold return never show a stale name")

    def corrupt_refusal(self, selected):
        raw = bytearray(selected[3])
        raw[3 * BANK:] = unreadable(selected[0][:BANK])
        with loaded(self.args.rom, raw) as p:
            self.art_check(p, 3, 1)
            press(p, "start"); self.art_check(p, 3, 3)
            assert cartridge(p) == raw, "Failed resume wrote SRAM"
            self.capture(p, "unreadable-title")
            press(p, "start"); menu_fields(p, 3, "", self.args.expect_baseline, failed=True)
            self.capture(p, "unreadable-menu")
            press(p, "start")
            if self.pilot:
                assert "NEW COMMANDER" in screen_lines(p)
                press(p, "a")
            assert "career in slot 4?" in screen_lines(p)
            press(p, "b")
            if self.pilot:
                press(p, "b")
            menu_fields(p, 3, "", self.args.expect_baseline, failed=True)
            assert cartridge(p) == raw
            press(p, "left"); self.art_check(p, 3, 3)
        self.record["checks"].append("Existing CRC-valid corrupt-name refusal and replacement cancellation retained; failed menu has no stale captain")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--baseline", type=Path)
    parser.add_argument("--expect-baseline", action="store_true")
    parser.add_argument("--integrated-loading", action="store_true")
    parser.add_argument("--rom-source-revision")
    args = parser.parse_args()
    args.rom, args.planner, args.output = (p.resolve() for p in (args.rom, args.planner, args.output))
    args.output.mkdir(parents=True, exist_ok=True)
    test = TitleCheck(args)
    initial = bytearray(subprocess.check_output([str(args.planner), "--title-captain-family"]))
    assert len(initial) == 4 * BANK
    initial[BANK - 1] = selector(0)
    files = ("scripts/emulator_title_slots.py", "scripts/emulator_title_art_review.py", "scripts/emulator_defeat_test.py",
             "tests/title_captain_fixture.h", "tests/emulator_career_planner.c", "tests/emulator_quest_planner.c",
             "src/title_art.c", "src/title_art_tiles.h")
    summary = {"rom_sha256": sha256(args.rom), "symbols_sha256": sha256(args.rom.with_suffix(".noi")),
               "planner_sha256": sha256(args.planner), "fixture_sha256": hashlib.sha256(initial).hexdigest(),
               "fixture_save_copies_per_career": 1,
               "direct_resume_frame_limit": test.resume_limit,
               "direct_resume_gate": "measured preexisting integrated loading-only baseline" if args.integrated_loading else "existing 12-frame title-resume gate",
               "rom_source_revision": args.rom_source_revision, "clock": "always-double" if EXPECT_FAST else "loading-only",
               "mode": "baseline-negative-control" if args.expect_baseline else "acceptance",
               "test_checkout_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
               "test_checkout_files_sha256": {name: sha256(ROOT / name) for name in files}}
    selected = test.family(initial)
    test.cold_actions(selected)
    if test.pilot:
        test.first_lesson(selected[2])
    test.new_careers(selected)
    test.corrupt_refusal(selected)
    if args.baseline:
        summary["baseline_rom_sha256"] = sha256(args.baseline)
        summary["baseline_menu_frames"] = {}
        for slot in range(4):
            with loaded(args.baseline, selected[slot]) as p:
                verify_art(p, test.art, PROMPTS[slot], legacy_cue=True)
                frames = menu_entry(p, slot, NAMES[slot], baseline=True)
                assert cartridge(p) == selected[slot]
                summary["baseline_menu_frames"][str(slot + 1)] = frames
        print("TITLE_MENU_ENTRY baseline:", summary["baseline_menu_frames"], "candidate:", test.record["menu_frames"], flush=True)
    summary.update(test.record); summary["result"] = "pass"
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PASS: " + ("baseline cue absent and menu name blank; " if args.expect_baseline else "exact slot cue and full captain names; ") +
          f"family controls, cold A/START, {test.resume_limit}-frame resume, result, cancel/replacement, artwork/motion and SRAM", flush=True)


if __name__ == "__main__":
    main()
