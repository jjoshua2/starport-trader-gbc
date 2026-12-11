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

def check_projection(p,credits,debt,amount,repay):
    rows=screen_lines(p)
    expected=(credits-amount,debt-amount) if repay else (credits+amount,debt+amount)
    assert rows[4]=="CURRENT BALANCE" and rows[7]=="AFTER CONFIRM",rows
    for y,label,value in ((5,"Credits:",credits),(6,"Debt:",debt),
                          (8,"Credits:",expected[0]),(9,"Debt:",expected[1])):
        assert rows[y]==f"{label}{value:>{20-len(label)}}",(y,rows)
    expect_color(p,7,1)
    expect_color(p,9,5 if expected[1]>=75000 else 4 if expected[1] else 3)
    if expected[1]>100000:
        assert rows[13]=="BUY/WARP BLOCKED",rows
        expect_color(p,13,5)
    else:
        interest=max(1,expected[1]//10) if expected[1] else 0
        assert rows[13]==f"Int./warp:{interest:>10}",rows
        expect_color(p,13,4 if expected[1] else 2)
    return expected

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
    if detail:assert screen_lines(p)[1]=="",screen_lines(p)

def check_hall(p,world):
    p.tick(1,render=True)
    rows=screen_lines(p)
    check_bank_heading(p,world)
    for row,label in zip(rows[8:11],("Credits:","Debt:","Loan:")):
        assert row.startswith(label) and len(row)==18,row
        assert row==f"{label}{int(row[len(label):]):>{18-len(label)}}",row
    assert rows[11]=="Debt: 10% / warp"
    debt=int(rows[9][5:])
    assert rows[12]==("BUY/WARP BLOCKED" if debt>100000 else "Buy/warp max: 100k" if debt else ""),rows
    assert rows[13:17]==["UP:LOAN DN:REPAY","A:+500 SEL:-500","RIGHT: COVERAGE","B:BACK START:SAVE"],rows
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
    world=screen_lines(p)[1]
    hub_attrs=tuple(attributes(p,y) for y in range(18))
    p.button_press("a")
    for frames in range(1,13):
        p.tick(1,render=False)
        if frames==2:p.button_release("a")
        assert_speed(p)
        if screen_lines(p)[16]=="B:BACK START:SAVE" and attributes(p,16)[1:19]==bytes([2])*18:
            p.button_release("a");p.tick(2,render=True);break
    else:
        p.button_release("a");raise AssertionError(("Bank entry >12f",screen_lines(p)))
    print(f"Illustrated bank entry: {frames}f",flush=True)
    credits, debt = bank_rows(p)
    expect_hall_color(p,8,2);expect_hall_color(p,9,3)
    hall=check_hall(p,world)
    p.screen.image.save("build/smoke/bank-color.png")
    limit = int(screen_lines(p)[10].split(":")[1])
    assert limit >= 500 and not debt
    before = snapshot(p)
    press(p, "up")
    rows = screen_lines(p)
    assert rows[3] == "BORROW CREDITS" and rows[11] == f"Maximum: {limit}", rows
    check_bank_heading(p,world,True)
    expect_color(p,3,1);expect_color(p,10,2);expect_color(p,12,2)
    check_projection(p,credits,debt,min(500,limit),False)
    p.screen.image.save("build/smoke/bank-projected-loan.png")
    initial=tilemap(p)
    press(p, "select")
    assert screen_lines(p)[10] == f"Amount: {limit}"
    check_projection(p,credits,debt,limit,False)
    maximum=tilemap(p)
    assert all(initial[y]==maximum[y] for y in range(18) if y not in (8,9,10,13))
    press(p, "select")
    assert screen_lines(p)[10] == "Amount: 0"
    check_projection(p,credits,debt,0,False)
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
    assert check_hall(p,world)==hall
    press(p, "up")
    press(p, "down")  # 400
    press(p, "left")  # step 10
    press(p, "down")  # 390
    press(p, "left")  # step 1
    press(p, "down")  # 389
    assert screen_lines(p)[10] == "Amount: 389", screen_lines(p)
    expected=check_projection(p,credits,debt,389,False)
    press(p, "a")
    assert bank_rows(p) == expected == (credits + 389, 389)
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
    expected=check_projection(p,credits+389,389,123,True)
    p.screen.image.save("build/smoke/bank-projected-repayment.png")
    press(p, "a")
    assert bank_rows(p) == expected == (credits + 266, 266)
    press(p, "down")
    assert screen_lines(p)[10] == "Amount: 266"
    check_projection(p,credits+266,266,266,True)
    press(p, "a")
    assert bank_rows(p) == (credits, 0)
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
