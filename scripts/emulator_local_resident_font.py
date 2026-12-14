#!/usr/bin/env python3
"""Audit chart payloads and compare resident-font display without tile-ID assumptions."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines, open_hub_option
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import page, local_rows
from emulator_menu_clear_latency import planes, pixels
from emulator_latency_test import FPS
from profile_startup import symbols

FIXTURES=(("--local-trade-chart",None),("--quest-navigator","Daled"),
          ("--local-low-fuel-quest",None),("--local-edge-quest",None),
          ("--equipment-overview",None),("--map-header-width","Gemulon"))
HUD_ROWS=(0,1,15,16,17)
CANONICAL=Path(__file__).resolve().parent.parent/"src/ui_font_tiles.h"

def pattern(p,bank,tile):
    addr=(0x8000+tile*16 if p.memory[0xff40]&0x10
          else 0x9000+(tile if tile<128 else tile-256)*16)
    return bytes(p.memory[bank,addr:addr+16])

def canonical_thin():
    s=CANONICAL.read_text()
    m=re.search(r"\bui_font_tiles\[1520u\]\s*=\s*\{(.*?)\};",s,re.S)
    assert m,"missing canonical font"
    glyphs=bytes(map(int,re.findall(r"\d+",m[1])))
    assert len(glyphs)==1520
    return glyphs

def audit_font(p,fixture,source,expected):
    got=b"".join(pattern(p,0,t) for t in range(95))
    if got!=expected:
        differences=[i for i in range(95)
                     if got[16*i:16*i+16]!=expected[16*i:16*i+16]]
        raise AssertionError(("resident thin font overwritten",fixture,source,differences))

def audit_payload(p,fixture):
    ids=bytes(p.memory[4,0xdea0:0xdf8a])
    assert len(ids)==234
    occupied=[]
    for i,t in enumerate(ids):
        assert t==i or t==234,(fixture,i,t)
        if t!=234:
            addr=0xd000+16*i
            occupied.append(bytes(p.memory[4,addr:addr+16]))
    unique=len(set(occupied))
    assert occupied and unique<=len(occupied)
    print(f"PAYLOAD {fixture}: sparse=234 occupied={len(occupied)} "
          f"unique_occupied={unique} blank={234-len(occupied)} "
          f"packed_bytes={len(occupied)*16} dedup_bytes={unique*16}",flush=True)
    return len(occupied),unique

def snapshot(p):
    # Preserve full attribute plane and offscreen tile indices. Only the
    # explicitly remapped visible bank-0 HUD IDs are canonicalized.
    # Compare actual tile bytes per cell, including pixels behind OBJ,
    # rather than just IDs or rendered RGB.
    ids,attrs=planes(p)
    normalized=bytearray(ids)
    cells=[]
    for y in range(18):
        for x in range(20):
            i=y*32+x
            tile,attr=ids[i],attrs[i]
            cells.append(pattern(p,(attr>>3)&1,tile))
            if y in HUD_ROWS and not attr&8 and 96<=tile<=190:
                normalized[i]=tile-96
            if "--combined" in sys.argv and 2<=y<15 and 1<=x<19 and attr&8 and tile!=234:
                normalized[i]=(y-2)*18+x-1
    return (bytes(normalized),attrs,tuple(cells),pixels(p),
            p.memory[0xff40]&2,bytes(p.memory[0xfe00:0xfea0]))

def run(rom,initial,fixture,target,expected=None,resident=False):
    with TemporaryDirectory(prefix="starport-local-resident-") as tmp:
        cart=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,cart)
        cart.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(cart)
        try:
            names=symbols(rom.with_suffix(".noi"))
            assert "st_local_precache_work" in names,"need ordinary production precaching"
            assert ("st_local_font_dma_transfer" not in names)==resident
            hits=[];seals=[];transfers=[]
            if "--combined" in sys.argv:
                bank,addr=names["st_local_cache_dma_write"]
                def transfer(_):
                    transfers.append((p.register_file.A+1,p.memory[0xff44],
                                      p.memory[0xff70]&7,p.memory[0xff4f]&1))
                p.hook_register(bank,addr,transfer,None)
            for name,events in (("st_local_cache_try_dma",hits),("st_local_cache_seal",seals)):
                bank,addr=names[name]
                p.hook_register(bank,addr,lambda _,events=events:events.append(p._cycles()),None)
            press(p,"a",settle=1200);page(p,"hub")
            before=cartridge(p);thin=canonical_thin()
            if target:
                press(p,"select");press(p,"right");press(p,"select")
                assert "TRACK DESTINATION" in screen_lines(p)
                for _ in range(9):
                    if "> "+target in screen_lines(p):break
                    press(p,"down")
                else:raise AssertionError(screen_lines(p))
                press(p,"a");press(p,"b");press(p,"b");page(p,"hub")
            p.tick(360)
            assert seals,"map was not prepared during idle"
            payload=audit_payload(p,fixture) if expected is None else None
            out=[];frames=[]
            def opening(key,source):
                index=len(out)
                if resident:audit_font(p,fixture,source,thin)
                prior=len(hits)
                prior_transfer=len(transfers)
                if expected is None:
                    press(p,key,settle=100)
                    frame=0
                else:
                    p.button_press(key)
                    try:
                        for frame in range(1,61):
                            p.tick(1)
                            if frame==2:p.button_release(key)
                            assert not p.memory[0xff4d]&0x80
                            # Snapshot is meaningful only once the real
                            # header is visible and sprites enabled.
                            if (p.memory[0xff40]&2 and
                                local_rows(p)[0].startswith("NAV / LOCAL") and
                                snapshot(p)==expected[index]):break
                        else:raise AssertionError((fixture,source,"no exact completed frame",local_rows(p)[:2]))
                    finally:p.button_release(key)
                    p.tick(100)
                page(p,"local-direct")
                raw=p.memory[0,0x9804]
                assert raw==(ord("/")-32)+(0 if resident else 96),(fixture,source,raw)
                if resident:audit_font(p,fixture,"local",thin)
                if target:assert local_rows(p)[1].startswith("T: "+target+" "),local_rows(p)
                actual=snapshot(p)
                if expected is not None:assert actual==expected[index],(fixture,source)
                assert len(hits)==prior+1,(fixture,source,"prepared raster was not used")
                if "--combined" in sys.argv:
                    seen=transfers[prior_transfer:]
                    if resident:
                        ids=bytes(p.memory[4,0xdea0:0xdf8a])
                        dynamic=[tile for tile in ids if tile<234]
                        assert dynamic==list(range(len(dynamic))) and len(dynamic)<=106,(fixture,source,dynamic)
                        assert len(seen)==1,(fixture,source,seen)
                        n,ly,bank,vbk=seen[0]
                        assert n==len(dynamic) and bank==4 and vbk==1,(fixture,source,seen)
                        assert 144<=ly<=(145 if n>64 else 148),(fixture,source,seen)
                    else:assert [n for n,*_ in seen]==[64,64,106],(fixture,source,seen)
                out.append(actual);frames.append(frame)
            opening("b","first hub")
            press(p,"start",settle=100);page(p,"galaxy")
            opening("start","galaxy")
            press(p,"b",settle=100);page(p,"hub")
            opening("b","repeat hub")
            press(p,"b",settle=100);page(p,"hub")
            # Exercise ordinary legal predecessor pages, not fabricated
            # memory or tile maps. The hub restores its art before opening.
            if fixture=="--local-trade-chart":
                for label in ("MARKET","BANK","SHIPYARD","SERVICE SHIP"):
                    open_hub_option(p,label)
                    if resident:audit_font(p,fixture,label,thin)
                    press(p,"b",settle=100);page(p,"hub")
                    opening("b",label+" return")
                    press(p,"b",settle=100);page(p,"hub")
                press(p,"select",settle=100);page(p,"report")
                if resident:audit_font(p,fixture,"report",thin)
                press(p,"b",settle=100);page(p,"hub")
                opening("b","report return")
            assert cartridge(p)==before,"read-only navigation wrote SRAM"
            return out,frames,payload
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast=[];slow=[];payloads=[];cases=[]
    # Complete the independent baseline density audit for every case
    # before testing the new font path. Even a residency failure must
    # leave useful evidence for the alternative packing strategy.
    for fixture,target in FIXTURES:
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,_,payload=run(reference,initial,fixture,target)
        payloads.append(payload)
        cases.append((fixture,target,initial,expected))
    print(f"PAYLOAD occupied range {min(n for n,u in payloads)}..{max(n for n,u in payloads)}, "
          f"unique occupied {min(u for n,u in payloads)}..{max(u for n,u in payloads)}",flush=True)
    for fixture,target,initial,expected in cases:
        _,old,_=run(reference,initial,fixture,target,expected)
        _,new,_=run(candidate,initial,fixture,target,expected,True)
        assert len(new)==len(old) and all(a<=b+1 for a,b in zip(new,old)),(fixture,new,old)
        fast.extend(new);slow.extend(old)
        print(f"RESIDENT_FONT {fixture}: {new}f vs {old}f",flush=True)
    print(f"RESIDENT_FONT mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f "
          f"({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: reused exact resident font, exact cell patterns, attributes, native RGB/OAM and saves; faster openings")
if __name__=="__main__":main()
