#!/usr/bin/env python3
"""Confirm partial rare-shield transfers using real saves and native controls.

The matching planner grants two or three shields through Og's actual reward
and validates its production codec. Runtime state is changed only by buttons;
autosaved results are decoded by that same codec and resumed on a cold boot.
"""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import boot, open_hub_option, press, screen_lines
from emulator_interrupted_save import BANK, cartridge, newest, stride
from emulator_showroom_response import enter_showroom, slow

CHARGES = (123, 234, 345)
SHIELD_REFUND = 33750  # Existing 75% trade-in of a 45,000-credit shield.
CASES = (("--ship-transfer-two", 2, 4, "Bumblebee", 2, "Firefly", 1),
         ("--ship-transfer-three", 3, 8, "Termite", 4, "Bumblebee", 2))


def decoded(planner, raw):
    fields = list(map(int, subprocess.check_output(
        [str(planner), "--ship-transfer-state"], input=raw[:BANK]).split()))
    assert len(fields) == 8, fields
    return {"ship": fields[0], "credits": fields[1],
            "shields": [[fields[i], fields[i + 1]] for i in range(2, 8, 2)]}


def expected_shields(count):
    return [[2, CHARGES[i]] if i < count else [-1, 0] for i in range(3)]


def field(row, label):
    assert row.startswith(label), (label, row)
    return int(row[len(label):].strip())


def quote(rows):
    return -field(rows[13], "Refund:") if rows[13].startswith("Refund:") else field(rows[13], "Cost:")


def choose_hull(p, name):
    for _ in range(10):
        if screen_lines(p)[1] == name:
            return
        slow(p, "down")
    raise AssertionError(("Hull missing", name, screen_lines(p)))


def fitted(p, name, capacity, kept, output):
    slow(p, "select")
    rows = screen_lines(p)
    assert rows[0] == "INSTALLED EQUIPMENT" and rows[1].endswith(name), rows
    assert rows[7].split() == ["SHIELDS", f"{kept}/{capacity}"], rows
    for slot in range(3):
        want = (f"Lightning {CHARGES[slot]}/350" if slot < kept else
                "(empty)" if slot < capacity else "(not available)")
        assert rows[8 + slot] == f"{slot + 1} {want}", rows
    p.screen.image.save(output)
    slow(p, "b")


def check_review(p, name, count, capacity, keep, cash, output):
    rows = screen_lines(p)
    p.screen.image.save(output)
    caps = {"Firefly": "C20 F17", "Bumblebee": "C25 F15", "Hornet": "C20 F16"}
    assert rows[0].startswith("CONFIRM TRADE") and rows[1] == name.ljust(12) + caps[name], rows
    want = f"Lightning   KEEP {capacity}/{count}" if keep else "Lightning       SELL"
    assert rows[10] == want, ("Wrong rare-shield transfer", want, rows)
    assert not rows[11] and not rows[12], "Transfer label overflowed into another row"
    assert field(rows[14], "Cash:") == cash
    assert field(rows[15], "After:") == cash - quote(rows)
    assert rows[0] == "CONFIRM TRADE   L/R", rows
    assert rows[16:] == ["Other gear sold", "A: Confirm B: Cancel"], rows
    assert_speed(p)
    return quote(rows)


def check(rom, planner, fixtures, case, keep, output):
    fixture, count, old_hull, old_name, hull, name, capacity = case
    output.mkdir(parents=True, exist_ok=True)
    # Every bank is a genuine, independently encoded career. Distinct populated
    # neighbours make an unintended write to another player's bank observable.
    other = "--ship-transfer-three" if count == 2 else "--ship-transfer-two"
    initial = b"".join(fixtures[key][:BANK] for key in
                       (fixture, "--ship-quote-clean", "--equipment-overview", other))
    before = decoded(planner, initial)
    assert before["ship"] == old_hull and before["shields"] == expected_shields(count)
    cash = before["credits"]
    scale = 1 if EXPECT_FAST else 2
    with TemporaryDirectory(prefix="starport-ship-transfer-") as tmp:
        local = Path(tmp) / "transfer.gbc"
        shutil.copyfile(rom, local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p = boot(local)
        try:
            press(p, "a", settle=1200)
            saved = cartridge(p)
            assert decoded(planner, saved) == before
            open_hub_option(p, "SHIPYARD")
            assert field(screen_lines(p)[3], "Credits:") == cash
            fitted(p, old_name, count, count, output / "before-equipment.png")
            enter_showroom(p)

            choose_hull(p, name)
            # Holding A opens one review; it must never complete the trade.
            p.button_press("a")
            p.tick(60 * scale)
            p.button_release("a")
            p.tick(40)
            keep_delta = check_review(p, name, count, capacity, True, cash, output / "keep-review.png")
            assert cartridge(p) == saved
            slow(p, "right")
            sell_delta = check_review(p, name, count, capacity, False, cash, output / "sell-review.png")
            assert keep_delta - sell_delta == capacity * SHIELD_REFUND
            slow(p, "left")
            assert check_review(p, name, count, capacity, True, cash, output / "keep-review.png") == keep_delta

            # Cancel wins over Confirm, including when A remains held after B.
            p.button_press("a")
            p.button_press("b")
            p.tick(4 * scale)
            p.button_release("b")
            p.tick(40 * scale)
            p.button_release("a")
            p.tick(40)
            assert screen_lines(p)[0].startswith("SHOWROOM") and screen_lines(p)[1] == name
            slow(p, "b")
            assert field(screen_lines(p)[3], "Credits:") == cash
            fitted(p, old_name, count, count, output / "cancelled-equipment.png")
            assert cartridge(p) == saved, "Cancelled trade wrote SRAM"
            assert decoded(planner, cartridge(p)) == before

            enter_showroom(p)
            # Multiple retained items also show their full count when they fit.
            if count == 2 and keep:
                choose_hull(p, "Hornet")
                slow(p, "a")
                check_review(p, "Hornet", 2, 2, True, cash, output / "keep-all-review.png")
                slow(p, "b")
            choose_hull(p, name)
            slow(p, "a")
            if not keep:
                slow(p, "right")
            delta = check_review(p, name, count, capacity, keep, cash, output / "committed-review.png")
            assert delta == (keep_delta if keep else sell_delta)
            expected = {"ship": hull, "credits": cash - delta,
                        "shields": expected_shields(capacity if keep else 0)}
            old_sequence = newest(saved[:BANK], stride(saved[:BANK]))[1]
            press(p, "a", settle=1200)  # Ship purchases save automatically.
            rows = screen_lines(p)
            assert rows[2] == f"{name} SHIPYARD" and field(rows[3], "Credits:") == expected["credits"], rows
            committed = cartridge(p)
            assert committed[:BANK] != saved[:BANK], "Confirmed trade did not autosave"
            assert committed[BANK:] == saved[BANK:], "Trade changed another player's career"
            assert newest(committed[:BANK], stride(committed[:BANK]))[1] == (old_sequence + 1) % (1 << 32)
            assert decoded(planner, committed) == expected, (decoded(planner, committed), expected)
            fitted(p, name, capacity, capacity if keep else 0, output / "after-equipment.png")
            assert cartridge(p) == committed, "Equipment inspection wrote SRAM"

            # Resume the exact cartridge bytes produced by the native purchase.
            p.stop(save=False)
            local.with_suffix(".gbc.ram").write_bytes(committed)
            p = boot(local)
            press(p, "a", settle=1200)
            open_hub_option(p, "SHIPYARD")
            rows = screen_lines(p)
            assert rows[2] == f"{name} SHIPYARD" and field(rows[3], "Credits:") == expected["credits"], rows
            fitted(p, name, capacity, capacity if keep else 0, output / "resumed-equipment.png")
            assert decoded(planner, cartridge(p)) == expected
            assert cartridge(p) == committed, "Cold resume changed cartridge bytes"
            assert_speed(p)
            (output / "result.json").write_text(json.dumps(
                {"before": before, "keep_delta": keep_delta, "sell_delta": sell_delta,
                 "choice": "KEEP" if keep else "SELL", "after": expected}, indent=2) + "\n")
        finally:
            p.stop(save=False)
    print(f"PASS: {count} shields -> {capacity} slots, {'KEEP' if keep else 'SELL'}: "
          "exact quote, cancellation, retained charges, autosave, cold resume and four-bank isolation")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/ship-transfer"))
    args = parser.parse_args()
    planner = args.planner.resolve()
    fixtures = {key: subprocess.check_output([str(planner), key]) for key in
                ("--ship-transfer-two", "--ship-transfer-three", "--ship-quote-clean", "--equipment-overview")}
    assert all(len(raw) == 4 * BANK for raw in fixtures.values())
    for case in CASES:
        for keep in (True, False):
            output = args.output / f"{case[1]}-to-{case[-1]}-{'keep' if keep else 'sell'}"
            check(args.rom, planner, fixtures, case, keep, output)


if __name__ == "__main__":
    main()
