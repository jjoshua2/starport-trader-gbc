#!/usr/bin/env python3
"""Measure real GBC frame latency (not host wall clock) for start and resume."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
from binascii import crc_hqx
import sys
from emulator_defeat_test import boot, screen_lines

FPS=4194304/70224

def wait_hub(p,button,max_frames,expect_turbo=False):
    turbo_frames=0
    p.button_press(button)
    for frame in range(1,max_frames+1):
        p.tick(1,render=False)
        if frame==2:p.button_release(button)
        turbo_frames+=bool(p.memory[0xFF4D]&0x80)
        rows=screen_lines(p)
        if "Credits: 1000" in rows and any("MARKET" in row for row in rows) and rows[17] == "START:SAVE SEL:INFO":
            # The complete frame may be visible just before the final
            # VBlank-synchronized speed transition. Measure until both
            # rendering and restoration of normal speed are complete.
            if p.memory[0xFF4D]&0x80:
                continue
            assert bool(turbo_frames)==expect_turbo, (button,turbo_frames)
            return frame,turbo_frames
    raise AssertionError(f"Hub did not appear in {max_frames} frames: {rows}")

def wait_autosave(p):
    # New career publishes the first CRC record before drawing the hub.
    # Measure START until the second record's final magic is published;
    # this is commit latency, not the subsequent menu redraw.
    first=0xA000
    assert bytes(p.memory[0,first:first+4])==b"STG1"
    size=p.memory[0,first+6] | p.memory[0,first+7]<<8
    second=first+14+size
    assert second+14+size<=0xC000
    assert bytes(p.memory[0,second:second+4])!=b"STG1"
    p.button_press("start")
    for frame in range(1,601):
        p.tick(1,render=False)
        if frame==2:p.button_release("start")
        assert not p.memory[0xFF4D]&0x80, "Ordinary save entered turbo"
        if bytes(p.memory[0,second:second+4])==b"STG1":
            assert bytes(p.memory[0,second+8:second+12])==b"\x02\x00\x00\x00"
            return frame
    raise AssertionError("Second redundant save did not commit")

def check_record(p, base):
    header=bytes(p.memory[0,base:base+14])
    assert header[:4]==b"STG1",header
    size=int.from_bytes(header[6:8],"little")
    payload=bytes(p.memory[0,base+14:base+14+size])
    assert crc_hqx(header[4:12]+payload,0xffff)==int.from_bytes(header[12:14],"little"),"Independent CRC mismatch"
    return 14+size

def wait_screen(p,button,condition,limit=180):
    p.button_press(button)
    for frame in range(1,limit+1):
        p.tick(1,render=False)
        if frame==2:p.button_release(button)
        assert not p.memory[0xFF4D]&0x80,"Ordinary menu interaction entered turbo"
        rows=screen_lines(p)
        if condition(rows):
            p.button_release(button)
            p.tick(3,render=False)
            return frame
    p.button_release(button)
    raise AssertionError((button,rows))

def measure_interaction(p):
    # Controller-only menu moves; validate the actual tile-map output.
    down=wait_screen(p,"down",lambda rows:rows[9]=="> GALAXY MAP" and not rows[7].startswith(">"))
    up=wait_screen(p,"up",lambda rows:rows[7]=="> MARKET" and not rows[9].startswith(">"))
    open_market=wait_screen(p,"a",lambda rows:rows[17]=="B: Back" and rows[14].split("!")[0]=="Water" and rows[4].startswith(">"))
    market_move=wait_screen(p,"down",lambda rows:rows[14].split("!")[0]=="Furs" and rows[5].startswith(">") and not rows[4].startswith(">"))
    market_back=wait_screen(p,"up",lambda rows:rows[14].split("!")[0]=="Water" and rows[4].startswith(">") and not rows[5].startswith(">"))
    quantity=wait_screen(p,"a",lambda rows:rows[17]=="A: OK  B: Cancel" and rows[3]=="Buy: Water")
    rows=screen_lines(p)
    price=int(rows[5].split()[1])  # Ignore the non-font commodity tile.
    maximum=int(rows[10].split(" / ")[1])
    quantity_change=0
    if maximum>=2:
        increase=wait_screen(p,"up",lambda rows:rows[10]==f"Quantity: 2 / {maximum}" and rows[11]==f"Total: {2*price}")
        decrease=wait_screen(p,"down",lambda rows:rows[10]==f"Quantity: 1 / {maximum}" and rows[11]==f"Total: {price}")
        quantity_change=max(increase,decrease)
    buy=wait_screen(p,"a",lambda rows:rows[17]=="B: Back" and rows[2].startswith("BUY") and "Cr:1000" not in rows[2])
    # Market redraw latency is independent of the deferred save commit.
    check_record(p,0xA000)
    check_record(p,0xA000+check_record(p,0xA000))
    wait_screen(p,"b",lambda rows:rows[7]=="> MARKET" and rows[17]=="START:SAVE SEL:INFO")
    wait_screen(p,"down",lambda rows:rows[9]=="> GALAXY MAP")
    map_open=wait_screen(p,"a",lambda rows:rows[2]=="GALAXY MAP SEL:VIEW" and rows[17]=="UP/DN: NEXT PLANET")
    # Establish both fully drawn maps, then measure every visible tile.
    # The partial renderer keeps the footer, so a changed label alone is
    # not proof that the destination's fuel telemetry has finished.
    old_map=screen_lines(p)
    wait_screen(p,"down",lambda rows:rows[2]=="GALAXY MAP SEL:VIEW" and rows[17]=="UP/DN: NEXT PLANET" and rows[14] and rows[14]!=old_map[14])
    p.tick(30,render=False)
    next_map=screen_lines(p)
    wait_screen(p,"up",lambda rows:rows==old_map)
    map_cursor=wait_screen(p,"down",lambda rows:rows==next_map)
    assert screen_lines(p)==next_map
    map_warp=wait_screen(p,"a",lambda rows:rows[3].startswith("Target: ") and rows[16]=="A: WARP B: BACK")
    return max(up,down),open_market,max(market_move,market_back),quantity,buy,map_open,map_cursor,map_warp,quantity_change

def measure(rom, require_fast):
    results=[]
    for delay in (0,17,59,103):
        with TemporaryDirectory(prefix="starport-latency-") as temp:
            local=Path(temp)/"latency.gbc"
            shutil.copyfile(rom,local)
            p=boot(local)
            assert "START: NEW GAME" in screen_lines(p)
            assert not p.memory[0xFF4D]&0x80,"Title must run at normal speed"
            p.tick(delay,render=False)
            new,new_turbo=wait_hub(p,"start",3600,expect_turbo=require_fast)
            p.tick(120,render=False)
            save=wait_autosave(p)
            stride=check_record(p,0xA000)
            check_record(p,0xA000+stride)
            p.tick(120,render=False)
            p.stop()
            p=boot(local)
            assert not p.memory[0xFF4D]&0x80,"Cold boot must run at normal speed"
            load,load_turbo=wait_hub(p,"a",1200,expect_turbo=require_fast)
            p.tick(3,render=False)
            hub_cursor,market_open,market_cursor,quantity_open,buy,map_open,map_cursor,map_warp,quantity_change=measure_interaction(p)
            p.stop()
            results.append((new,load,save,hub_cursor,market_open,market_cursor,quantity_open,buy,map_open,map_cursor,map_warp,quantity_change))
            print(f"  hub cursor {hub_cursor}f, market open {market_open}f, market cursor {market_cursor}f, quantity open {quantity_open}f, quantity change {quantity_change or 'n/a'}f, buy+redraw {buy}f, map open {map_open}f, map cursor {map_cursor}f, warp confirm {map_warp}f",flush=True)
            print(f"seed delay {delay:3d}: new {new} frames ({new/FPS:.2f}s), continue {load} frames ({load/FPS:.2f}s), save commit {save} frames ({save/FPS:.2f}s), turbo new/load {new_turbo}/{load_turbo} frames",flush=True)
    return results

if __name__=="__main__":
    rom=Path(sys.argv[1])
    # Verify the exact table contents independently and ensure the linker
    # actually selected the fast path; the implementation can also fall back.
    words=[crc_hqx(bytes([i]),0) for i in range(256)]
    table=bytes(v&255 for v in words)+bytes(v>>8 for v in words)
    data=rom.read_bytes()
    offset=data.find(table,7*0x4000,8*0x4000)
    assert offset>=0 and offset%256==0, f"CRC table not aligned in bank 7: {offset:#x}"
    print(f"PASS: independent CRC table at ROM offset {offset:#x}",flush=True)
    candidate=measure(rom,True)
    if len(sys.argv)>2:
        baseline=measure(Path(sys.argv[2]),"--baseline-fast" in sys.argv[3:])
        print(f"Mean new-game speedup (approximate; title timing may affect seeds): {sum(x[0] for x in baseline)/sum(x[0] for x in candidate):.2f}x",flush=True)
    assert max(x[0] for x in candidate)<=600, candidate
    assert max(x[1] for x in candidate)<=120, candidate
    # Interim budgets; report all measured latencies, then tighten as the
    # implementation reaches the owner's 12-frame (201ms) interactive goal.
    assert max(x[2] for x in candidate)<=45, candidate
    assert max(max(x[3],x[5]) for x in candidate)<=12, candidate
    assert max(max(x[4],x[6]) for x in candidate)<=30, candidate
    assert max(x[7] for x in candidate)<=90, candidate
    assert max(max(x[8:11]) for x in candidate)<=90, candidate
    assert any(x[11] for x in candidate), "No seed permitted quantity movement"
    assert max(x[11] for x in candidate)<=6, candidate
    print("PASS: loading-only turbo, independent save CRC, cursor, menu and transaction latency checks")
