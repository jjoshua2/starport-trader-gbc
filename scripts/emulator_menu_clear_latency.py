#!/usr/bin/env python3
"""A/B complete ordinary screen transitions, not just early text/footers."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, open_hub_option, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from emulator_latency_test import FPS
from emulator_clock_policy import assert_speed, assert_live_bank

# Full 32x32 background maps, including offscreen cells, plus native
# screen pixels. The candidate is not allowed to leak stale hidden tiles
# into a future page or accidentally retain obsolete color attributes.
def planes(p):
    return (bytes(p.memory[0,0x9800:0x9c00]),bytes(p.memory[1,0x9800:0x9c00]))

def pixels(p):
    return p.screen.image.convert("RGB").tobytes()

def capture(p):
    assert_speed(p)
    assert_live_bank(p)
    assert p.memory[0xff42]==p.memory[0xff43]==0
    assert not p.memory[0xff40]&0x28
    return planes(p),pixels(p)

def check_page(p,label):
    rows=screen_lines(p)
    if label.startswith("hub"):assert rows[17] in HUB_FOOTERS,rows
    elif label.startswith("market"):
        assert rows[0].startswith("MARKET  HOLD"), rows
        if rows[17]=="A: Quantity B: Back":
            assert not rows[16], rows
        else:
            assert rows[17]=="B: Back" and rows[16], rows
    elif label=="quantity":
        # Match the actual transaction type, including Select-to-dump.
        # Retain the exact graphical footer/verb and complete-state parity.
        verb=rows[3].split(": ",1)[0]
        assert verb in ("Buy","Sell","Dump"),rows
        assert rows[17]==f"A: {verb} B: Cancel",rows
    elif label=="navigator":assert rows[2]=="GALAXY MAP SEL: View",rows
    elif label=="technology":assert rows[2]=="TECH LEVEL SEL: View",rows
    elif label=="warp":
        assert rows[0].startswith("NAVIGATOR") and rows[3].startswith("Target: "),rows
        assert rows[16]=="SELECT: AVG PRICES",rows
        if rows[15]=="Voyage blocked":
            assert rows[13] in ("DEBT LIMIT: NO WARP","CANT PAY TRIP COSTS","TRAVEL UNAVAILABLE","WILD NEEDS BEAM"),rows
            assert rows[17]=="B: Back",rows
        else:
            action={"Confirm voyage?":"Warp","Use singularity?":"Jump","Leave Wild behind?":"Leave"}[rows[15]]
            assert rows[17]==f"A: {action} B: Back",rows
    elif label=="shipyard":assert "SHIPYARD" in rows[2],rows
    elif label=="service":assert rows[3]=="SERVICE SHIP",rows
    elif label=="bank":assert rows[0].endswith(" Bank") and rows[16]=="B: Back Start: Save",rows
    elif label=="coverage":assert rows[17]=="B: Back" and rows[13]=="NOT ENOUGH CREDITS",rows
    elif label=="report":assert rows[0]=="PORT REPORT",rows
    else:raise AssertionError(label)

def transition(p,key,label,expected=None):
    # The full redraw reference can take more than eight frames to enter
    # Service. Sample its resting pixels after the 32-frame quote pulse.
    # Time to first complete matching frame still starts at key-down.
    settle=64 if label=="service" else 40
    if expected is None:
        press(p,key,settle=settle)
        check_page(p,label)
        return capture(p)
    p.button_press(key)
    try:
        for frame in range(1,61):
            p.tick(1)
            if frame==2:p.button_release(key)
            assert_speed(p)
            if planes(p)==expected[0] and pixels(p)==expected[1]:
                break
        else:raise AssertionError((label,key,screen_lines(p),"no exact frame"))
    finally:p.button_release(key)
    p.tick(settle)
    check_page(p,label)
    assert capture(p)==expected,(label,"display changed after reaching expected state")
    return frame

def exercise(rom,initial,expected=None):
    with TemporaryDirectory(prefix="starport-menu-clear-") as tmp:
        local=Path(tmp)/"menu.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            check_page(p,"hub")
            before=cartridge(p)
            out=[]
            def step(key,label):
                want=None if expected is None else expected[len(out)][1]
                out.append((label,transition(p,key,label,want)))
            # Actual ordinary menus and back transitions. Select the
            # hub destination separately, so selection time is not
            # charged to the following complete-screen latency.
            step("a","market-buy")
            step("right","market-sell")
            step("left","market-buy")
            step("a","quantity")
            step("b","market-cancel")
            step("b","hub-market")
            press(p,"down",settle=40)
            step("right","navigator")
            step("select","technology")
            step("select","navigator")
            step("a","warp")
            step("b","navigator")
            step("b","hub-map")
            press(p,"down",settle=40)
            step("a","shipyard")
            step("b","hub-shipyard")
            press(p,"down",settle=40)
            step("a","service")
            step("b","hub-service")
            press(p,"down",settle=40)
            step("a","bank")
            step("right","coverage")
            step("b","bank")
            step("b","hub-bank")
            step("select","report")
            step("b","hub-report")
            assert cartridge(p)==before,"read-only menu transitions wrote SRAM"
            # Actual transaction as a separate final step. No idle
            # timeout before comparing the newly visible market.
            press(p,"left",settle=40)
            step("a","quantity")
            step("a","market-purchase")
            assert "HOLD 1/" in screen_lines(p)[0],screen_lines(p)
            assert cartridge(p)==before,"purchase unexpectedly committed before idle"
            return out
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    initial=subprocess.check_output([planner.resolve(),"--compact-stock"])
    expected=exercise(reference,initial)
    old=exercise(reference,initial,expected)
    new=exercise(candidate,initial,expected)
    assert len(old)==len(new)==len(expected)
    for (label,a),(b_label,b) in zip(new,old):
        assert label==b_label
        print(f"MENU_CLEAR {label}: {a}f vs {b}f",flush=True)
    a=[v for _,v in new];b=[v for _,v in old]
    print(f"MENU_CLEAR mean {statistics.mean(a):.2f}f vs {statistics.mean(b):.2f}f ({statistics.mean(a)/FPS*1000:.1f} vs {statistics.mean(b)/FPS*1000:.1f}ms)",flush=True)
    assert sum(a)<sum(b),(a,b)
    assert all(x<=y+1 for x,y in zip(a,b)),(a,b)
    print("PASS: exact full tile/attribute maps and native pixels, menu/transaction parity, normal speed and aggregate improvement")

if __name__=="__main__":main()
