#!/usr/bin/env python3
"""A/B bank ledger and amount editor, including exact cartridge commits."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import capture, planes, pixels
from emulator_latency_test import FPS

def check_page(p,label):
    rows=screen_lines(p)
    if label.startswith("hall"):
        assert rows[0].endswith(" Bank") and rows[16]=="B: Back Start: Save",rows
    elif label.startswith("edit"):
        assert rows[3] in ("BORROW CREDITS","REPAY DEBT") and rows[17]=="A: Confirm B: Cancel",rows
    elif label=="coverage":
        cash=int(rows[12].split(":")[1])
        assert rows[17]==("B: Back" if cash<2000 else "A: Install pod B: Back"),rows
        if cash<2000:assert rows[13]=="NOT ENOUGH CREDITS",rows
    elif label=="hub":assert rows[17] in HUB_FOOTERS,rows
    else:raise AssertionError(label)

def transition(p,key,label,expected):
    if expected is None:
        press(p,key,settle=24)
        check_page(p,label)
        return capture(p)
    p.button_press(key)
    try:
        for frame in range(1,61):
            p.tick(1)
            if frame==2:p.button_release(key)
            assert not p.memory[0xff4d]&0x80
            if planes(p)==expected[0] and pixels(p)==expected[1]:
                break
        else:raise AssertionError((label,key,screen_lines(p),"no exact frame"))
    finally:p.button_release(key)
    p.tick(24)
    check_page(p,label)
    assert capture(p)==expected,(label,"settled frame mismatch")
    return frame

def balances(p):
    rows=screen_lines(p)
    return int(rows[8].split(":")[1]),int(rows[9].split(":")[1])

def exercise(rom,initial,large,expected=None):
    with TemporaryDirectory(prefix="starport-bank-ledger-") as tmp:
        local=Path(tmp)/"bank.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            out=[]
            def step(key,label):
                want=None if expected is None else expected[len(out)][1]
                out.append((label,transition(p,key,label,want)))
            # Fresh hub selection is Market; four down presses choose Bank.
            for _ in range(4):press(p,"down",settle=12)
            step("a","hall-entry")
            cash,debt=balances(p)
            scene=p.screen.image.convert("RGB").crop((0,0,160,64)).tobytes()
            if large:
                assert (cash,debt)==(99999999,100001)
                assert screen_lines(p)[12]=="BUY/WARP BLOCKED"
                step("a","hall-refuse")
                assert balances(p)==(cash,debt)
                assert screen_lines(p)[17]=="Credit cap reached"
                step("select","hall-quick")
                assert balances(p)==(cash-500,debt-500)
                assert screen_lines(p)[12]=="Buy/warp max: 100k"
                # Repay exactly the remaining balance via existing editor.
                step("down","edit-entry")
                step("select","edit-max")
                assert screen_lines(p)[10]=="Amount: 99501"
                step("a","hall-commit")
                assert balances(p)==(cash-debt,0)
            else:
                assert debt==0 and int(screen_lines(p)[10].split(":")[1])>=500
                step("a","hall-quick")
                assert balances(p)==(cash+500,500)
                step("select","hall-quick")
                assert balances(p)==(cash,0)
                assert not screen_lines(p)[12]
                step("select","hall-refuse")
                assert screen_lines(p)[17]=="No debt to repay"
            assert p.screen.image.convert("RGB").crop((0,0,160,64)).tobytes()==scene
            step("up","edit-entry")
            step("select","edit-max")
            step("select","edit-zero")
            assert screen_lines(p)[10]=="Amount: 0"
            step("right","edit-step")
            step("left","edit-step")
            step("up","edit-change")
            step("down","edit-change")
            step("b","hall-cancel")
            assert p.screen.image.convert("RGB").crop((0,0,160,64)).tobytes()==scene
            step("right","coverage")
            if large:assert screen_lines(p)[14]=="Fees paid 4294967295"
            step("b","hall-return")
            assert cartridge(p)==before,"deferred or read-only path wrote SRAM"
            # An explicit save still commits exactly the actual account
            # state and returns to the hub. Compare all four banks.
            press(p,"start",settle=120)
            check_page(p,"hub")
            saved=cartridge(p)
            assert saved!=before and saved[8192:]==before[8192:]
            return out,saved
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast,slow=[],[]
    for fixture in ("--compact-stock","--bank-ledger-large"):
        large=fixture=="--bank-ledger-large"
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,raw=exercise(reference,initial,large)
        old,old_raw=exercise(reference,initial,large,expected)
        new,new_raw=exercise(candidate,initial,large,expected)
        assert raw==old_raw==new_raw,"committed cartridge bytes differ"
        assert len(old)==len(new)==len(expected)
        for (label,a),(old_label,b) in zip(new,old):
            assert label==old_label
            print(f"BANK_LEDGER {fixture} {label}: {a}f vs {b}f",flush=True)
            assert a<=b+1,(fixture,label,a,b)
            if label in ("hall-quick","hall-refuse") or label.startswith("edit"):
                fast.append(a);slow.append(b)
    print(f"BANK_LEDGER mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f ({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: exact full tiles, attributes, pixels, debt thresholds, max-width values, deferred and explicit saves; faster repeated bank actions")

if __name__=="__main__":main()
