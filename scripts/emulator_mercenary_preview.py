#!/usr/bin/env python3
"""Check the Personnel skill preview against real hires and Commander Stats.

Fixtures use the production save codecs. The native game is only read; all
browsing, hiring, dismissal and cancellation and cold resumes use normal controls.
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

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_crew_test import (assert_berth_icons, measure_recruit_return,
    panel_state, portrait_pixels, verify_personnel_panel)
from emulator_defeat_test import boot, open_hub_option, open_title_menu, press, read_console_span, screen_lines
from emulator_flight_practice import check_action_footer
from emulator_interrupted_save import BANK, cartridge, newest, stride
from profile_startup import symbols

ROOT = Path(__file__).resolve().parents[1]
CASES = {
    "named": ([5, 5, 5, 5], [7, 5, 5, 10]),
    "zero-cash": ([5, 5, 5, 5], [7, 5, 5, 10]),
    "strong-crew": ([15, 10, 10, 13], [15, 10, 10, 13]),
    "equipment-hard": ([8, 8, 5, 8], [10, 8, 5, 13]),
    "impossible": ([9, 7, 4, 4], [11, 7, 4, 9]),
    "bonus-cap": ([11, 6, 9, 9], [16, 11, 12, 14]),
    "blocked": ([7, 5, 5, 5], [7, 5, 5, 5]),
    "zeethibal": ([5, 5, 5, 5], [10, 8, 5, 5]),
}


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def check_skill_motion(p, settled, before, after, reduced=False, loss=False):
    """Sample the real redraw. Only the changed pips may pulse. Losses have a fixed hatch."""
    expected = {(48 + 4 * point + x, (11 + skill) * 8 + y)
                for skill in range(4) for point in range(before[skill], after[skill])
                for x in range(3) for y in range(1, 7)
                if not loss or y in (1, 6) or x % 2 == y % 2}
    if reduced:
        expected.clear()
    variants = set()
    for tick in range(24):
        p.tick(4, render=True)
        image = p.screen.image.convert("RGB").tobytes()
        if image == settled:
            continue
        assert tick < 18, "Recruit highlight did not settle"
        changed = {(i // 3 % 160, i // 480) for i, (a, b) in enumerate(zip(image, settled)) if a != b}
        assert changed == expected, (len(changed), len(expected), list(changed ^ expected)[:5])
        variants.add(image)
    if expected:
        assert len(variants) >= 3, "Missing recruit highlight ramp"
    return len(variants)


def run(args, case):
    output = args.output / case
    output.mkdir(parents=True, exist_ok=True)

    def api(command, data=None):
        return subprocess.check_output([str(args.planner), "--mercenary-preview-" + command], input=data)

    original = api(case)
    assert len(original) == 4 * BANK
    game = api("game", original[:BANK])
    original_game = game
    initial = json.loads(api("state", game))
    expected_before, expected_after = CASES[case]
    assert (initial["skills"], initial["preview"]) == (expected_before, expected_after), initial
    assert initial["status"] == (9 if case == "blocked" else 0), initial
    if case == "named":
        assert initial["raw"] == [7, 5, 3, 10] and initial["wage"] == 75
    if case == "zero-cash":
        assert initial["credits"] == 0 and initial["debt"] == 200000
    if case == "bonus-cap":
        assert initial["jarek"] == 2 and initial["contracts"] == 4 and initial["wage"] == 120
    if case == "zeethibal":
        assert initial["offer"] == 30 and initial["wage"] == 0
    record = {"case": case, "fixture_sha256": digest(original), "initial": initial,
              "captures": [], "metrics": {}}
    names = symbols(args.rom.with_suffix(".noi"))
    address = names["st_main_game"][1]
    saved, calls = original, []

    with TemporaryDirectory(prefix="starport-personnel-") as temp:
        local = Path(temp) / "personnel.gbc"
        shutil.copyfile(args.rom, local)
        local.with_suffix(".gbc.ram").write_bytes(original)
        p = boot(local)

        def value(name):
            pos = names["st_main_" + name][1]
            return p.memory[1, pos] if pos >= 0xd000 else p.memory[pos]

        def live():
            return game_bytes(p, address, len(game))

        def tap(key, settle=90):
            press(p, key, settle=settle)
            assert_speed(p)

        def unchanged():
            assert live() == game, (case, "Browsing changed full game/RNG/quotes")
            assert cartridge(p) == saved, (case, "Browsing wrote SRAM")

        def capture(label):
            p.tick(1, render=True)
            path = output / (label + ".png")
            p.screen.image.save(path)
            record["captures"].append({"file": str(path.relative_to(args.output)),
                                       "sha256": digest(path.read_bytes()), "screen": screen_lines(p)})

        def stats(label, expected):
            assert value("page") == 1
            open_hub_option(p, "CAREER"); tap("right")
            rows = screen_lines(p)
            assert "COMMANDER STATS" in rows, rows
            actual = [int(read_console_span(p, 7 + i, 10, 10).split("/")[1]) for i in range(4)]
            assert actual == expected, (case, actual, expected)
            capture(label); unchanged()
            tap("b"); tap("b"); assert value("page") == 1
            unchanged()

        def roster():
            assert value("page") == 1
            tap("select"); tap("left")
            assert value("page") == 36 and value("roster_selected") == 0

        def leave():
            tap("b"); tap("b"); assert value("page") == 1

        try:
            tap("a", 1200); unchanged()
            p.hook_register(*names["st_mercenary_hire"], lambda _: calls.append(1), None)
            stats("stats-before", expected_before)
            roster(); unchanged()
            rows = screen_lines(p)
            assert rows[10] == ("Hire skills" if initial["status"] else "Ship skills Now>Hire"), rows
            wage=initial["wage"]
            if initial["status"]:
                assert rows[8:10]==["Hire pay",f"{wage} cr/warp"],rows
            else:
                assert rows[8]==(f"+{wage} cr/warp" if wage else "Free"),rows
                assert rows[9]==f"Total {initial['wages']+wage} cr",rows
                assert (rows[15]=="No skill gain")== (expected_before==expected_after),rows
            assert rows[4] == f"Wages: {initial['wages']} cr/warp", rows
            assert_berth_icons(p, 3, initial["berths"], initial["capacity"], 2)
            verify_personnel_panel(p, initial["raw"],
                None if initial["status"] else expected_before,
                None if initial["status"] else expected_after)
            footer = "B: Back" if initial["status"] else "A: Hire B: Back"
            check_action_footer(p, footer, 0)
            if initial["status"]: assert rows[15] == "No free berth", rows
            portrait, panel = portrait_pixels(p), panel_state(p)
            capture("hire-preview")
            settled = p.screen.image.convert("RGB").tobytes()

            tap("down"); unchanged()
            if initial["aboard"][0]:
                assert screen_lines(p)[10] == "Crew skills"
                aboard = panel_state(p)
                tap("a"); assert value("roster_confirm")
                check_action_footer(p, "A: Confirm B: Cancel", 0)
                tap("b"); assert not value("roster_confirm") and panel_state(p) == aboard
                unchanged()
            else:
                assert "Empty berth" in screen_lines(p)
                assert portrait_pixels(p) != portrait
            elapsed = measure_recruit_return(p, panel)
            if EXPECT_FAST: assert elapsed <= 12, (case, elapsed)
            record["metrics"]["candidate-return"] = elapsed
            record["metrics"]["pulse-variants"] = check_skill_motion(
                p, settled, expected_before, expected_after)
            assert panel_state(p) == panel
            if case == "named":
                # Select Reduced Motion using the title menu on a separate copy.
                copy = Path(temp) / "reduced.gbc"
                shutil.copyfile(args.rom, copy)
                copy.with_suffix(".gbc.ram").write_bytes(original)
                q = boot(copy)
                try:
                    open_title_menu(q)
                    for key in ("right", "a", "b"):
                        press(q, key)
                    press(q, "a", 1200)
                    press(q, "select")
                    reduced_save = cartridge(q)
                    press(q, "left", 20)
                    assert panel_state(q) == panel
                    check_skill_motion(q, settled, expected_before, expected_after, reduced=True)
                    assert cartridge(q) == reduced_save
                finally:
                    q.stop(save=False)
            assert portrait_pixels(p) == portrait
            unchanged(); assert not calls
            leave(); unchanged(); roster(); unchanged()
            assert panel_state(p) == panel
            capture("reopened")

            if initial["status"]:
                p.button_press("a"); p.tick(120); p.button_release("a"); p.tick(180)
                assert len(calls) == 1 and not value("roster_confirm")
                unchanged(); check_action_footer(p, "B: Back", 0)
                assert screen_lines(p)[15] == "No free berth"
                capture("refused")
                p.button_press("a"); p.button_press("b"); p.tick(2)
                p.button_release("a"); p.button_release("b"); p.tick(180)
                assert value("page") == 30 and len(calls) == 1
                unchanged(); tap("b"); unchanged()
            else:
                expected = api("hire", game)
                after = json.loads(api("state", expected))
                assert after["skills"] == initial["preview"]
                assert after["credits"] == initial["credits"] and after["debt"] == initial["debt"]
                assert after["rng"] == initial["rng"] and after["berths"] == initial["berths"] + 1
                assert after["wages"] == initial["wages"] + initial["wage"]
                p.button_press("a"); p.tick(120); p.button_release("a"); p.tick(1200)
                assert len(calls) == 1 and not value("roster_confirm")
                assert live() == expected, (case, "Actual immediate hire differs from transaction oracle")
                game = expected; saved = cartridge(p)
                assert saved[BANK:] == original[BANK:]
                assert api("game", saved[:BANK]) == game
                assert newest(saved[:BANK], stride(saved[:BANK]))[1] == \
                    (newest(original[:BANK], stride(original[:BANK]))[1] + 1) % (1 << 32)
                assert screen_lines(p)[4] == f"Wages: {after['wages']} cr/warp"
                assert screen_lines(p)[15]==rows[5].split()[-1]+" joined"
                capture("hired")
                # The same person retains the same portrait and raw ratings
                # when selected aboard; preview-only comparisons disappear.
                index = after["aboard"].index(initial["offer"]) + 1
                for _ in range(index): tap("down")
                assert screen_lines(p)[10] == "Crew skills"
                assert portrait_pixels(p) == portrait
                for i, raw in enumerate(initial["raw"]):
                    assert int(read_console_span(p, 11 + i, 18, 2)) == raw
                capture("aboard"); unchanged()
                aboard = panel_state(p)
                tap("a"); assert value("roster_confirm")
                rows = screen_lines(p)
                assert rows[8:11] == [f"Save {wage} cr", f"Total {initial['wages']} cr", "Ship skills Now>New"], rows
                assert rows[15] == "Confirm dismissal?", rows
                assert rows[16] == ("No skill loss" if expected_before == expected_after else ""), rows
                check_action_footer(p, "A: Confirm B: Cancel", 0)
                for i, (now, new) in enumerate(zip(expected_after, expected_before)):
                    sep = ">" if now != new else "="
                    assert read_console_span(p, 11+i, 15, 5) == f"{now:2d}{sep}{new:2d}", rows
                    addr = 0x9800 + (11+i)*32 + 18
                    assert bytes(p.memory[1, addr:addr+2]) == bytes([4 if now != new else 0])*2
                assert portrait_pixels(p) == portrait
                capture("dismiss-preview"); unchanged()
                steady = p.screen.image.convert("RGB").tobytes()
                if case == "named":
                    copy.with_suffix(".gbc.ram").write_bytes(saved)
                    q = boot(copy)
                    try:
                        open_title_menu(q)
                        for key in ("right", "a", "b"):
                            press(q, key)
                        press(q, "a", 1200)
                        for key in ("select", "left", "down"):
                            press(q, key)
                        reduced_save = cartridge(q)
                        press(q, "a", 12)
                        assert q.screen.image.convert("RGB").tobytes() == steady
                        check_skill_motion(q, steady, expected_before, expected_after, reduced=True, loss=True)
                        assert cartridge(q) == reduced_save
                    finally:
                        q.stop(save=False)
                tap("b"); assert not value("roster_confirm") and panel_state(p) == aboard
                tap("a", 10)
                record["metrics"]["loss-variants"] = check_skill_motion(
                    p, steady, expected_before, expected_after, loss=True)
                tap("b"); assert not value("roster_confirm") and panel_state(p) == aboard
                unchanged(); leave()
                stats("stats-after", expected_after)
                p.tick(1200); unchanged()
                record["after"] = after
                record["saved_sha256"] = digest(saved)
                p.stop(save=False)
                local.with_suffix(".gbc.ram").write_bytes(saved)
                p = boot(local); tap("a", 1200); unchanged()
                stats("stats-cold-resume", expected_after)
                roster()
                for _ in range(index): tap("down")
                tap("a", 12); unchanged()
                tap("a", 1200)
                assert live() == original_game, (case, "Dismissal did not restore pre-hire state")
                saved = cartridge(p)
                assert saved[BANK:] == original[BANK:] and api("game", saved[:BANK]) == original_game
                game = original_game
                assert screen_lines(p)[4] == f"Wages: {initial['wages']} cr/warp"
                leave(); stats("dismissed-stats", expected_before)
                if case == "named":
                    p.stop(save=False)
                    local.with_suffix(".gbc.ram").write_bytes(saved)
                    p = boot(local); tap("a", 1200); unchanged()
                    stats("dismissed-resume", expected_before)
            record["result"] = "pass"
            (output / "failure.png").unlink(missing_ok=True)
        except BaseException:
            p.screen.image.save(output / "failure.png")
            raise
        finally:
            p.stop(save=False)
    print("PASS mercenary preview:", case, flush=True)
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/mercenary-preview"))
    parser.add_argument("--case", choices=CASES)
    args = parser.parse_args()
    args.rom = args.rom.resolve(); args.planner = args.planner.resolve()
    cases = [args.case] if args.case else CASES
    results = [run(args, case) for case in cases]
    report = {"rom_sha256": digest(args.rom.read_bytes()),
              "planner_sha256": digest(args.planner.read_bytes()),
              "clock": "double" if EXPECT_FAST else "loading-only",
              "source_sha256": {name: digest((ROOT / name).read_bytes()) for name in (
                  "src/game.c", "src/mercenary.c", "src/mercenary_ui.c", "tests/mercenary_preview_fixture.h",
                  "scripts/emulator_mercenary_preview.py")}, "cases": results, "result": "pass"}
    (args.output / "summary.json").write_text(json.dumps(report, indent=2) + "\n")
    print(f"PASS: {len(results)} native crew previews, actual resulting skills/wages and four-bank isolation")


if __name__ == "__main__":
    main()
