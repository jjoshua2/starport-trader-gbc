#!/usr/bin/env python3
"""Actual GBC input for direct hub shortcuts and exact loan/repay amounts."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_encounter_actions import boot, press, screen_lines, open_hub_option

def bank_rows(p):
    rows = screen_lines(p)
    return int(rows[5].split(":")[1]), int(rows[6].split(":")[1])

def snapshot(p):
    return bytes(p.memory[0, 0xA000:0xBFFF]) + bytes([p.memory[0, 0xBFFF]])

def check(p):
    press(p, "start", 6000)
    press(p, "right")
    rows = screen_lines(p)
    assert rows[2] == "GALAXY NAVIGATOR", rows
    dest = rows[14]
    press(p, "b")
    press(p, "left")
    assert screen_lines(p)[2].startswith("BUY"), screen_lines(p)
    press(p, "b")
    press(p, "right")
    assert screen_lines(p)[14] == dest
    press(p, "b")
    open_hub_option(p, "BANK")
    credits, debt = bank_rows(p)
    limit = int(screen_lines(p)[9])
    assert limit >= 500 and not debt
    before = snapshot(p)
    press(p, "up")
    rows = screen_lines(p)
    assert rows[3] == "BORROW CREDITS" and rows[8] == f"Maximum: {limit}", rows
    press(p, "select")
    assert screen_lines(p)[10] == f"Amount: {limit}"
    press(p, "select")
    assert screen_lines(p)[10] == "Amount: 0"
    press(p, "b")
    assert bank_rows(p) == (credits, debt) and snapshot(p) == before
    press(p, "up")
    press(p, "down")  # 400
    press(p, "left")  # step 10
    press(p, "down")  # 390
    press(p, "left")  # step 1
    press(p, "down")  # 389
    assert screen_lines(p)[10] == "Amount: 389", screen_lines(p)
    press(p, "a")
    assert bank_rows(p) == (credits + 389, 389)
    press(p, "down")
    assert screen_lines(p)[3] == "REPAY DEBT"
    assert screen_lines(p)[10] == "Amount: 389"
    press(p, "select")
    assert screen_lines(p)[10] == "Amount: 0"
    press(p, "up")  # 100
    press(p, "left")
    press(p, "up")  # 110
    press(p, "up")  # 120
    press(p, "left")
    for _ in range(3):
        press(p, "up")
    assert screen_lines(p)[10] == "Amount: 123"
    press(p, "a")
    assert bank_rows(p) == (credits + 266, 266)
    press(p, "down")
    assert screen_lines(p)[10] == "Amount: 266"
    press(p, "a")
    assert bank_rows(p) == (credits, 0)
    # Retain legacy quick steps and coverage.
    press(p, "a")
    assert bank_rows(p) == (credits + 500, 500)
    press(p, "select")
    assert bank_rows(p) == (credits, 0)
    press(p, "right")
    assert "SHIP COVERAGE" in screen_lines(p)
    print("PASS: direct market/map shortcuts, exact loans and repayment, max/zero, cancellation, legacy controls")

if __name__ == "__main__":
    rom = Path(sys.argv[1])
    with TemporaryDirectory(prefix="starport-bank-ui-") as temp:
        local = Path(temp) / "bank.gbc"
        shutil.copyfile(rom, local)
        p = boot(local)
        try:
            check(p)
        finally:
            p.stop(save=False)
