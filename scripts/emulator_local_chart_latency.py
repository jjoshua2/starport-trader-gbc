#!/usr/bin/env python3
"""Compare complete local Navigator transitions at normal CPU speed."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_latency_test import FPS
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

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
        assert screen_lines(p)[17]=="START:SAVE SEL:INFO"
        assert not p.memory[0xff40]&2
    elif label=="report":
        assert screen_lines(p)[3].startswith("PORT REPORT"),screen_lines(p)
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

def protected_wram(p,tail=4007):
    # Bank 3 legitimately belongs to the galaxy map. Bank 4 owns
    # offsets 0..4006 (CPU cache) or 0..4085 (marker cache). Check
    # the entire remaining tail and every unrelated spare bank.
    def region(bank,start):
        return bytes(p.memory[bank,start:0xdfff])+bytes([p.memory[bank,0xdfff]])
    assert (p.memory[0xff70]&7)<=1, "live stack bank was not restored"
    return tuple(region(b,0xd000) for b in (2,5,6,7))+(region(4,0xd000+tail),)


def exercise(rom,initial,target=None,expected=None,marker_candidate=False):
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
            tail=4086 if marker_candidate else 4007
            guards=protected_wram(p,tail) if "--cache" in sys.argv or "--markers" in sys.argv else None
            marker_calls=[]
            if marker_candidate and "--markers" in sys.argv:
                names=symbols(rom.with_suffix(".noi"))
                for name in ("st_local_markers_draw","st_local_markers_restore"):
                    bank,addr=names[name]
                    p.hook_register(bank,addr,marker_calls.append,name)
            def step(key,label):
                want=None if expected is None else expected[len(out)][1]
                prior=len(marker_calls)
                out.append((label,transition(p,key,label,want)))
                if marker_candidate and "--markers" in sys.argv:
                    observed=marker_calls[prior:]
                    if label.startswith("local"):
                        name="st_local_markers_restore" if label in ("local-scale","local-repeat") else "st_local_markers_draw"
                        assert observed==[name],(label,observed)
                        count=p.memory[4,0xd000+4007]
                        assert 1<=count<=39,(label,count)
                        for slot in range(1,count+1):
                            world=p.memory[4,0xd000+4007+2*slot-1]
                            style=p.memory[4,0xd000+4007+2*slot]
                            assert world<120 and (style&7)<=4 and (style>>3)<=3,(label,slot,world,style)
                            addr=0xfe00+slot*4
                            assert p.memory[addr]>0 and p.memory[addr+1]>0,(label,slot)
                            assert p.memory[addr+2]==240+(style&7) and p.memory[addr+3]==style>>3,(label,slot,style)
                        assert all(p.memory[0xfe00+slot*4]==0 for slot in range(count+1,40)),(label,count)
                    else:assert not observed,(label,observed)
                if guards is not None:
                    assert protected_wram(p,tail)==guards,(label,"unrelated WRAM or bank-4 tail changed")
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
                if marker_candidate and "--markers" in sys.argv:
                    # Invalidation must discard the admitted-marker list too.
                    p.memory[4,0xd000+4007]=0xff
                    p.memory[4,0xd000+4008]=0xff
                step("b","local-invalidated")
                step("b","hub")
            assert cartridge(p)==before,"Read-only navigation wrote cartridge SRAM"
            return out
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast,slow=[],[]
    warm_fast,warm_slow=[],[]
    for fixture,target in (("--local-trade-chart",None),("--quest-navigator","Daled"),
                           ("--local-low-fuel-quest",None),("--local-edge-quest",None),
                           ("--equipment-overview",None),("--map-header-width","Gemulon")):
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected=exercise(reference,initial,target)
        old=exercise(reference,initial,target,expected)
        new=exercise(candidate,initial,target,expected,marker_candidate="--markers" in sys.argv or "--cache" in sys.argv)
        assert len(new)==len(old)==len(expected)
        for (label,a),(other,b) in zip(new,old):
            assert label==other
            print(f"LOCAL_LATENCY {fixture} {label}: {a}f vs {b}f",flush=True)
            if label.startswith("local"):
                fast.append(a);slow.append(b)
                # A cold miss copies sparse patterns into spare WRAM.
                # Warm entries must save substantial time; record cold cost.
                if "--markers" in sys.argv:
                    if label in ("local-direct","local-invalidated"):assert a<=b+2,(fixture,label,a,b)
                    else:
                        warm_fast.append(a);warm_slow.append(b)
                        assert a<=b+1,(fixture,label,a,b)
                elif "--cache" in sys.argv:
                    if label in ("local-direct","local-invalidated"):assert a<=b+4,(fixture,label,a,b)
                    else:assert a<=b-5,(fixture,label,a,b)
                else:assert a<=b+1,(fixture,label,a,b)
    print(f"LOCAL_LATENCY entry mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f "
          f"({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms), "
          f"max {max(fast)}f vs {max(slow)}f",flush=True)
    if "--markers" in sys.argv:
        assert len(warm_fast)==len(warm_slow)==12
        print(f"MARKER_CACHE warm mean {statistics.mean(warm_fast):.2f}f vs {statistics.mean(warm_slow):.2f}f",flush=True)
        assert sum(warm_fast)<sum(warm_slow),(warm_fast,warm_slow)
        print("PASS: exact cached marker restore, poisoned invalidation, mapped tile/palette and bank-tail isolation")
    else:assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: exact full map, native pixels and OAM; six read-only fixtures; faster normal-speed local entries")

if __name__=="__main__":main()
