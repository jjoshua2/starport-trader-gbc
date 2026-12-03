#!/usr/bin/env python3
"""Compare bank-3 chart caches with packed-base or original scan controls."""
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines, HUB_FOOTERS
from emulator_market_map_test import region, map_attributes

CELLS = 18 * 9

def snapshot(p):
    p.tick(1)
    assert (p.memory[0xff70] & 7) <= 1, "stack bank not restored"
    return (region(p,0,0,20,18), map_attributes(p),
            p.screen.image.convert("RGB").tobytes())

def sram(p):
    return tuple(bytes(p.memory[b,0xa000:0xbfff])+bytes([p.memory[b,0xbfff]])
                 for b in range(4))

def measure(p, key, expected, limit=40):
    p.button_press(key)
    for frame in range(1,limit+1):
        p.tick(1,render=False)
        if frame==2:
            p.button_release(key)
        assert not p.memory[0xff4d]&0x80, "map entered turbo"
        if region(p,0,0,20,18)==expected[0] and map_attributes(p)==expected[1]:
            p.button_release(key)
            p.tick(4)
            assert snapshot(p)==expected, "map did not settle to expected pixels"
            return frame
    p.button_release(key)
    raise AssertionError((key,screen_lines(p)))

def exercise(rom, fixture, delay, cache_bytes):
    with TemporaryDirectory(prefix="starport-map-cache-") as temp:
        local=Path(temp)/"map.gbc"
        shutil.copyfile(rom,local)
        if fixture is not None:
            local.with_suffix(".gbc.ram").write_bytes(fixture)
        p=boot(local)
        try:
            p.tick(delay)
            press(p,"a" if fixture is not None else "start",settle=1200)
            assert screen_lines(p)[17] in HUB_FOOTERS,screen_lines(p)
            saved=sram(p)
            # These banks have no live combat snapshot at the dock.
            # Cover the entire spare-bank windows including end bytes.
            guards={b:bytes((b*53+i*17+(i>>8))&255 for i in range(4096))
                    for b in range(2,8)}
            for b,raw in guards.items():
                p.memory[b,0xd000:0xdfff]=list(raw[:-1])
                p.memory[b,0xdfff]=raw[-1]
            open_hub_option(p,"GALAXY MAP")
            route=snapshot(p)
            press(p,"down")
            route_next=snapshot(p)
            assert route_next!=route,"fixture requires multiple routes"
            press(p,"up")
            assert snapshot(p)==route
            route_move=measure(p,"down",route_next)
            press(p,"up")
            assert snapshot(p)==route
            press(p,"b")
            route_entry=measure(p,"a",route)
            press(p,"select")
            assert screen_lines(p)[2]=="TECH LEVEL SEL:VIEW",screen_lines(p)
            first=snapshot(p)
            press(p,"down")
            second=snapshot(p)
            assert first!=second,"fixture requires multiple targets"
            press(p,"up")
            assert snapshot(p)==first
            frames=measure(p,"down",second)
            press(p,"up")
            assert snapshot(p)==first
            # Mode switch is a full refresh; exercise it again and
            # measure until both tile and attribute planes are complete.
            press(p,"select")
            assert snapshot(p)==route
            entry=measure(p,"select",first)
            press(p,"a")
            press(p,"b")
            assert snapshot(p)==first
            press(p,"b")
            assert sram(p)==saved
            for b,raw in guards.items():
                current=bytes(p.memory[b,0xd000:0xdfff])+bytes([p.memory[b,0xdfff]])
                if cache_bytes and b==3:
                    assert current[:CELLS]!=raw[:CELLS], "tech cache never populated"
                    if cache_bytes==2*CELLS:
                        base=current[CELLS:2*CELLS]
                        assert base!=raw[CELLS:2*CELLS] and set(base)<={0,208,209,211}, "raw base invalid"
                    assert current[cache_bytes:]==raw[cache_bytes:], "bank 3 cache overflow"
                else:
                    assert current==raw, f"unexpected WRAM bank {b} write"
            return (route,route_next,first,second),frames,entry,route_move,route_entry
        finally:
            p.stop(save=False)

def ordinary_data_bytes(rom):
    # GBDK linker records the actual ordinary data area. Do not claim
    # extra fixed-bank capacity from moving data that straddles D000.
    from report_rom_banks import AREA
    rows=[int(size,16) for name,addr,size,decimal in
          AREA.findall(rom.with_suffix(".map").read_text()) if name=="_DATA"]
    assert len(rows)==1,rows
    return rows[0]

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    packed="--packed-reference" in sys.argv[4:]
    packet="--tech-packet" in sys.argv[4:]
    same="--same-cache-reference" in sys.argv[4:] or packet
    assert not (packed and same)
    quest=subprocess.check_output([planner.resolve(),"--quest-navigator"])
    results=[]
    for name,fixture,delay in [("fresh-0",None,0),("fresh-59",None,59),
                               ("quest",quest,0)]:
        a,move_a,open_a,route_a,route_open_a=exercise(candidate,fixture,delay,2*CELLS)
        b,move_b,open_b,route_b,route_open_b=exercise(reference,fixture,delay,2*CELLS if same else CELLS if packed else 0)
        assert a==b, f"pixel or tile/attribute mismatch: {name}"
        results.append((move_a,move_b,open_a,open_b,route_a,route_b,route_open_a,route_open_b))
        print(f"MAP_CACHE {name}: tech cursor {move_a}/{move_b}f; tech entry {open_a}/{open_b}f; route cursor {route_a}/{route_b}f; route entry {route_open_a}/{route_open_b}f (candidate/reference)",flush=True)
    assert all(x[0]<=x[1]+1 and x[2]<=x[3]+1 and x[0]<=12 and x[2]<=18
               and x[4]<=x[5]+1 and x[4]<=8 and x[6]<=x[7]+1 and x[6]<=16
               for x in results),results
    if packet:
        # A new publication path must benefit technology rendering
        # itself, not merely move work into a different menu.
        assert sum(x[0]+x[2] for x in results)<sum(x[1]+x[3] for x in results),results
        assert ordinary_data_bytes(candidate)==ordinary_data_bytes(reference)
    if same:
        # Only keep an optimization that reduces actual repeated latency.
        assert sum(x[0]+x[2]+x[4]+x[6] for x in results)<sum(x[1]+x[3]+x[5]+x[7] for x in results),results
        assert ordinary_data_bytes(candidate)<=ordinary_data_bytes(reference)
        print("PASS: same-cache Navigator A/B, exact pixels and SRAM, faster combined entry/cursor latency")
    elif packed:
        # Memory relief is the main purpose of the raw base experiment.
        # Timing must not materially regress versus the already fast cache.
        saved=ordinary_data_bytes(reference)-ordinary_data_bytes(candidate)
        assert saved>=41,saved
        print(f"PASS: released {saved} ordinary WRAM data bytes; exact pixels, both map modes, SRAM and all spare WRAM bounds")
    else:
        assert sum(x[0] for x in results)<sum(x[1] for x in results),results
        print("PASS: exact pixels, full and partial redraws, SRAM and all spare WRAM bounds, faster tech cursor")

if __name__=="__main__":
    main()
