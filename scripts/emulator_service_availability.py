#!/usr/bin/env python3
"""Exercise service eligibility through real controls and production saves.

No live memory writes. The packed production backend predicts the full accepted
game state; independent boundary cases also assert exact prices and outcomes.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import assert_speed
from emulator_defeat_test import boot, open_hub_option, press, screen_lines
from emulator_flight_practice import check_action_footer
from emulator_interrupted_save import BANK, cartridge
from profile_startup import symbols

CASES = {
    "pod-below": 2, "pod-exact": 0,
    "pod-reserve-below": 2, "pod-reserve-exact": 0, "pod-reserve-zero": 2, "pod-low-tech": 8,
    "hire-free": 0, "hire-full": 9, "hire-jarek": 9, "hire-wild": 9,
    "hire-contract": 9, "hire-none": 8, "hire-zeethibal": 0,
    "news-below": 2, "news-exact": 0,
    "news-reserve-below": 2, "news-reserve-exact": 0,
    "news-auto-below": 2, "news-auto-exact": 0, "news-paid": 0,
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def run(args, kind, expected_status):
    group = kind.split("-", 1)[0]
    output = args.output / kind
    output.mkdir(parents=True, exist_ok=True)

    def api(command, data=None):
        return subprocess.check_output([str(args.planner), "--service-ui-" + command], input=data)

    original = api(kind)
    assert len(original) == 4 * BANK
    game = api("game", original[:BANK])
    initial = json.loads(api("state", game))
    assert initial[group + "_status"] == expected_status, (kind, initial)
    if "below" in kind:
        assert initial["spendable"] == (1999 if group == "pod" else 2), initial
    elif kind.endswith("exact"):
        assert initial["spendable"] == (2000 if group == "pod" else 3), initial
    elif kind == "pod-reserve-zero":
        assert initial["credits"] == initial["fees"] == 24 and initial["spendable"] == 0, initial
    if group == "hire":
        assert initial["credits"] == 0, "Hiring must not acquire an up-front cash gate"
        if kind == "hire-zeethibal":
            assert initial["offer"] == 30 and initial["wage"] == 0
    names = symbols(args.rom.with_suffix(".noi"))
    record = {"case": kind, "initial": initial, "fixture_sha256": digest(original), "captures": []}
    with TemporaryDirectory(prefix="starport-services-") as temp:
        local = Path(temp) / "service.gbc"
        shutil.copyfile(args.rom, local)
        local.with_suffix(".gbc.ram").write_bytes(original)
        p = boot(local)

        def live():
            address = names["st_main_game"][1]
            assert 0xc000 <= address < address + len(game) <= 0xd000
            return bytes(p.memory[address:address + len(game)])

        def page():
            address = names["st_main_page"][1]
            return p.memory[1, address] if address >= 0xd000 else p.memory[address]

        def tap(key, settle=80):
            press(p, key, settle=settle)
            assert_speed(p)

        def unchanged():
            assert live() == game, (kind, "read-only controls changed game")
            assert cartridge(p) == original, (kind, "read-only controls wrote SRAM")

        def capture(label):
            p.tick(1, render=True)
            path = output / (label + ".png")
            p.screen.image.save(path)
            record["captures"].append({"file": str(path.relative_to(args.output)),
                                       "sha256": digest(path.read_bytes()), "screen": screen_lines(p)})

        def open_service():
            assert page() == 1
            if group == "pod":
                open_hub_option(p, "BANK"); tap("right")
                assert page() == 21
            else:
                tap("select"); tap("left" if group == "hire" else "select")
                assert page() == (36 if group == "hire" else 35)

        def leave():
            tap("b"); tap("b"); assert page() == 1

        try:
            tap("a", 1200); unchanged()
            open_service()
            auto_paid = group == "news" and "auto" in kind and expected_status == 0
            if auto_paid:
                game = api("apply-news", game)
                assert live() == game
            else:
                unchanged()
            rows = screen_lines(p)
            if group == "pod":
                assert "Pod cost: 2000 cr" in rows
                if "reserve" in kind:
                    assert rows[12] == f"Spendable: {initial['spendable']}", rows
                    assert rows[16] == f"Reserved: {initial['credits']-initial['spendable']}", rows
                else:
                    assert rows[12] == f"Cash: {initial['credits']}" and not rows[16], rows
                if expected_status:
                    assert rows[13] == ("NOT SOLD HERE" if expected_status == 8 else "NOT ENOUGH CREDITS"), rows
                footer = "B: Back" if expected_status else "A: Install pod B: Back"
            elif group == "hire":
                if expected_status == 9:
                    assert rows[15] == "No free berth", rows
                elif expected_status == 8:
                    assert any("No local hire" in row for row in rows), rows
                footer = "B: Back" if expected_status else "A: Hire B: Back"
            else:
                if initial["paid"] or auto_paid:
                    assert "Price: 3 cr" not in rows and any(row.startswith("HEADLINE ") for row in rows), rows
                    footer = None
                else:
                    assert "Price: 3 cr" in rows and not any(row.startswith("HEADLINE ") for row in rows), rows
                    if expected_status:
                        assert rows[13] == "Not enough credits", rows
                    footer = "B: Cancel" if expected_status else "A: Buy B: Cancel"
            if footer:
                check_action_footer(p, footer, 0 if group == "hire" else 7)
            capture("entry")
            if expected_status:
                tap("a"); unchanged()
                check_action_footer(p, footer, 0 if group == "hire" else 7)
                capture("refused")
                # B retains priority even while A is pressed.
                p.button_press("a"); p.button_press("b"); p.tick(2)
                p.button_release("a"); p.button_release("b"); p.tick(100)
                assert page() == (16 if group == "pod" else 30)
                unchanged(); tap("b"); assert page() == 1
                open_service(); unchanged()
                check_action_footer(p, footer, 0 if group == "hire" else 7)
                capture("reopened"); leave(); p.tick(360); unchanged()
            elif initial["paid"]:
                tap("a"); unchanged(); capture("reread"); leave(); unchanged()
            else:
                if not auto_paid:
                    # Cancel an available offer before accepting it; holding A
                    # must perform only the existing single transaction.
                    leave(); unchanged(); open_service(); unchanged()
                    game = api("apply-" + group, game)
                    p.button_press("a"); p.tick(100); p.button_release("a"); p.tick(150)
                    assert live() == game, (kind, "accepted action differs from production rules")
                after = json.loads(api("state", game))
                if group == "pod":
                    assert after["pod"] == 1 and after["insurance"] == 0
                    assert after["credits"] == initial["credits"] - 2000
                    check_action_footer(p, "A: Insure B: Back")
                elif group == "hire":
                    assert after["crew"][0] == initial["offer"] and after["credits"] == 0
                    check_action_footer(p, "B: Back", 0)
                else:
                    assert after["paid"] == 1 and after["credits"] == initial["credits"] - 3
                capture("accepted"); leave(); tap("start", 1200)
                saved = cartridge(p)
                assert saved[BANK:] == original[BANK:], (kind, "another family career changed")
                assert api("game", saved[:BANK]) == game == live()
                p.stop(save=False)
                local.with_suffix(".gbc.ram").write_bytes(saved)
                p = boot(local); tap("a", 1200)
                assert live() == game and cartridge(p) == saved, (kind, "cold resume changed accepted result")
                record["accepted"] = after
                record["saved_sha256"] = digest(saved)
            record["result"] = "pass"
            (output / "failure.png").unlink(missing_ok=True)
        except BaseException:
            p.screen.image.save(output / "failure.png")
            raise
        finally:
            p.stop(save=False)
    print("PASS", kind)
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/service-availability"))
    parser.add_argument("--case", choices=CASES)
    args = parser.parse_args()
    args.rom = args.rom.resolve(); args.planner = args.planner.resolve()
    cases = {args.case: CASES[args.case]} if args.case else CASES
    results = [run(args, kind, status) for kind, status in cases.items()]
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "report.json").write_text(json.dumps({"rom_sha256": digest(args.rom.read_bytes()),
                                                       "cases": results}, indent=2) + "\n")
    print(f"PASS: {len(results)} native service boundaries, exact transactions and four-bank isolation")


if __name__ == "__main__":
    main()
