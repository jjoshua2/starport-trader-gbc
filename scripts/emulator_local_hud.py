#!/usr/bin/env python3
"""Exact same-layout A/B for direct numeric local-map HUD formatting."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import local_rows, page, state, transition
from emulator_local_packed import FIXTURES, run
from emulator_local_precache import guards
from emulator_latency_test import FPS
from profile_startup import symbols

def cursor(rom,initial,expected=None):
    with TemporaryDirectory(prefix="starport-local-hud-") as temp:
        cart=Path(temp)/"hud.gbc"
        shutil.copyfile(rom,cart)
        cart.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(cart)
        try:
            press(p,"a",settle=1200);page(p,"hub")
            p.tick(360)
            saved=cartridge(p);protected=guards(p)
            press(p,"b",settle=100);page(p,"local-direct")
            initial_state=state(p)
            cycles=[];starts=[];rows=[]
            names=symbols(rom.with_suffix(".noi"))
            def start(_):
                assert not starts
                starts.append(p._cycles())
                rows.clear()
            def palette(_):
                if starts:
                    rows.append(1)
                    if len(rows)==3:
                        cycles.append(p._cycles()-starts.pop())
            for name,callback in (("st_move_local_target",start),("st_ui_color_row",palette)):
                bank,addr=names[name]
                p.hook_register(bank,addr,callback,None)
            out=[];frames=[]
            for i,key in enumerate(("down","down","up","up")):
                old=state(p)
                want=None if expected is None else expected[i]
                result=transition(p,key,"local-cursor",want)
                new=state(p)
                assert old!=new,("expected distinct reachable destination",key,local_rows(p))
                assert guards(p)==protected and cartridge(p)==saved
                assert len(cycles)==i+1 and not starts
                if want is not None:frames.append(result)
                out.append(new)
            assert state(p)==initial_state,"cursor roundtrip changed map"
            return out,frames,cycles
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    old=[];new=[]
    for fixture,target,count in FIXTURES:
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,_=run(reference,initial,target,packed=count)
        _,a=run(reference,initial,target,expected,packed=count)
        _,b=run(candidate,initial,target,expected,packed=count)
        assert len(a)==len(b)==3 and all(y<=x+1 for x,y in zip(a,b)),(fixture,a,b)
        old.extend(a);new.extend(b)
        print(f"LOCAL_HUD {fixture}: {b}f vs {a}f",flush=True)
    initial=subprocess.check_output([planner.resolve(),"--local-trade-chart"])
    expected,_,_=cursor(reference,initial)
    _,a,old_cycles=cursor(reference,initial,expected)
    _,b,new_cycles=cursor(candidate,initial,expected)
    assert all(y<=x+1 for x,y in zip(a,b)),(a,b)
    assert sum(new_cycles)<sum(old_cycles),(new_cycles,old_cycles)
    print(f"LOCAL_HUD cursor {b}f vs {a}f; footer cycles {statistics.mean(new_cycles):.0f} vs {statistics.mean(old_cycles):.0f}",flush=True)
    print(f"LOCAL_HUD entry mean {statistics.mean(new):.2f}f vs {statistics.mean(old):.2f}f",flush=True)
    assert sum(new)+sum(b)<sum(old)+sum(a),(new,old,b,a)
    print("PASS: identical prepared map indices, mapped patterns, full attributes, native pixels/OAM, cursor roundtrip and SRAM; measurable HUD improvement")
if __name__=="__main__":main()
