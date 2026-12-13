#!/usr/bin/env python3
"""Use the real controller to exercise four independent MBC5 save banks."""
from binascii import crc_hqx
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_defeat_test import open_title_menu, assert_title_slot, title_state
from emulator_defeat_test import boot, press, screen_lines, open_hub_option, HUB_FOOTERS, save_and_exit_port
from inspect_sram import inspect_dump, compare_dumps, newest_copy

BANK=8192
CAREERS=4
NAMES=("COMMANDER","BOMMANDER","AOMMANDER","DOMMANDER")
SETTLE=1100
# Distinct per-player presets, including one custom safety/opt-in profile.
COMBAT_PROFILES=(
    ("Balanced","Medium",35,"ON","ON","OFF"),
    ("Aggressive","Fast",15,"OFF","OFF","OFF"),
    ("Cautious","Slow",50,"ON","ON","OFF"),
    ("Custom","Medium",25,"OFF","ON","ON"),
)

def open_combat_options(p):
    press(p,"select")
    press(p,"up")
    press(p,"select")
    assert "COMBAT OPTIONS" in screen_lines(p),screen_lines(p)

def assert_combat_options(p, profile):
    preset,speed,hull,shield,heavy,auto=profile
    rows=screen_lines(p)
    assert [x.lstrip(">") for x in rows[4:10]]==[
        f"Preset: {preset}",f"Speed: {speed}",f"Hull stop: {hull}%",
        f"Shield down: {shield}",f"Heavy hit: {heavy}",f"Auto combat: {auto}"
    ],rows

    # The twenty segments encode the very same threshold in all four slots.
    pos=0x9800+32*6+15
    assert bytes(p.memory[1,pos:pos+5])==bytes([12])*5
    assert list(p.memory[0,pos:pos+5])==[32+min(4,max(0,hull//5-4*i)) for i in range(5)]

def leave_combat_options(p):
    for _ in range(3):
        press(p,"b")
    assert screen_lines(p)[17] in HUB_FOOTERS,screen_lines(p)

def configure_combat(p, slot):
    open_combat_options(p)
    assert_combat_options(p,COMBAT_PROFILES[0])
    if slot==1:
        press(p,"right")
    elif slot==2:
        press(p,"left")
    elif slot==3:
        press(p,"down");press(p,"down");press(p,"left") # 35 -> 25
        press(p,"down");press(p,"a") # shield pause off
        press(p,"down");press(p,"down");press(p,"a") # opt in
    assert_combat_options(p,COMBAT_PROFILES[slot])
    leave_combat_options(p)

def verify_combat(p,slot):
    open_combat_options(p)
    assert_combat_options(p,COMBAT_PROFILES[slot])
    leave_combat_options(p)

def select_slot(p, current, target):
    modern=open_title_menu(p,settle=SETTLE)
    press(p,"up",settle=SETTLE)
    assert "SELECT CAREER SLOT" in screen_lines(p),screen_lines(p)
    forward=(target-current)%CAREERS
    direction="down" if forward<=CAREERS//2 else "up"
    for _ in range(min(forward,CAREERS-forward)):
        press(p,direction,settle=SETTLE)
    # Measure publication of the title text after the selected bank's
    # status/ranking read. Preserve the original total button/settle
    # frame count so the rest of this four-player test stays deterministic.
    p.button_press("a")
    footer=f"Active slot: {target+1}" if modern else f"UP:SLOTS {target+1} R:HELP"
    for frame in range(1,121):
        p.tick(1,render=False)
        if frame==2:p.button_release("a")
        rows=screen_lines(p)
        if frame>=2 and ((modern and rows[1]=="CAREER MENU" and rows[3]==footer) or (not modern and rows[12]=="START: NEW GAME" and rows[17]==footer)):
            print(f"TITLE_METADATA slot={target+1} frames={frame} status={rows[7 if modern else 13]}",flush=True)
            p.tick(SETTLE+2-frame)
            break
    else:
        p.button_release("a")
        raise AssertionError(("title metadata did not publish",rows))
    assert footer in screen_lines(p),screen_lines(p)

def verify_credits(p, credits):
    assert f"Credits: {credits}" in screen_lines(p),screen_lines(p)

def buy_one_good(p):
    # Initial credit limits permit only two 500-credit loans. Use a real
    # market purchase to give player four a distinct balance below 1000.
    open_hub_option(p,"MARKET")
    for _ in range(10):
        rows=screen_lines(p)
        row=next(line for line in rows[4:14] if line.startswith(">"))
        price,stock=row.split()[-2:]
        if price.isdigit() and stock.isdigit() and 0<int(price)<1000 and int(stock)>0:
            break
        press(p,"down",settle=SETTLE)
    else:
        raise AssertionError(f"No affordable stocked commodity: {rows}")
    press(p,"a",settle=SETTLE)
    rows=screen_lines(p)
    # The price row includes native icon tiles at the right edge.
    assert rows[5].split()[:2]==["Price:",price] and rows[10].startswith("Quantity: 1 /") and rows[11]==f"Total: {price}",rows
    press(p,"a",settle=SETTLE)
    press(p,"b",settle=SETTLE)
    return 1000-int(price)

def save_to_title(p):
    save_and_exit_port(p,settle=SETTLE)
    assert title_state(p)=="active",screen_lines(p)

def main(build_rom):
    with TemporaryDirectory(prefix="starport-slots-") as temp:
        rom=Path(temp)/"slots.gbc"
        shutil.copyfile(build_rom,rom)
        ram=rom.with_suffix(".gbc.ram")
        # Simulate arbitrary bytes in the previously reserved bank. They
        # must not look like a valid save; slots 1–3 retain the same format.
        ram.write_bytes(bytes(3*BANK)+bytes((i*17+3)%256 for i in range(BANK)))
        p=boot(rom)
        balances=[1000,1500,2000,0]
        for slot in range(CAREERS):
            if slot:select_slot(p,slot-1,slot)
            assert title_state(p)=="empty"
            open_title_menu(p)
            press(p,"select")
            press(p,"select")
            press(p,"select")
            for _ in range(slot if slot<3 else 1):press(p,"down" if slot<3 else "up")
            press(p,"a")
            assert NAMES[slot] in screen_lines(p),screen_lines(p)
            press(p,"a",settle=6000)
            verify_credits(p,1000)
            configure_combat(p,slot)
            open_hub_option(p,"MARKET")
            rows=screen_lines(p)
            assert rows[2].startswith("BUY") and rows[14].split("!")[0]=="Water",rows
            press(p,"down")
            press(p,"right")
            assert screen_lines(p)[14].split("!")[0]=="Furs" and screen_lines(p)[2].startswith("SELL")
            # Leave the selection changed for the next career, except slot
            # four whose existing buy helper expects the BUY tab.
            if slot==3:
                press(p,"left")
            press(p,"b")
            if slot in (1,2):
                open_hub_option(p,"BANK")
                for _ in range(slot):press(p,"a",settle=SETTLE)
                press(p,"b",settle=SETTLE)
            elif slot==3:
                balances[slot]=buy_one_good(p)
            verify_credits(p,balances[slot])
            save_to_title(p)
        p.stop()
        raw=ram.read_bytes()
        assert len(raw)==4*BANK,len(raw)
        for slot in range(CAREERS):
            base=slot*BANK
            assert raw[base:base+4]==b"STG1"
        p=boot(rom)
        assert_title_slot(p,3)
        press(p,"a",settle=SETTLE);verify_credits(p,balances[3]);verify_combat(p,3);save_to_title(p)
        select_slot(p,3,0)
        press(p,"up",settle=SETTLE)
        rows=screen_lines(p)
        assert all(name in rows for name in NAMES),rows
        assert rows[17]=="A: Select B: Back",rows
        # Up wraps from slot 1 to slot 4, and Down wraps back.
        press(p,"up",settle=SETTLE)
        assert "> SLOT 4: ACTIVE" in screen_lines(p),screen_lines(p)
        press(p,"down",settle=SETTLE)
        assert "> SLOT 1: ACTIVE" in screen_lines(p),screen_lines(p)
        press(p,"b",settle=SETTLE)
        for slot in range(CAREERS):
            if slot:select_slot(p,slot-1,slot)
            press(p,"a",settle=SETTLE)
            verify_credits(p,balances[slot])
            verify_combat(p,slot)
            save_to_title(p)
        p.stop()
        # Corrupt the newest record in the fourth bank. Both copies hold
        # the last balance; all three unrelated banks must remain intact.
        raw=bytearray(ram.read_bytes())
        base=3*BANK
        stride=14+int.from_bytes(raw[base+6:base+8],"little")
        schema=int.from_bytes(raw[base+4:base+6],"little")
        report=inspect_dump(raw,schema,stride)
        assert all(rec["status"]=="valid" for bank in report["banks"] for rec in bank["records"]),report
        assert report["selector"]["effective_career"]==4 and report["selector"]["valid"]
        assert newest_copy((0xffffffff,0))==2 and newest_copy((0,0xffffffff))==1 and newest_copy((3,3))==1
        other=base+stride
        assert raw[other:other+4]==b"STG1"
        newest=max((base,other),key=lambda x:int.from_bytes(raw[x+8:x+12],"little"))
        raw[newest+14+100]^=0x80
        report=inspect_dump(raw,schema,stride)
        bad=0 if newest==base else 1
        assert report["banks"][3]["records"][bad]["status"]=="crc-mismatch",report
        assert report["banks"][3]["newest_copy"]==2-bad,report
        ram.write_bytes(raw)
        p=boot(rom)
        assert_title_slot(p,3)
        press(p,"a",settle=SETTLE);verify_credits(p,balances[3])
        verify_combat(p,3)
        save_to_title(p)
        p.stop()
        repaired=ram.read_bytes()
        assert repaired[:3*BANK]==bytes(raw[:3*BANK]),"Fourth-bank rollback overwrote another player"
        assert compare_dumps(raw,repaired)["changed_careers"]==[4]
        assert all(rec["status"]=="valid" for bank in inspect_dump(repaired,schema,stride)["banks"] for rec in bank["records"])

        # Cancel replacement of slot 2, then replace only that slot.
        p=boot(rom)
        select_slot(p,3,1)
        press(p,"start",settle=SETTLE)
        assert "career in slot 2?" in screen_lines(p)
        press(p,"b",settle=SETTLE)
        press(p,"a",settle=SETTLE);verify_credits(p,1500)
        save_to_title(p)
        open_title_menu(p)
        press(p,"start",settle=SETTLE)
        press(p,"a",settle=6000);verify_credits(p,1000)
        verify_combat(p,1)
        open_hub_option(p,"CAREER")
        replacement_name=screen_lines(p)[4]
        assert replacement_name not in ("COMMANDER","BOMMANDER")
        press(p,"b")
        save_to_title(p)
        p.stop()
        final=ram.read_bytes()
        # Only explicit selection changes the shared selector marker, never slot 1's records.
        assert final[:BANK-1]==repaired[:BANK-1],"Replacement changed slot 1"
        assert final[2*BANK:]==repaired[2*BANK:],"Replacement changed slot 3 or 4"
        comparison=compare_dumps(repaired,final)
        assert comparison["changed_careers"]==[2] and comparison["global_metadata_changed"],comparison
        # Reboot and verify every balance, then retire slots 1 and 4. A
        # fourth-bank result must appear in the shared leaderboard exactly once.
        p=boot(rom)
        assert_title_slot(p,1)
        select_slot(p,1,0)
        for slot,credits in enumerate((1000,1000,2000,balances[3])):
            if slot:select_slot(p,slot-1,slot)
            press(p,"a",settle=SETTLE);verify_credits(p,credits)
            verify_combat(p,slot)
            save_to_title(p)
        for current,slot in ((3,0),(0,3)):
            select_slot(p,current,slot)
            press(p,"a",settle=SETTLE)
            open_hub_option(p,"CAREER")
            press(p,"a",settle=SETTLE)
            press(p,"a",settle=SETTLE)
            assert "CAREER COMPLETE" in screen_lines(p),screen_lines(p)
            press(p,"b",settle=SETTLE)
        open_title_menu(p)
        press(p,"down",settle=SETTLE)
        rows=screen_lines(p)
        assert "1. RETIRED" in rows and "2. RETIRED" in rows and "3. EMPTY" in rows,rows
        assert NAMES[0] in rows and NAMES[3] in rows,rows
        press(p,"b",settle=SETTLE)
        press(p,"down",settle=SETTLE)
        assert screen_lines(p)==rows
        p.stop()
        # Invalid selector falls back to slot 1 without touching records.
        raw=bytearray(ram.read_bytes());raw[BANK-1]=0xff;ram.write_bytes(raw)
        p=boot(rom)
        assert_title_slot(p,0)
        select_slot(p,0,1);p.stop()
        # CRC-valid but semantically invalid name: do not loop at CONTINUE,
        # erase the record or bypass the destructive-replacement prompt.
        raw=bytearray(ram.read_bytes());base=BANK
        stride=14+int.from_bytes(raw[base+6:base+8],"little")
        for offset in (base,base+stride):
            assert raw[offset:offset+4]==b"STG1"
            end=offset+stride
            pos=raw.find(replacement_name.encode("ascii")+b"\0",offset+14,end)
            if pos<0:pos=raw.find(b"BOMMANDER\0",offset+14,end)
            assert pos>=0,"Fixture commander name missing"
            raw[pos]=1
            raw[offset+12:offset+14]=crc_hqx(raw[offset+4:offset+12]+raw[offset+14:end],0xffff).to_bytes(2,"little")
        ram.write_bytes(raw)
        p=boot(rom)
        press(p,"a",settle=SETTLE)
        assert title_state(p)=="unreadable",screen_lines(p)
        open_title_menu(p)
        press(p,"start",settle=SETTLE)
        assert "career in slot 2?" in screen_lines(p),screen_lines(p)
        press(p,"b",settle=SETTLE);p.stop()
        assert ram.read_bytes()==bytes(raw),"Unreadable save was modified without confirmation"
    print("PASS: four independent MBC5 careers, remembered selection, per-career combat options, cold boot, rollback, isolated replacement, unreadable save and shared rankings")

if __name__=="__main__":
    main(Path(sys.argv[1]))
