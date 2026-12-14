#!/usr/bin/env python3
"""Measure real GBC frame latency (not host wall clock) for start and resume."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import math
import statistics
from binascii import crc_hqx
import sys
from emulator_defeat_test import boot, screen_lines, HUB_FOOTERS, title_state, open_title_menu
from profile_startup import symbols

import emulator_clock_policy as clock

FPS=4194304/70224

def wait_hub(p,button,max_frames,expect_turbo=False):
    turbo_frames=0
    p.button_press(button)
    for frame in range(1,max_frames+1):
        p.tick(1,render=False)
        if frame==2:p.button_release(button)
        turbo_frames+=bool(p.memory[0xFF4D]&0x80)
        if clock.EXPECT_FAST:clock.assert_speed(p)
        rows=screen_lines(p)
        if "Credits: 1000" in rows and any("MARKET" in row for row in rows) and rows[17] in HUB_FOOTERS:
            # The complete frame may be visible just before the final
            # VBlank-synchronized speed transition. Measure until both
            # rendering and restoration of normal speed are complete.
            if not clock.speed_matches(p):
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
        clock.assert_speed(p)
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
        clock.assert_speed(p)
        rows=screen_lines(p)
        if condition(rows):
            p.button_release(button)
            p.tick(3,render=False)
            return frame
    p.button_release(button)
    raise AssertionError((button,rows))

def market_ready(rows, legacy=False):
    """Require a complete Market heading and a coherent action/status pair.

    An unavailable good still opens the Market. Its restriction must be
    present before the B-only footer is a completion signal. Old diagnostic
    references may retain the literal row16 action, only when requested.
    """
    if not rows[0].startswith("MARKET") or rows[3] not in (
            "GOODS  PRICE STOCK", "GOODS  PRICE OWNED"):
        return False
    status,footer=rows[16:18]
    if footer=="A: Quantity B: Back":return not status
    if footer!="B: Back":return False
    return status in ("No local quote","None aboard","Out of stock",
        "Repay debt first","Cargo hold full","Cargo bays reserved",
        "Not enough credits") or (legacy and status=="A: Quantity")

def measure_interaction(p, navigation_action="Route", legacy_market=False):
    # Controller-only menu moves; validate the actual tile-map output.
    down=wait_screen(p,"down",lambda rows:rows[9]=="> NAVIGATOR" and not rows[7].startswith(">"))
    up=wait_screen(p,"up",lambda rows:rows[7]=="> MARKET" and not rows[9].startswith(">"))
    open_market=wait_screen(p,"a",lambda rows:market_ready(rows,legacy_market) and rows[14].split("!")[0]=="Water" and rows[4].startswith(">"))
    market_move=wait_screen(p,"down",lambda rows:rows[14].split("!")[0]=="Furs" and rows[5].startswith(">") and not rows[4].startswith(">"))
    market_back=wait_screen(p,"up",lambda rows:rows[14].split("!")[0]=="Water" and rows[4].startswith(">") and not rows[5].startswith(">"))
    # Fresh galaxy seeds can legitimately have droughts or no Water.
    # Choose a real, affordable offer from the visible market; prefer
    # Water when possible to preserve the historical benchmark. Do not
    # skip the transaction, quantity timing, or any startup seed.
    goods=("Water","Furs","Food","Ore","Games","Blasters","Medicine","Machines","Crystals","Robots")
    offers=[]
    rows=screen_lines(p)
    credits=int(rows[2].split(":")[-1])
    for i,name in enumerate(goods):
        price_text,stock_text=rows[4+i].split()[-2:]
        if price_text.isdecimal() and stock_text.isdecimal():
            price,stock=int(price_text),int(stock_text)
            if 0<price<=credits and stock>0:
                offers.append((i,price,stock))
    assert offers,("No affordable goods at starting port",rows)
    index,price,stock=min(offers,key=lambda a:(a[0]!=0,min(a[2],credits//a[1])<2,a[1],a[0]))
    for j in range(1,index+1):
        elapsed=wait_screen(p,"down",lambda rows,j=j:rows[4+j].startswith(">") and rows[14].split("!")[0]==goods[j])
        market_move=max(market_move,elapsed)
    name=goods[index]
    quantity=wait_screen(p,"a",lambda rows:rows[17]=="A: Buy B: Cancel" and rows[3]==f"Buy: {name}")
    rows=screen_lines(p)
    assert int(rows[5].split()[1])==price,rows
    maximum=int(rows[10].split(" / ")[1])
    assert 1<=maximum<=min(stock,credits//price),rows
    quantity_change=0
    if maximum>=2:
        increase=wait_screen(p,"up",lambda rows:rows[10]==f"Quantity: 2 / {maximum}" and rows[11]==f"Total: {2*price}")
        decrease=wait_screen(p,"down",lambda rows:rows[10]==f"Quantity: 1 / {maximum}" and rows[11]==f"Total: {price}")
        quantity_change=max(increase,decrease)
    buy=wait_screen(p,"a",lambda rows:market_ready(rows,legacy_market) and rows[2]==f"BUY  Cr:{credits-price}" and rows[4+index].split()[-1:]==[str(stock-1)])
    # Market redraw latency is independent of the deferred save commit.
    check_record(p,0xA000)
    check_record(p,0xA000+check_record(p,0xA000))
    wait_screen(p,"b",lambda rows:rows[7]=="> MARKET" and rows[17] in HUB_FOOTERS)
    wait_screen(p,"down",lambda rows:rows[9]=="> NAVIGATOR")
    map_footer=f"A: {navigation_action} B: Back"
    map_open=wait_screen(p,"right",lambda rows:rows[2]=="GALAXY MAP SEL: View" and rows[16:]==["Up/Dn: Next planet",map_footer])
    # Establish both fully drawn maps, then measure every visible tile.
    # The partial renderer keeps the footer, so a changed label alone is
    # not proof that the destination's fuel telemetry has finished.
    old_map=screen_lines(p)
    wait_screen(p,"down",lambda rows:rows[2]=="GALAXY MAP SEL: View" and rows[16:]==["Up/Dn: Next planet",map_footer] and rows[14] and rows[14]!=old_map[14])
    p.tick(30,render=False)
    next_map=screen_lines(p)
    wait_screen(p,"up",lambda rows:rows==old_map)
    map_cursor=wait_screen(p,"down",lambda rows:rows==next_map)
    assert screen_lines(p)==next_map
    map_warp=wait_screen(p,"a",lambda rows:rows[3].startswith("Target: ") and rows[17]=="A: Warp B: Back")
    return max(up,down),open_market,max(market_move,market_back),quantity,buy,map_open,map_cursor,map_warp,quantity_change

CORE_DELAYS=(0,17,59,103)
STARTUP_DELAYS=CORE_DELAYS+tuple(113+i*29 for i in range(28))

def measure(rom, require_fast, baseline=False):
    # Historical same-clock references retain their old preview label. The
    # shipping candidate remains strict; do not infer acceptance from pixels.
    navigation_action="Warp" if baseline and "st_ui_load_caps_at" not in symbols(rom.with_suffix(".noi")) else "Route"
    results=[]
    for delay in CORE_DELAYS:
        with TemporaryDirectory(prefix="starport-latency-") as temp:
            local=Path(temp)/"latency.gbc"
            shutil.copyfile(rom,local)
            p=boot(local)
            assert title_state(p)=="empty"
            clock.assert_speed(p)
            p.tick(delay,render=False)
            new,new_turbo=wait_hub(p,"start",3600,expect_turbo=require_fast)
            p.tick(120,render=False)
            save=wait_autosave(p)
            stride=check_record(p,0xA000)
            check_record(p,0xA000+stride)
            p.tick(120,render=False)
            p.stop()
            p=boot(local)
            clock.assert_speed(p)
            load,load_turbo=wait_hub(p,"a",1200,expect_turbo=require_fast)
            p.tick(3,render=False)
            hub_cursor,market_open,market_cursor,quantity_open,buy,map_open,map_cursor,map_warp,quantity_change=measure_interaction(p,navigation_action,baseline)
            p.stop()
            results.append((new,load,save,hub_cursor,market_open,market_cursor,quantity_open,buy,map_open,map_cursor,map_warp,quantity_change))
            print(f"  hub cursor {hub_cursor}f, market open {market_open}f, market cursor {market_cursor}f, quantity open {quantity_open}f, quantity change {quantity_change or 'n/a'}f, buy+redraw {buy}f, map open {map_open}f, map cursor {map_cursor}f, warp confirm {map_warp}f",flush=True)
            print(f"seed delay {delay:3d}: new {new} frames ({new/FPS:.2f}s), continue {load} frames ({load/FPS:.2f}s), save commit {save} frames ({save/FPS:.2f}s), turbo new/load {new_turbo}/{load_turbo} frames",flush=True)
    return results

def startup_sweep(rom,core_results):
    """Sample current shipping ROM, not an older diagnostic reference.
    Keep four full interactions and add 28 isolated fresh careers.
    Every sample verifies normal title/hub, temporary turbo and the
    published initial save CRC. Report the distribution before enforcing
    the budget; a finite sample is not a universal worst-case proof.
    """
    frames=[row[0] for row in core_results]
    for delay in STARTUP_DELAYS[len(CORE_DELAYS):]:
        with TemporaryDirectory(prefix="starport-startup-budget-") as temp:
            local=Path(temp)/"startup.gbc"
            shutil.copyfile(rom,local)
            p=boot(local)
            try:
                assert title_state(p)=="empty"
                clock.assert_speed(p)
                p.tick(delay,render=False)
                elapsed,_=wait_hub(p,"start",3600,expect_turbo=True)
                check_record(p,0xA000)
                frames.append(elapsed)
                print(f"STARTUP_SAMPLE delay={delay} frames={elapsed} seconds={elapsed/FPS:.3f}",flush=True)
            finally:
                p.stop(save=False)
    ordered=sorted(frames)
    p95=ordered[math.ceil(.95*len(ordered))-1]
    under=sum(f/FPS<2.0 for f in frames)
    print(f"STARTUP_BUDGET n={len(frames)} min={ordered[0]/FPS:.3f}s mean={statistics.mean(frames)/FPS:.3f}s median={statistics.median(frames)/FPS:.3f}s p95={p95/FPS:.3f}s max={ordered[-1]/FPS:.3f}s sub2={under}/{len(frames)}",flush=True)
    # Aim for the whole sample to be under two seconds, but do not
    # reject a rare slower placement tail unless it exceeds 2.2 s.
    assert p95/FPS<2.0, ("Startup p95 exceeded two seconds",frames)
    assert ordered[-1]/FPS<=2.2, ("Startup tail exceeded 2.2 seconds",frames)

def enforce_interactive_budgets(candidate):
    # One frame is 16.74ms; 12 frames is 200.9ms. Gate the already
    # responsive paths at roughly 200ms. Map entry retains a transitional budget. Resume now has the
    # same roughly 200ms limit as other loading/interactive paths.
    budgets={
        "resume":(1,12),
        "save commit":(2,12),
        "hub cursor":(3,4),
        "market open":(4,12),
        "market cursor":(5,4),
        "quantity open":(6,12),
        "purchase/redraw":(7,12),
        "map open":(8,16),
        "map cursor":(9,8),
        "warp confirm":(10,12),
        "quantity change":(11,6),
    }
    failures=[]
    for name,(index,budget) in budgets.items():
        worst=max(row[index] for row in candidate)
        print(f"INTERACTION_BUDGET {name}: {worst}f / {budget}f ({worst/FPS*1000:.1f}ms)",flush=True)
        if worst>budget:
            failures.append((name,worst,budget))
    assert not failures, failures
    assert any(x[11] for x in candidate), "No seed permitted quantity movement"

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
        baseline=measure(Path(sys.argv[2]),"--baseline-fast" in sys.argv[3:],True)
        print(f"Mean new-game speedup (approximate; title timing may affect seeds): {sum(x[0] for x in baseline)/sum(x[0] for x in candidate):.2f}x",flush=True)
    enforce_interactive_budgets(candidate)
    # Diagnostic A/B runs still compare their four matched title delays.
    # Ordinary CI verifies the shipping candidate across 32 delays.
    if len(sys.argv)==2:
        startup_sweep(rom,candidate)
    print(f"PASS: {'permanent double speed' if clock.EXPECT_FAST else 'loading-only turbo'}, independent save CRC, cursor, menu and transaction latency checks")
