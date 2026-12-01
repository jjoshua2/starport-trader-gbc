#!/usr/bin/env python3
"""Compare bank-3 tech chart cache with the original per-cursor scan."""
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines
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

def exercise(rom, fixture, delay, cache):
    with TemporaryDirectory(prefix="starport-map-cache-") as temp:
        local=Path(temp)/"map.gbc"
        shutil.copyfile(rom,local)
        if fixture is not None:
            local.with_suffix(".gbc.ram").write_bytes(fixture)
        p=boot(local)
        try:
            p.tick(delay)
            press(p,"a" if fixture is not None else "start",settle=1200)
            assert screen_lines(p)[17]=="START:SAVE SEL:INFO",screen_lines(p)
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
                if cache and b==3:
                    assert current[:CELLS]!=raw[:CELLS], "cache never populated"
                    assert current[CELLS:]==raw[CELLS:], "bank 3 cache overflow"
                else:
                    assert current==raw, f"unexpected WRAM bank {b} write"
            return (route,first,second),frames,entry
        finally:
            p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    quest=subprocess.check_output([planner.resolve(),"--quest-navigator"])
    results=[]
    for name,fixture,delay in [("fresh-0",None,0),("fresh-59",None,59),
                               ("quest",quest,0)]:
        a,move_a,open_a=exercise(candidate,fixture,delay,True)
        b,move_b,open_b=exercise(reference,fixture,delay,False)
        assert a==b, f"pixel or tile/attribute mismatch: {name}"
        results.append((move_a,move_b,open_a,open_b))
        print(f"MAP_CACHE {name}: tech cursor {move_a}/{move_b}f; mode entry {open_a}/{open_b}f (cache/reference)",flush=True)
    assert sum(x[0] for x in results)<sum(x[1] for x in results),results
    assert all(x[0]<=x[1]+1 and x[2]<=x[3]+2 and x[0]<=12 and x[2]<=18
               for x in results),results
    print("PASS: exact pixels, full and partial redraws, SRAM and all spare WRAM bounds, faster tech cursor")

if __name__=="__main__":
    main()
