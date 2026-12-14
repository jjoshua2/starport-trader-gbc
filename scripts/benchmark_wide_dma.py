#!/usr/bin/env python3
"""A/B full automatic combat entry with exact rendered pixels and SRAM."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import shutil
import subprocess
import sys

from emulator_continuous_combat import boot, press, screen_lines, raw
from emulator_defeat_test import graphical_footer

def locate_direct(rom):
    # GBDK -Wl-j emits NoICE symbol addresses with bank in high bits.
    symbols=rom.with_suffix(".noi").read_text()
    matches=re.findall(r"(?m)^DEF\s+_st_wide_dma_transfer\s+0x([0-9a-fA-F]+)",symbols)
    assert len(matches)==1, "Missing actual DMA routine link symbol"
    address=int(matches[0],16)
    assert address>>16==17 and 0x4000<=address&0xffff<0x8000,hex(address)
    data=rom.read_bytes()[17*16384:18*16384]
    header=Path("src/wide_battle_tiles.h").read_text()
    for name,size in (("wide_hulls[10][448u]",4480),("wide_fx[384u]",384)):
        section=header.split(name+"={",1)[1].split("};",1)[0]
        payload=bytes(int(x,16) for x in re.findall(r"0x([0-9a-fA-F]{2})",section))
        assert len(payload)==size
        offset=data.find(payload)
        assert offset>=0 and offset%16==0,(name,offset)
    return address>>16,address&0xffff

def measure(rom,snapshot,button,delay,hook=None):
    with TemporaryDirectory(prefix="starport-wide-dma-ab-") as temp:
        local=Path(temp)/"combat.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(snapshot)
        p=boot(local)
        calls=[]
        if hook:
            p.hook_register(*hook,lambda ctx:ctx.append(1),calls)
        try:
            press(p,"a",1200)
            assert "Battle round: 0" in screen_lines(p)
            initial=[raw(p,i) for i in range(4)]
            p.tick(delay,render=False)
            p.button_press(button)
            for frame in range(1,40):
                p.tick(1,render=False)
                if frame==2:p.button_release(button)
                assert not p.memory[0xff4d]&0x80
                rows=screen_lines(p)
                if graphical_footer(p)=="A: Stop B: Stop" and rows[2]=="Battle round: 1":
                    break
            else:raise AssertionError(("scene never completed",rows))
            # Sample the settled visual after the initial 16f motion, but
            # before the next medium-speed round can reveal.
            p.button_release(button)
            p.tick(17,render=True)
            rows=screen_lines(p)
            assert rows[2]=="Battle round: 1",rows
            image=p.screen.image.convert("RGB").tobytes()
            vram=bytes(p.memory[1,0x8800:0x8d00])
            assert [raw(p,i) for i in range(4)]==initial
            if hook:assert len(calls)>=2,("DMA path fell back",button,delay,calls)
            # Stop: exact same committed result and manual screen, no
            # pending private turn leaked through the new copy method.
            press(p,"a",100)
            assert "Battle round: 1" in screen_lines(p)
            assert graphical_footer(p)!="A: Stop B: Stop"
            press(p,"start",120)
            checkpoint=[raw(p,i) for i in range(4)]
            assert checkpoint[1:]==initial[1:]
            return frame,image,vram,rows,checkpoint,len(calls)
        finally:p.stop(save=False)

def main():
    direct,raw_rom,planner=map(Path,sys.argv[1:4])
    hook=locate_direct(direct)
    raw_times,dma_times=[],[]
    for fixture,button in (("--continuous-attack","select"),("--continuous-flee","b")):
        snapshot=subprocess.check_output([str(planner.resolve()),fixture])
        for delay in (0,3,7,19):
            ref=measure(raw_rom,snapshot,button,delay)
            got=measure(direct,snapshot,button,delay,hook)
            assert got[1:5]==ref[1:5],(fixture,delay,"DMA changed pixels, VRAM, HUD or exact checkpoint")
            assert got[0]<=ref[0]+1,(fixture,delay,ref[0],got[0])
            raw_times.append(ref[0]);dma_times.append(got[0])
            print(f"{fixture} phase {delay}: raw {ref[0]}f, DMA {got[0]}f, {got[-1]} direct transfers",flush=True)
    assert sum(dma_times)<sum(raw_times),(raw_times,dma_times,"no visible speedup")
    print(f"PASS: all 8 native scenes, identical pixels/VRAM and four SRAM banks; mean raw {sum(raw_times)/8:.2f}f, DMA {sum(dma_times)/8:.2f}f",flush=True)

if __name__=="__main__":main()
