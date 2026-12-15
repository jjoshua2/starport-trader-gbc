#!/usr/bin/env python3
"""Actual GBC input for direct hub shortcuts and exact loan/repay amounts."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_clock_policy import assert_speed
from emulator_encounter_actions import boot, press, screen_lines, open_hub_option

def bank_rows(p):
    rows = screen_lines(p)
    return int(rows[8].split(":")[1]), int(rows[9].split(":")[1])

def forecast(p, cash, debt, amount, repay=False):
    rows=screen_lines(p)
    assert rows[5:8]==[f"Credits: {cash}",f"Debt: {debt}","Interest: 10%/warp"],rows
    assert rows[10]==f"Amount: {amount}",rows
    assert rows[11]==("NO CHANGE" if not amount else "AFTER PAYMENT" if repay else "AFTER LOAN"),rows
    delta=-amount if repay else amount
    assert rows[12:14]==[f"Credits: {cash+delta}",f"Debt: {debt+delta}"],rows
    expect_color(p,13,5 if debt+delta>=75000 else 4 if debt+delta else 3)
    return cash+delta,debt+delta


def check_vault(p):
    # At native resolution only the bullion in the strip may move.
    still=p.screen.image.convert("RGB").tobytes()
    positions=set()
    for _ in range(270):
        p.tick(1,render=True)
        if p.memory[0xff40]&2:
            positions.add((p.memory[0xfe00],p.memory[0xfe01]))
            assert all(not p.memory[0xfe00+4*i] for i in range(1,40))
        image=p.screen.image.convert("RGB").tobytes()
        assert image[:8*480]==still[:8*480] and image[24*480:]==still[24*480:]
    assert positions=={(30,24),(30,140)},positions


def snapshot(p):
    return bytes(p.memory[0, 0xA000:0xBFFF]) + bytes([p.memory[0, 0xBFFF]])

def attributes(p,row):
    return bytes(p.memory[1,0x9800+32*row:0x9800+32*row+20])

def expect_color(p,row,palette):
    assert attributes(p,row)==bytes([palette])*20,(row,palette,attributes(p,row))

def expect_hall_color(p,row,palette):
    assert attributes(p,row)==bytes([15])+bytes([palette])*18+bytes([47]),(row,palette,attributes(p,row))

def check_bank_heading(p,world,detail=False):
    # Compare actual font tiles, not a loose substring that could conceal
    # a duplicate world label, clipped name, or overlap with the badge.
    expected=bytes(ord(c)-32 for c in world+" Bank")
    assert len(expected)<=17
    tiles=bytes(p.memory[0,0x9800:0x9814])
    assert tiles[:17]==expected.ljust(17,b"\0"),(world,screen_lines(p))
    assert tiles[17:]==(bytes([0,1,2]) if detail else bytes(3))
    assert attributes(p,0)==bytes([1])*17+bytes([14 if detail else 1])*3
    if detail:
        for y in (1,2):
            assert set(attributes(p,y))=={10,12}
            assert all(10<=v<96 for v in p.memory[0,0x9800+y*32:0x9814+y*32])
        assert len(p.screen.image.crop((0,8,160,24)).getcolors())>=6

def check_hall(p,world):
    # Compare the entire resting background after the transient overlay.
    for _ in range(25):
        p.tick(1,render=True)
        if not p.memory[0xff40]&2:break
    else:raise AssertionError("Bank detail never settled")
    p.tick(1,render=True)
    rows=screen_lines(p)
    check_bank_heading(p,world)
    for row,label in zip(rows[8:11],("Credits:","Debt:","Loan:")):
        assert row.startswith(label) and len(row)==18,row
        assert row==f"{label}{int(row[len(label):]):>{18-len(label)}}",row
    assert rows[11]=="Debt: 10% / warp"
    debt=int(rows[9][5:])
    assert rows[12]==("BUY/WARP BLOCKED" if debt>100000 else "Buy/warp max: 100k" if debt else ""),rows
    assert rows[13:17]==["Up: Loan Dn: Repay","A: +500 SEL: -500","Right: Coverage","B: Back Start: Save"],rows
    image=p.screen.image.convert("RGB")
    scene=image.crop((0,8,160,64))
    assert len(scene.getcolors())>=6
    assert len({scene.crop((x,y,x+8,y+8)).tobytes() for x in range(0,160,8)
                for y in range(0,56,8)})>=25
    assert all(attributes(p,y)==bytes([15])*6+bytes([14])*8+bytes([15])*6 for y in range(1,8))
    for y in range(8,18):
        assert attributes(p,y)[0]==15 and attributes(p,y)[19]==47
        assert p.memory[0,0x9800+32*y]==p.memory[0,0x9800+32*y+19]==0
    return scene.tobytes()

def tilemap(p):
    return tuple(bytes(p.memory[0x9800+32*y:0x9800+32*y+20]) for y in range(18))

def measure(p, key, target, budget=6):
    p.button_press(key)
    for frame in range(1,budget+1):
        p.tick(1,render=False)
        if frame==2:p.button_release(key)
        assert_speed(p)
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
    assert rows[2] == "GALAXY MAP SEL: View", rows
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
    world=screen_lines(p)[1]
    hub_attrs=tuple(attributes(p,y) for y in range(18))
    p.button_press("a")
    for frames in range(1,13):
        p.tick(1,render=False)
        if frames==2:p.button_release("a")
        assert_speed(p)
        if screen_lines(p)[16]=="B: Back Start: Save" and attributes(p,16)[1:19]==bytes([2])*18:
            p.button_release("a");p.tick(2,render=True);break
    else:
        p.button_release("a");raise AssertionError(("Bank entry >12f",screen_lines(p)))
    print(f"Illustrated bank entry: {frames}f",flush=True)
    credits, debt = bank_rows(p)
    expect_hall_color(p,8,2);expect_hall_color(p,9,3)
    hall=check_hall(p,world)
    overlays=set()
    for _ in range(135):
        p.tick(2,render=True)
        if p.memory[0xff40]&2:
            overlays.add((p.memory[0xfe00],p.memory[0xfe01],p.memory[0xfe02]))
            assert all(not p.memory[0xfe00+4*i] for i in range(2,40))
    assert overlays=={(34,25,i) for i in range(3)}|{(44,83,4)},overlays
    assert check_hall(p,world)==hall
    p.screen.image.save("build/smoke/bank-color.png")
    limit = int(screen_lines(p)[10].split(":")[1])
    assert limit >= 500 and not debt
    before = snapshot(p)
    press(p, "up")
    rows = screen_lines(p)
    assert rows[3] == "BORROW CREDITS" and rows[8] == f"Maximum: {limit}", rows
    check_bank_heading(p,world,True)
    expect_color(p,3,1);expect_color(p,10,2);expect_color(p,12,2)
    forecast(p,credits,debt,500)
    check_vault(p)
    initial=tilemap(p)
    press(p, "select")
    assert screen_lines(p)[10] == f"Amount: {limit}"
    forecast(p,credits,debt,limit)
    maximum=tilemap(p)
    assert all(initial[y]==maximum[y] for y in range(18) if y not in (10,12,13))
    press(p, "select")
    assert screen_lines(p)[10] == "Amount: 0"
    forecast(p,credits,debt,0)
    zero=tilemap(p)
    max_frames=measure(p,"select",maximum)
    zero_frames=measure(p,"select",zero)
    press(p,"right")
    large_step=tilemap(p)
    assert all(zero[y]==large_step[y] for y in range(18) if y!=9)
    press(p,"left")
    assert tilemap(p)==zero
    step_frames=measure(p,"right",large_step)
    expect_color(p,10,2);expect_color(p,12,2)
    print(f"Bank amount redraw: {max(max_frames,zero_frames)}f; step redraw: {step_frames}f",flush=True)
    press(p, "b")
    assert bank_rows(p) == (credits, debt) and snapshot(p) == before
    assert check_hall(p,world)==hall
    press(p, "up")
    press(p, "down")  # 400
    press(p, "left")  # step 10
    press(p, "down")  # 390
    press(p, "left")  # step 1
    press(p, "down")  # 389
    assert screen_lines(p)[10] == "Amount: 389", screen_lines(p)
    projected=forecast(p,credits,debt,389)
    press(p, "a")
    assert bank_rows(p) == projected == (credits + 389, 389)
    expect_hall_color(p,9,4);expect_hall_color(p,17,3)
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
    projected=forecast(p,credits+389,389,123,True)
    press(p, "a")
    assert bank_rows(p) == projected == (credits + 266, 266)
    press(p, "down")
    assert screen_lines(p)[10] == "Amount: 266"
    projected=forecast(p,credits+266,266,266,True)
    press(p, "a")
    assert bank_rows(p) == projected == (credits, 0)
    # Retain legacy quick steps and coverage.
    press(p, "a")
    assert bank_rows(p) == (credits + 500, 500)
    press(p, "select")
    assert bank_rows(p) == (credits, 0)
    expect_hall_color(p,9,3)
    assert check_hall(p,world)==hall
    press(p, "right")
    assert "SHIP COVERAGE" in screen_lines(p)
    check_bank_heading(p,world,True)
    expect_color(p,3,1);expect_color(p,5,4);expect_color(p,6,4)
    p.screen.image.save("build/smoke/coverage-color.png")
    press(p,"b");assert check_hall(p,world)==hall;press(p,"b")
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
