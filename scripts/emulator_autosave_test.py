#!/usr/bin/env python3
"""Controller regressions for coalesced port saves and voyage checkpoints."""
from pathlib import Path
from tempfile import TemporaryDirectory
from binascii import crc_hqx
import shutil
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, open_hub_option, HUB_FOOTERS, title_state, open_title_menu, encounter_confirmation

BANK=8192

def raw(p, bank=0):
    return bytes(p.memory[bank,0xA000:0xBFFF])+bytes([p.memory[bank,0xBFFF]])

def sequence(data):
    assert data[:4]==b"STG1",data[:14]
    stride=14+int.from_bytes(data[6:8],"little")
    seq=[]
    for base in (0,stride):
        h=data[base:base+14]
        if h[:4]==b"STG1":
            assert crc_hqx(h[4:12]+data[base+14:base+stride],0xffff)==int.from_bytes(h[12:14],"little")
            seq.append(int.from_bytes(h[8:12],"little"))
    return max(seq)

def buy_available(p):
    # Galaxy seeds need not reproduce old maps. Test real purchases rather
    # than assuming the starting market has four units of Water.
    before=screen_lines(p)
    assert before[2].startswith("BUY"),before
    credits=int(before[2].split(":")[-1])
    selected=next(i for i in range(4,14) if before[i].startswith(">"))
    offers=[]
    for i in range(4,14):
        price,stock=before[i].split()[-2:]
        if price.isdecimal() and stock.isdecimal() and int(stock)>0 and 0<int(price)<=credits:
            offers.append((int(price),i,int(stock)))
    assert offers,("No affordable cargo at starting port",before)
    price,row,stock=min(offers)
    down=(row-selected)%10
    up=(selected-row)%10
    for _ in range(min(down,up)):
        press(p,"down" if down<=up else "up",settle=12)
    before=screen_lines(p)
    assert before[row].startswith(">") and tuple(map(int,before[row].split()[-2:]))==(price,stock),before
    press(p,"a",settle=30)
    dialog=screen_lines(p)
    assert dialog[3].startswith("Buy: ") and int(dialog[5].split()[1])==price,dialog
    press(p,"a",settle=30)
    rows=screen_lines(p)
    assert int(rows[2].split(":")[-1])==credits-price,rows
    assert int(rows[row].split()[-1])==stock-1,rows
    return credits-price

def start_fresh(p):
    press(p,"start",settle=6000)
    if "FLIGHT SCHOOL 1/6" in screen_lines(p):
        press(p,"b")
        assert "NEW COMMANDER" in screen_lines(p)
        press(p,"a",settle=6000)

def check_port(rom):
    p=boot(rom)
    start_fresh(p)
    initial=raw(p)
    other=[raw(p,i) for i in range(1,4)]
    p.tick(400,render=False)
    assert raw(p)==initial,"Clean idle rewrote SRAM"
    open_hub_option(p,"MARKET")
    assert raw(p)==initial,"Read-only navigation saved"
    buy_available(p)
    credits=buy_available(p)
    assert raw(p)==initial,"Ordinary purchases committed immediately"
    p.tick(150,render=False)
    assert raw(p)==initial,"Idle save fired early"
    p.button_press("down")
    p.tick(180,render=False)
    assert raw(p)==initial,"Held input permitted idle save"
    p.button_release("down")
    p.tick(240,render=False)
    assert raw(p)==initial,"Inactivity timer did not reset after held key"
    p.tick(120,render=False)
    committed=raw(p)
    assert sequence(committed)==sequence(initial)+1,"Purchases weren't coalesced into one commit"
    p.tick(600,render=False)
    assert raw(p)==committed,"Clean idle repeatedly saved"
    assert [raw(p,i) for i in range(1,4)]==other,"Another player's SRAM changed"
    p.stop()
    p=boot(rom)
    press(p,"a",settle=80)
    assert f"Credits: {credits}" in screen_lines(p),screen_lines(p)
    open_hub_option(p,"MARKET")
    credits=buy_available(p)
    assert raw(p)==committed
    press(p,"start",settle=80)
    manual=raw(p)
    assert sequence(manual)==sequence(committed)+1
    p.tick(400,render=False)
    assert raw(p)==manual,"Manual save didn't clear pending timer"
    open_hub_option(p,"MARKET")
    credits=buy_available(p)
    press(p,"b",settle=20)
    assert raw(p)==manual
    # A hold below threshold neither exits nor saves until release.
    p.button_press("start")
    p.tick(110,render=False)
    assert screen_lines(p)[17] in HUB_FOOTERS
    assert raw(p)==manual,"A long tap committed before release"
    p.button_release("start")
    p.tick(30)
    tap_saved=raw(p)
    assert sequence(tap_saved)==sequence(manual)+1
    assert screen_lines(p)[17] in HUB_FOOTERS
    # Cancel a chord without saving, opening the map, or exiting.
    p.button_press("start");p.tick(30,render=False)
    p.button_press("b");p.tick(150,render=False)
    p.button_release("b");p.tick(20,render=False)
    p.button_release("start");p.tick(20,render=False)
    assert screen_lines(p)[17] in HUB_FOOTERS
    assert raw(p)==tap_saved
    open_hub_option(p,"MARKET")
    credits=buy_available(p)
    press(p,"b",settle=20)
    assert raw(p)==tap_saved
    # Long hold commits dirty state exactly once, then locks all inputs
    # until released, even if START is held well into the title.
    p.button_press("start")
    p.tick(110,render=False)
    assert raw(p)==tap_saved and screen_lines(p)[17] in HUB_FOOTERS
    p.tick(100)
    assert title_state(p)=="active",screen_lines(p)
    final=raw(p)
    assert sequence(final)==sequence(tap_saved)+1
    p.button_press("a");p.tick(60)
    assert title_state(p)=="active" and raw(p)==final
    p.button_release("start");p.tick(40)
    assert title_state(p)=="active" and raw(p)==final
    p.button_release("a");p.tick(10)
    assert [raw(p,i) for i in range(1,4)]==other,"Another player's SRAM changed"
    press(p,"a",settle=100)
    assert f"Credits: {credits}" in screen_lines(p),screen_lines(p)
    assert raw(p)==final,"Continuing unexpectedly saved again"
    p.stop()
    p=boot(rom)
    press(p,"a",settle=100)
    assert f"Credits: {credits}" in screen_lines(p),screen_lines(p)
    p.stop(save=False)

def fixture(rom,planner,name):
    rom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([planner.resolve(),name]))
    p=boot(rom)
    press(p,"a",settle=80)
    return p

def check_landed_exit(rom,planner):
    p=fixture(rom,planner,"--autosave-quiet-voyage")
    try:
        # Both map scales: a tap toggles scale, a hold does not change
        # the chart or commit until the two-second threshold.
        def local_title():
            row=bytes(p.memory[0,0x9800:0x9814])
            def ch(t):
                if 191<=t<217:return chr(65+t-191)
                if 96<=t<191:return chr(32+t-96)
                return chr(t+32)
            return "".join(ch(t) for t in row).strip().startswith("NAV / LOCAL")
        def open_local():
            press(p,"b")
            assert local_title(),screen_lines(p)
        def open_galaxy():
            press(p,"right")
            assert screen_lines(p)[2]=="GALAXY MAP SEL: View"
        def open_warp():
            open_galaxy()
            press(p,"a")
            assert screen_lines(p)[3].startswith("Target:")
        def open_report():
            press(p,"select")
            assert "PORT REPORT" in screen_lines(p)
        def open_help():
            open_report()
            press(p,"up");press(p,"select")
            assert "COMBAT OPTIONS" in screen_lines(p),screen_lines(p)
        other=[raw(p,i) for i in range(1,4)]
        home=screen_lines(p)[1]
        balance=next(row for row in screen_lines(p) if row.startswith("Credits: "))
        open_galaxy()
        before=raw(p)
        p.button_press("start");p.tick(30)
        assert screen_lines(p)[2]=="GALAXY MAP SEL: View"
        assert raw(p)==before
        p.button_release("start");p.tick(80)
        assert local_title() and raw(p)==before
        press(p,"start",settle=80)
        assert screen_lines(p)[2]=="GALAXY MAP SEL: View" and raw(p)==before
        press(p,"b")
        for label,opener in (
            ("local map",open_local),("galaxy map",open_galaxy),
            ("warp confirmation",open_warp),("market",lambda:open_hub_option(p,"MARKET")),
            ("port report",open_report),("service",lambda:open_hub_option(p,"SERVICE SHIP")),
            ("bank",lambda:open_hub_option(p,"BANK")),("career",lambda:open_hub_option(p,"CAREER")),
            ("live-career help",open_help)):
            before=raw(p)
            opener()
            screen=screen_lines(p)
            p.button_press("start");p.tick(110)
            assert screen_lines(p)==screen,(label,"short hold changed page")
            assert raw(p)==before,(label,"early save")
            p.tick(100)
            assert title_state(p)=="active",(label,screen_lines(p))
            committed=raw(p)
            assert sequence(committed)==sequence(before)+1,(label,"not exactly one save")
            # Title has its own animated freighter sprites. Local chart
            # uses OBJ 0 / tile 255; title replaces OBJ 0 with its ship.
            assert p.memory[0xfe02]!=255,(label,"chart cursor leaked into title")
            assert [raw(p,i) for i in range(1,4)]==other
            p.button_release("start");p.tick(30)
            press(p,"a",settle=100)
            rows=screen_lines(p)
            assert rows[1]==home and balance in rows,(label,rows)
            assert rows[17] in HUB_FOOTERS
            assert raw(p)==committed,(label,"resume changed save")
        # No transaction just because an amount has been proposed. Choose
        # an actually available good instead of assuming Water is stocked.
        open_hub_option(p,"MARKET")
        rows=screen_lines(p)
        for row in range(4,14):
            price,stock=rows[row].split()[-2:]
            if price.isdecimal() and stock.isdecimal() and int(stock)>0 and 0<int(price)<=int(balance.split()[-1]):break
        else:raise AssertionError(("No available goods",rows))
        current=next(i for i in range(4,14) if rows[i].startswith(">"))
        for _ in range((row-current)%10):press(p,"down",settle=12)
        press(p,"a")
        assert screen_lines(p)[3].startswith("Buy:")
        before=raw(p)
        p.button_press("start");p.tick(210)
        assert title_state(p)=="active"
        committed=raw(p)
        assert sequence(committed)==sequence(before)+1
        p.button_release("start");p.tick(30)
        press(p,"a",settle=100)
        assert balance in screen_lines(p),"Save and exit bought proposed cargo"
    finally:p.stop(save=False)
    print("PASS: landed save/exit from both charts, warp confirmation, services, help and unconfirmed trade")

def check_arrival(rom,planner):
    p=fixture(rom,planner,"--autosave-quiet-voyage")
    before=raw(p)
    open_hub_option(p,"GALAXY MAP")
    press(p,"a",settle=40)
    target=next(row.removeprefix("Target: ") for row in screen_lines(p) if row.startswith("Target: "))
    press(p,"a",settle=180)
    rows=screen_lines(p)
    assert rows[1]==target and rows[17] in HUB_FOOTERS,rows
    assert sequence(raw(p))==sequence(before)+1,"Landing didn't save immediately"
    landed=raw(p)
    p.stop()
    p=boot(rom)
    press(p,"a",settle=80)
    rows=screen_lines(p)
    assert rows[1]==target and (rows[4]=="Day 1" or rows[4].startswith("Day 1 Fuel ")),rows
    assert rows[17] in HUB_FOOTERS,rows
    assert raw(p)==landed,"Resume changed the immediately committed landing checkpoint"
    p.stop(save=False)

def check_battle(rom,planner):
    p=fixture(rom,planner,"--autosave-battle")
    before=raw(p)
    assert "Battle round: 0" in screen_lines(p),screen_lines(p)
    press(p,"select",settle=40)
    if encounter_confirmation(p, "Attack"):
        press(p,"a",settle=40)
    rows=screen_lines(p)
    assert "Battle round: 1" in rows,rows
    hulls=[rows[i] for i in (14,1,2)] if "A: Stop B: Stop" in rows and rows[0].startswith("AUTO ") else rows[7:10]
    assert raw(p)==before,"Ordinary round should stay in WRAM"
    p.tick(600,render=False)
    assert raw(p)==before,"Idle combat rewrote SRAM"
    other=[raw(p,i) for i in range(1,4)]
    # Power-off during a voyage intentionally resumes its last checkpoint.
    p.stop()
    p=boot(rom)
    press(p,"a",settle=100)
    assert "Battle round: 0" in screen_lines(p),screen_lines(p)
    assert raw(p)==before
    # Repeating the same round from the checkpoint has the same RNG result.
    press(p,"select",settle=40)
    if encounter_confirmation(p, "Attack"):
        press(p,"a",settle=40)
    rows=screen_lines(p)
    assert ([rows[i] for i in (14,1,2)] if rows[0].startswith("AUTO ") else rows[7:10])==hulls,rows
    assert raw(p)==before
    p.button_press("start");p.tick(210)
    assert "Battle round: 1" in screen_lines(p),screen_lines(p)
    p.button_release("start");p.tick(30)
    committed=raw(p)
    assert sequence(committed)==sequence(before)+1
    p.stop()
    p=boot(rom)
    press(p,"a",settle=100)
    assert screen_lines(p)[7:10]==hulls,screen_lines(p)
    assert raw(p)==committed and [raw(p,i) for i in range(1,4)]==other
    p.stop(save=False)

def check_failed_save(rom,verify):
    """Drop just the new commit marker, then retry through real controls."""
    from emulator_interrupted_save import newest, stride
    from emulator_defeat_test import read_console_span
    p=boot(rom)
    try:
        start_fresh(p)
        initial=raw(p)
        other=[raw(p,i) for i in range(1,4)]
        size=stride(initial)
        index,seq=newest(initial,size)
        good=slice(index*size,(index+1)*size)
        attempts=[]
        def drop_marker(_):
            attempts.append(1)
            p.memory[0,0xA000+(1-index)*size]=0
        def warning():
            assert read_console_span(p,16).strip()=="SAVE FAILED",screen_lines(p)
            assert read_console_span(p,17).strip()=="A: Retry   B: Back",screen_lines(p)
            assert raw(p)[good]==initial[good] and newest(raw(p),size)==(index,seq)
            assert [raw(p,i) for i in range(1,4)]==other
        p.hook_register(*verify,drop_marker,None)
        open_hub_option(p,"MARKET")
        credits=buy_available(p)
        press(p,"b",settle=40)
        p.tick(500)
        warning()
        press(p,"b")
        assert screen_lines(p)[17] in HUB_FOOTERS and f"Credits: {credits}" in screen_lines(p)
        p.button_press("start")
        p.tick(180)
        p.button_release("start")
        p.tick(60)
        warning()
        assert len(attempts)==2
        p.hook_deregister(*verify)
        press(p,"a",settle=1200)
        assert title_state(p)=="active" and newest(raw(p),size)==(1-index,seq+1)
        assert raw(p)[good]==initial[good] and [raw(p,i) for i in range(1,4)]==other
        p.stop()
        p=boot(rom)
        press(p,"a",settle=1200)
        assert f"Credits: {credits}" in screen_lines(p)
        # Explicitly discard a failed retirement, then Continue without
        # rebooting. It must never look like a completed saved career, and
        # its provisional ranking must not leak into the second attempt.
        initial=raw(p)
        index,seq=newest(initial,size)
        good=slice(index*size,(index+1)*size)
        open_hub_option(p,"CAREER")
        press(p,"a")
        p.hook_register(*verify,drop_marker,None)
        press(p,"a",settle=1200)
        assert "RESULT NOT SAVED" in screen_lines(p),screen_lines(p)
        assert "CAREER COMPLETE" not in screen_lines(p),screen_lines(p)
        assert raw(p)[good]==initial[good] and newest(raw(p),size)==(index,seq)
        assert [raw(p,i) for i in range(1,4)]==other
        p.hook_deregister(*verify)
        press(p,"b",settle=1200)
        assert "DISCARD RESULT?" in screen_lines(p),screen_lines(p)
        press(p,"a")
        assert title_state(p)=="active",screen_lines(p)
        press(p,"a",settle=1200)
        open_hub_option(p,"CAREER")
        press(p,"a")
        press(p,"a",settle=1200)
        press(p,"a",settle=1200)
        rows=screen_lines(p)
        assert "1. RETIRED" in rows and "2. EMPTY" in rows,rows
    finally:
        p.stop(save=False)
    print("PASS: failed idle and save-and-exit writes, cancel, retry, cold resume and slot isolation")


def main(build,planner,failure_only=False):
    with TemporaryDirectory(prefix="starport-idle-save-") as tmp:
        rom=Path(tmp)/"port.gbc"
        shutil.copyfile(build,rom)
        sidecar=build.with_suffix(".noi")
        assert not failure_only or sidecar.exists(),"Fault regression requires the matching .noi symbols"
        if sidecar.exists():
            from profile_startup import symbols
            fault=Path(tmp)/"fault.gbc"
            shutil.copyfile(build,fault)
            check_failed_save(fault,symbols(sidecar)["st_save_verify"])
        if failure_only:return
        check_port(rom)
        check_landed_exit(rom,planner)
        check_arrival(rom,planner)
        check_battle(rom,planner)
    print("PASS: coalesced idle save, held-input reset, clean idle, four-bank isolation, manual/exit flush, immediate landing, RAM-only combat, explicit mid-battle save and checkpoint reboot")

if __name__=="__main__":
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom",type=Path)
    parser.add_argument("planner",type=Path)
    parser.add_argument("--failure-only",action="store_true",
                        help="run only real write-failure controls (either production codec)")
    args=parser.parse_args()
    main(args.rom,args.planner,args.failure_only)
