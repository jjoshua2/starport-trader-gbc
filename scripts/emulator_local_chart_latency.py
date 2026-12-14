#!/usr/bin/env python3
"""Compare complete local Navigator transitions at normal CPU speed."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import (boot, press, screen_lines, HUB_FOOTERS,
                                 glyph_address, trade_panel_data)
from emulator_interrupted_save import cartridge
from emulator_latency_test import FPS
from emulator_clock_policy import assert_speed
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols

LOCAL_ROUTE_FOOTER = "A: Route Up/Dn B: Back"

def local_rows(p):
    def decode(tile):
        if 191<=tile<217:return chr(ord("A")+tile-191)
        if 96<=tile<191:return chr(32+tile-96)
        if 217<=tile<225:return str(tile-217)
        return chr(tile+32)
    rows=["".join(decode(tile) for tile in p.memory[0,0x9800+row*32:0x9800+row*32+20]).strip()
          for row in range(18)]
    # Local owns signed BG0 cap slots 225/226, separate from both fonts and
    # the shared 95/96 console allocation. Decode only actual cap patterns;
    # keep historical text-only references usable for paired timing tests.
    off=0x9800+17*32
    tiles=p.memory[0,off:off+20]
    attrs=p.memory[1,off:off+20]
    _,caps=trade_panel_data()
    parts=[];found=False
    for tile,attr in zip(tiles,attrs):
        if tile in (225,226) and not attr&8:
            address=glyph_address(p,tile)
            start=16*(tile-225)
            if bytes(p.memory[0,address:address+16])==caps[start:start+16]:
                parts.append("A:" if tile==225 else "B:")
                found=True
                continue
        parts.append(decode(tile))
    if found:rows[17]=" ".join("".join(parts).split())
    return rows

def page(p,label,*,allow_traffic=False):
    if label.startswith("local"):
        rows=local_rows(p)
        assert rows[0].startswith("NAV / LOCAL"),rows
        assert rows[17] in (LOCAL_ROUTE_FOOTER,"B: Back","U/D Pick A:Go B:Port","B: PORT"),rows
        assert p.memory[0xff40]&2,rows
        # Chart-owned unused slots must not carry animation-dependent
        # X/tile/attribute bytes from the preceding title or arrival.
        for slot in range(1,40):
            record=bytes(p.memory[0xfe00+4*slot:0xfe04+4*slot])
            if not record[0]:
                assert record==bytes(4),(label,slot,record)
    elif label=="galaxy":
        assert screen_lines(p)[2]=="GALAXY MAP SEL: View"
        assert not p.memory[0xff40]&2
    elif label=="hub":
        assert screen_lines(p)[17] in HUB_FOOTERS
        if p.memory[0xff40]&2:
            # Idle preparation can finish during the port flyby. Advancing
            # to clear skies would distort the interrupted-entry benchmark.
            assert allow_traffic and not p.memory[0xff40]&4
            pair=tuple(p.memory[0xfe00:0xfe08])
            x=pair[5]
            y=48-(x>>5)
            assert x<=189 and x%3==0 and pair==(y,(x-8)&255,5,15,y,x,6,15),pair
            assert not any(p.memory[0xfe00+4*i] for i in range(2,40))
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
    tilemap,attrs=planes(p)
    patterns=()
    if sprites and ("--packed-layout" in sys.argv or "--combined-layout" in sys.argv):
        # Only raster IDs are intentionally remapped. Compare actual
        # patterns per visible cell, even behind sprites, and retain
        # exact offscreen indices and the full attribute plane.
        unsigned=p.memory[0xff40]&0x10
        normalized=bytearray(tilemap)
        cells=[]
        for y in range(18):
            for x in range(20):
                i=y*32+x
                tile=tilemap[i]
                bank=(attrs[i]>>3)&1
                addr=0x8000+16*tile if unsigned else 0x9000+16*(tile if tile<128 else tile-256)
                cells.append(bytes(p.memory[bank,addr:addr+16]))
                if 2<=y<15 and 1<=x<19 and bank and tile!=234:
                    normalized[i]=(y-2)*18+x-1
                if "--combined-layout" in sys.argv and y in (0,1,15,16,17) and not bank and 96<=tile<=190:
                    normalized[i]=tile-96
        tilemap=bytes(normalized)
        patterns=tuple(cells)
    elif sprites and any(arg in sys.argv for arg in ("--dma","--markers","--redraw","--clock-pair")):
        # Include every referenced local BG pattern, even partially
        # obscured by OBJ. Unmapped slots are intentionally private.
        unsigned=p.memory[0xff40]&0x10
        slots={(attrs[y*32+x]&8, tilemap[y*32+x]) for y in range(18) for x in range(20)}
        patterns=tuple((bank,tile,bytes(p.memory[bank>>3,addr:addr+16]))
                       for bank,tile in sorted(slots)
                       for addr in [0x8000+16*tile if unsigned else 0x9000+16*(tile if tile<128 else tile-256)])
    return (tilemap,attrs),pixels(p),sprites,bytes(p.memory[0xfe00:0xfea0]) if sprites else b"",patterns

def mismatch(actual, expected):
    """Identify the first failing plane instead of reporting only a footer."""
    def diff(a,b):
        offsets=[i for i,(x,y) in enumerate(zip(a,b)) if x!=y]
        return {"lengths":(len(a),len(b)),"differences":len(offsets),
                "first":[(i,a[i],b[i]) for i in offsets[:12]]}
    return {
        "tiles":diff(actual[0][0],expected[0][0]),
        "attributes":diff(actual[0][1],expected[0][1]),
        "rgb":diff(actual[1],expected[1]),
        "sprite_flags":(actual[2],expected[2]),
        "oam":diff(actual[3],expected[3]),
        "patterns_match":actual[4]==expected[4],
    }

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
            assert_speed(p)
            if state(p)==expected:break
        else:raise AssertionError((label,key,"no exact completed frame",
                                  local_rows(p)[:2],mismatch(state(p),expected)))
    finally:p.button_release(key)
    p.tick(100)
    page(p,label)
    actual=state(p)
    assert actual==expected,(label,"display or OAM changed after completed frame",
                              mismatch(actual,expected))
    return frame

def protected_wram(p,marker_tail=0):
    # Bank 3 legitimately belongs to the galaxy map. Bank 4 owns only
    # offsets 0..4006 in the cache build. Check all other spare banks and
    # the unused tail, including the final byte of each WRAM region.
    def region(bank,start):
        return bytes(p.memory[bank,start:0xdfff])+bytes([p.memory[bank,0xdfff]])
    assert (p.memory[0xff70]&7)<=1, "live stack bank was not restored"
    return tuple(region(b,0xd000) for b in (2,5,7))+(region(4,0xd000+4007),region(6,0xd000+marker_tail))


def exercise(rom,initial,target=None,expected=None,dma_candidate=False,marker_candidate=False,context_candidate=False):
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
            names=symbols(rom.with_suffix(".noi"))
            marker_enabled="st_local_markers_restore" in names
            marker_tail=157 if marker_enabled else 0
            guards=protected_wram(p,marker_tail) if any(arg in sys.argv for arg in ("--cache","--dma","--markers","--redraw")) else None
            marker_calls=[]
            if marker_candidate:
                assert marker_enabled
                for name in ("st_local_markers_draw","st_local_markers_restore"):
                    bank,addr=names[name]
                    p.hook_register(bank,addr,marker_calls.append,name)
            range_calls=[]
            context_calls=[]
            if context_candidate:
                assert marker_enabled and "st_local_cache_match_context" in names
                for name,events in (("st_map_reachable_set",range_calls),
                                    ("st_local_cache_match_context",context_calls)):
                    bank,addr=names[name]
                    p.hook_register(bank,addr,lambda _,events=events:events.append(p._cycles()),None)
            transfers=[]
            attempts=[]
            chunks=[]
            if dma_candidate:
                names=symbols(rom.with_suffix(".noi"))
                def registers():
                    return (p.memory[0xff44],p.memory[0xff70]&7,
                            p.memory[0xff4f]&1,p.memory[0xff55]&0x80)
                def dma_hook(_):
                    # Actual HDMA5 write, after bank 4 is mapped and
                    # the assembly kernel's final scanline check.
                    transfers.append(registers()+(p.register_file.A+1,))
                def attempt_hook(_):
                    attempts.append(registers()+(p.memory[0xff40],p.memory[0xff4d]))
                def chunk_hook(_):
                    chunks.append(registers())
                bank,addr=names["st_local_cache_dma_chunk"]
                p.hook_register(bank,addr,chunk_hook,None)
                bank,addr=names["st_local_cache_dma_write"]
                p.hook_register(bank,addr,dma_hook,None)
                bank,addr=names["st_local_cache_try_dma"]
                p.hook_register(bank,addr,attempt_hook,None)
            def step(key,label):
                want=None if expected is None else expected[len(out)][1]
                prior=len(transfers)
                prior_attempt=len(attempts)
                prior_chunk=len(chunks)
                prior_marker=len(marker_calls)
                prior_range=len(range_calls)
                prior_context=len(context_calls)
                out.append((label,transition(p,key,label,want)))
                if context_candidate and label.startswith("local"):
                    warm=label in ("local-scale","local-repeat")
                    assert len(context_calls)-prior_context==1,(label,context_calls)
                    assert len(range_calls)-prior_range==(0 if warm else 1),(label,range_calls)
                    print(f"LOCAL_CONTEXT {label}: {len(range_calls)-prior_range} range scans",flush=True)
                if marker_candidate:
                    observed=marker_calls[prior_marker:]
                    if label.startswith("local"):
                        name="st_local_markers_restore" if label in ("local-scale","local-repeat") else "st_local_markers_draw"
                        assert observed==[name],(label,observed)
                        count=p.memory[6,0xd000]
                        assert 1<=count<=39,(label,count)
                        for slot in range(1,count+1):
                            start=0xd001+4*(slot-1)
                            raw=bytes(p.memory[6,start:start+4])
                            addr=0xfe00+slot*4
                            assert raw==bytes(p.memory[addr:addr+4]),(label,slot,raw)
                            assert raw[0]>0 and raw[1]>0 and 240<=raw[2]<=244 and raw[3]<=3,(label,slot,raw)
                        assert all(p.memory[0xfe00+slot*4]==0 for slot in range(count+1,40)),(label,count)
                    else:assert not observed,(label,observed)
                if dma_candidate:
                    observed=transfers[prior:]
                    count=3 if label in ("local-scale","local-repeat") else 0
                    entered=attempts[prior_attempt:]
                    assert len(entered)==(1 if count else 0),(label,entered,observed)
                    assert len(observed)==count,(label,entered,chunks[prior_chunk:],observed)
                    assert all(144<=ly<=148 and svbk==4 and vbk==1 and idle==0x80
                               for ly,svbk,vbk,idle,blocks in observed),(label,entered,observed)
                    if count:
                        assert [entry[4] for entry in observed]==[64,64,106],(label,observed)
                        assert 144<=observed[-1][0]<=145,(label,"long transfer started too late",observed)
                    assert (p.memory[0xff70]&7)<=1,(label,"stack bank not restored")
                    assert p.memory[0xff55]&0x80,(label,"DMA left active")
                if guards is not None:
                    assert protected_wram(p,marker_tail)==guards,(label,"unrelated WRAM or reserved tail changed")
                if label.startswith("local") and target:
                    assert local_rows(p)[1].startswith("T: "+target+" "),local_rows(p)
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
                if marker_enabled:
                    p.memory[6,0xd000]=0xff
                    p.memory[6,0xd001]=0xff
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
        new=exercise(candidate,initial,target,expected,dma_candidate="--dma" in sys.argv,marker_candidate="--markers" in sys.argv,context_candidate="--context" in sys.argv)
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
                elif "--redraw" in sys.argv:
                    assert a<=b+1,(fixture,label,a,b)
                    if label in ("local-scale","local-repeat"):
                        warm_fast.append(a);warm_slow.append(b)
                elif "--coalesced-dma" in sys.argv:
                    assert a<=b+1,(fixture,label,a,b)
                    if label in ("local-scale","local-repeat"):
                        warm_fast.append(a);warm_slow.append(b)
                elif "--dma" in sys.argv:
                    if label in ("local-direct","local-invalidated"):assert a<=b+1,(fixture,label,a,b)
                    else:assert a<=b-3,(fixture,label,a,b)
                elif "--cache" in sys.argv:
                    if label in ("local-direct","local-invalidated"):assert a<=b+4,(fixture,label,a,b)
                    else:assert a<=b-5,(fixture,label,a,b)
                else:assert a<=b+1,(fixture,label,a,b)
    print(f"LOCAL_LATENCY entry mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f "
          f"({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms), "
          f"max {max(fast)}f vs {max(slow)}f",flush=True)
    if "--markers" in sys.argv or "--redraw" in sys.argv or "--coalesced-dma" in sys.argv:
        assert len(warm_fast)==len(warm_slow)==12
        print(f"LOCAL_WARM {statistics.mean(warm_fast):.2f}f vs {statistics.mean(warm_slow):.2f}f",flush=True)
        assert sum(warm_fast)<sum(warm_slow),(warm_fast,warm_slow)
    if "--markers" not in sys.argv:assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: exact full map, native pixels and OAM; six read-only fixtures; faster normal-speed local entries")
    if "--dma" in sys.argv:print("PASS: three guarded early-VBlank direct bank-4 DMA chunks on every warm opening, exact mapped patterns and untouched unrelated WRAM/SRAM")

if __name__=="__main__":main()
