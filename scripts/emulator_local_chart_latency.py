#!/usr/bin/env python3
"""Compare complete local Navigator transitions at normal CPU speed."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from emulator_latency_test import FPS
from emulator_menu_clear_latency import planes, pixels

def local_rows(p):
    def decode(tile):
        if 191<=tile<217:return chr(ord("A")+tile-191)
        if 96<=tile<191:return chr(32+tile-96)
        if 217<=tile<225:return str(tile-217)
        return chr(tile+32)
    return ["".join(decode(tile) for tile in p.memory[0,0x9800+row*32:0x9800+row*32+20]).strip()
            for row in range(18)]

def page(p,label):
    if label.startswith("local"):
        rows=local_rows(p)
        assert rows[0].startswith("NAV / LOCAL"),rows
        assert rows[17] in ("U/D Pick A:Go B:Port","B: PORT"),rows
        assert p.memory[0xff40]&2,rows
    elif label=="galaxy":
        assert screen_lines(p)[2]=="GALAXY MAP SEL:VIEW"
        assert not p.memory[0xff40]&2
    elif label=="hub":
        assert screen_lines(p)[17] in HUB_FOOTERS
        assert not p.memory[0xff40]&2
    elif label=="report":
        assert any(row.startswith("PORT REPORT") for row in (screen_lines(p)[0],screen_lines(p)[3])),screen_lines(p)
        assert not p.memory[0xff40]&2
    else:raise AssertionError(label)
    assert p.memory[0xff42]==p.memory[0xff43]==0
    assert not p.memory[0xff40]&0x28

def state(p):
    # Full map planes, native image and actual OAM must agree, not just
    # an early footer. Only compare the visible sprites when enabled.
    sprites=p.memory[0xff40]&2
    return planes(p),pixels(p),sprites,bytes(p.memory[0xfe00:0xfea0]) if sprites else b""

def transition(p,key,label,expected=None):
    if expected is None:
        press(p,key,settle=100)
        page(p,label)
        return state(p)
    p.button_press(key)
    try:
        for frame in range(1,61):
            p.tick(1)
            if frame==2:p.button_release(key)
            assert not p.memory[0xff4d]&0x80
            if state(p)==expected:break
        else:raise AssertionError((label,key,"no exact completed frame",local_rows(p)[:2]))
    finally:p.button_release(key)
    p.tick(100)
    page(p,label)
    assert state(p)==expected,(label,"display or OAM changed after completed frame")
    return frame

def protected_wram(p):
    # Bank 3 legitimately belongs to the galaxy map. Bank 4 owns only
    # offsets 0..4006 in the cache build. Check all other spare banks and
    # the unused tail, including the final byte of each WRAM region.
    def region(bank,start):
        return bytes(p.memory[bank,start:0xdfff])+bytes([p.memory[bank,0xdfff]])
    assert (p.memory[0xff70]&7)<=1, "live stack bank was not restored"
    return tuple(region(b,0xd000) for b in (2,5,6,7))+(region(4,0xd000+4007),)


def exercise(rom,initial,target=None,expected=None):
    with TemporaryDirectory(prefix="starport-local-latency-") as tmp:
        local=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            if target:
                press(p,"select");press(p,"right");press(p,"select")
                assert "TRACK DESTINATION" in screen_lines(p)
                for _ in range(9):
                    if "> "+target in screen_lines(p):break
                    press(p,"down")
                else:raise AssertionError(screen_lines(p))
                press(p,"a");press(p,"b");press(p,"b")
            page(p,"hub")
            out=[]
            guards=protected_wram(p) if "--cache" in sys.argv or "--copy" in sys.argv else None
            def step(key,label):
                want=None if expected is None else expected[len(out)][1]
                out.append((label,transition(p,key,label,want)))
                if guards is not None:
                    assert protected_wram(p)==guards,(label,"unrelated WRAM or bank-4 tail changed")
                if label.startswith("local") and target:
                    assert local_rows(p)[1].startswith("Goal: "+target),local_rows(p)
            step("b","local-direct")
            step("start","galaxy")
            step("start","local-scale")
            step("b","hub")
            step("b","local-repeat")
            step("b","hub")
            if guards is not None:
                step("select","report")
                step("b","hub")
                # Deliberately corrupt the cached top-border tile while
                # outside its permitted lifetime. A miss must regenerate
                # the border even though the chart key has not changed.
                p.memory[4,0xd000]=p.memory[4,0xd000]^0xff
                step("b","local-invalidated")
                step("b","hub")
            assert cartridge(p)==before,"Read-only navigation wrote cartridge SRAM"
            return out
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast,slow=[],[]
    cold_fast,cold_slow=[],[]
    warm_fast,warm_slow=[],[]
    for fixture,target in (("--local-trade-chart",None),("--quest-navigator","Daled"),
                           ("--local-low-fuel-quest",None),("--local-edge-quest",None),
                           ("--equipment-overview",None),("--map-header-width","Gemulon")):
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected=exercise(reference,initial,target)
        old=exercise(reference,initial,target,expected)
        new=exercise(candidate,initial,target,expected)
        assert len(new)==len(old)==len(expected)
        for (label,a),(other,b) in zip(new,old):
            assert label==other
            print(f"LOCAL_LATENCY {fixture} {label}: {a}f vs {b}f",flush=True)
            if label.startswith("local"):
                fast.append(a);slow.append(b)
                # A cold miss copies sparse patterns into spare WRAM.
                # Warm entries must save substantial time; record cold cost.
                if "--copy" in sys.argv:
                    assert a<=b+1,(fixture,label,a,b)
                    if label in ("local-direct","local-invalidated"):
                        cold_fast.append(a);cold_slow.append(b)
                    else:
                        warm_fast.append(a);warm_slow.append(b)
                elif "--cache" in sys.argv:
                    if label in ("local-direct","local-invalidated"):assert a<=b+4,(fixture,label,a,b)
                    else:assert a<=b-5,(fixture,label,a,b)
                else:assert a<=b+1,(fixture,label,a,b)
    print(f"LOCAL_LATENCY entry mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f "
          f"({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms), "
          f"max {max(fast)}f vs {max(slow)}f",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    if "--copy" in sys.argv:
        assert len(cold_fast)==len(cold_slow)==len(warm_fast)==len(warm_slow)==12
        print(f"WRAM_COPY cold mean {statistics.mean(cold_fast):.2f}f vs {statistics.mean(cold_slow):.2f}f; warm mean {statistics.mean(warm_fast):.2f}f vs {statistics.mean(warm_slow):.2f}f",flush=True)
        assert sum(cold_fast)<sum(cold_slow),(cold_fast,cold_slow)
        assert sum(warm_fast)<sum(warm_slow),(warm_fast,warm_slow)
    print("PASS: exact full map, native pixels and OAM; six read-only fixtures; faster normal-speed local entries")

if __name__=="__main__":main()
