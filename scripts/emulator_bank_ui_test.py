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

def attributes(p,row):
    return bytes(p.memory[1,0x9800+32*row:0x9800+32*row+20])

def expect_color(p,row,palette):
    assert attributes(p,row)==bytes([palette])*20,(row,palette,attributes(p,row))

def tilemap(p):
    return tuple(bytes(p.memory[0x9800+32*y:0x9800+32*y+20]) for y in range(18))

def measure(p, key, target, budget=6):
    p.button_press(key)
    for frame in range(1,budget+1):
        p.tick(1,render=False)
        if frame==2:p.button_release(key)
        assert not p.memory[0xFF4D]&0x80
        if tilemap(p)==target:
            p.button_release(key)
            p.tick(3,render=False)
            assert tilemap(p)==target
            return frame
    p.button_release(key)
    raise AssertionError(("bank redraw exceeded budget",screen_lines(p)))

def check(p):
    press(p, "start", 6000)
    press(p, "right")
    rows = screen_lines(p)
    assert rows[2] == "GALAXY MAP SEL:VIEW", rows
    dest = rows[14]
    press(p, "b")
    press(p, "left")
    assert screen_lines(p)[2].startswith("BUY"), screen_lines(p)
    press(p, "b")
    press(p, "right")
    assert screen_lines(p)[14] == dest
    press(p, "b")
    # Snapshot the actual styled hub with Bank highlighted before entry.
    for _ in range(6):
        if "> BANK" in screen_lines(p):break
        press(p,"down")
    else:raise AssertionError("Bank missing from hub")
    hub_attrs=tuple(attributes(p,y) for y in range(18))
    press(p,"a")
    credits, debt = bank_rows(p)
    expect_color(p,3,1);expect_color(p,5,2);expect_color(p,6,3)
    # Validate actual pixels, not merely palette indices. Header band
    # and ordinary paper have visibly different blank backgrounds.
    image=p.screen.image
    assert image.getpixel((159,31))!=image.getpixel((159,39))
    image.save("build/smoke/bank-color.png")
    limit = int(screen_lines(p)[9])
    assert limit >= 500 and not debt
    before = snapshot(p)
    press(p, "up")
    rows = screen_lines(p)
    assert rows[3] == "BORROW CREDITS" and rows[8] == f"Maximum: {limit}", rows
    expect_color(p,3,1);expect_color(p,10,2);expect_color(p,12,2)
    initial=tilemap(p)
    press(p, "select")
    assert screen_lines(p)[10] == f"Amount: {limit}"
    maximum=tilemap(p)
    assert all(initial[y]==maximum[y] for y in range(18) if y!=10)
    press(p, "select")
    assert screen_lines(p)[10] == "Amount: 0"
    zero=tilemap(p)
    max_frames=measure(p,"select",maximum)
    zero_frames=measure(p,"select",zero)
    press(p,"right")
    large_step=tilemap(p)
    assert all(zero[y]==large_step[y] for y in range(18) if y!=12)
    press(p,"left")
    assert tilemap(p)==zero
    step_frames=measure(p,"right",large_step)
    expect_color(p,10,2);expect_color(p,12,2)
    print(f"Bank amount redraw: {max(max_frames,zero_frames)}f; step redraw: {step_frames}f",flush=True)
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
    expect_color(p,6,4);expect_color(p,12,3)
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
    expect_color(p,6,3)
    press(p, "right")
    assert "SHIP COVERAGE" in screen_lines(p)
    expect_color(p,3,1);expect_color(p,5,4);expect_color(p,6,4)
    p.screen.image.save("build/smoke/coverage-color.png")
    press(p,"b");press(p,"b")
    assert tuple(attributes(p,y) for y in range(18))==hub_attrs, "Bank attributes leaked into styled hub"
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
