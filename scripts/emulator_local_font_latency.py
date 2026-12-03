#!/usr/bin/env python3
"""Native A/B of the aligned local chart ROM font GDMA path."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_latency_test import FPS
from emulator_local_chart_latency import page, state, transition, local_rows, protected_wram
from profile_startup import symbols

def glyph_patterns(p):
    unsigned=p.memory[0xff40]&0x10
    result=[]
    for tile in range(96,217):
        addr=0x8000+16*tile if unsigned else 0x9000+16*(tile if tile<128 else tile-256)
        result.append(bytes(p.memory[0,addr:addr+16]))
    return b"".join(result)

def exercise(rom,initial,target,expected=None,candidate=False):
    with TemporaryDirectory(prefix="starport-local-font-") as tmp:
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
            marker_tail=157 if "st_local_markers_restore" in symbols(rom.with_suffix(".noi")) else 0
            guards=protected_wram(p,marker_tail)
            out=[]
            calls=[]
            if candidate:
                names=symbols(rom.with_suffix(".noi"))
                for name in ("st_local_thin_tiles","st_local_medium_tiles"):
                    bank,addr=names[name]
                    assert bank==21 and addr%16==0,(name,bank,addr)
                assert names["st_local_medium_tiles"][1]==names["st_local_thin_tiles"][1]+1520, "coalescing needs actual adjacent ROM glyphs"
                bank,addr=names["st_local_font_dma_transfer"]
                assert bank==21
                def hook(_):
                    calls.append((p.memory[0xff44],p.memory[0xff4f]&1,p.memory[0xff70]&7,
                                  p.memory[0xff55]&0x80))
                p.hook_register(bank,addr,hook,None)
            def step(key,label):
                index=len(out)
                want=None if expected is None else expected[index][1]
                prior=len(calls)
                timing=transition(p,key,label,want)
                local=label.startswith("local")
                glyphs=glyph_patterns(p) if local else b""
                if candidate:
                    seen=calls[prior:]
                    expected_count=1 if "--hybrid" in sys.argv else 2
                    assert len(seen)==(expected_count if local else 0),(label,seen)
                    assert all(144<=ly<=148 and vbk==0 and svbk<=1 and idle==0x80
                               for ly,vbk,svbk,idle in seen),(label,seen)
                    if local:assert 144<=seen[-1][0]<=146,(label,"long transfer entered too late",seen)
                    assert (p.memory[0xff70]&7)<=1,(label,"stack bank not restored")
                    assert p.memory[0xff55]&0x80,(label,"DMA left active")
                if local and target:
                    assert local_rows(p)[1].startswith("Goal: "+target),local_rows(p)
                if expected is not None:
                    assert glyphs==expected[index][2],(label,"font pattern changed")
                assert protected_wram(p,marker_tail)==guards,(label,"unrelated WRAM changed")
                out.append((label,timing,glyphs))
            step("b","local-direct")
            step("start","galaxy")
            step("start","local-scale")
            step("b","hub")
            step("b","local-repeat")
            step("b","hub")
            assert cartridge(p)==before,"Read-only navigation wrote SRAM"
            return out
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast,slow=[],[]
    for fixture,target in (("--local-trade-chart",None),("--quest-navigator","Daled"),
                           ("--local-low-fuel-quest",None),("--local-edge-quest",None),
                           ("--equipment-overview",None),("--map-header-width","Gemulon")):
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected=exercise(reference,initial,target)
        old=exercise(reference,initial,target,expected)
        new=exercise(candidate,initial,target,expected,True)
        for (label,a,_),(oldlabel,b,_) in zip(new,old):
            assert label==oldlabel
            print(f"LOCAL_FONT {fixture} {label}: {a}f vs {b}f",flush=True)
            if label.startswith("local"):
                fast.append(a);slow.append(b)
                assert a<=b+1,(fixture,label,a,b)
    assert len(fast)==len(slow)==18
    print(f"LOCAL_FONT entry mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f "
          f"({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: hybrid CPU head + one guarded GDMA tail" if "--hybrid" in sys.argv else "PASS: two guarded contiguous ROM GDMA transfers",
          "121 exact glyphs, full native chart output, OAM, SRAM and WRAM guards; aggregate speedup")
if __name__=="__main__":main()
