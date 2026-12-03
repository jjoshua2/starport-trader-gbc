#!/usr/bin/env python3
"""Compare exact chart cursor frames against the original formatter."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import page, state, transition, local_rows, protected_wram
from emulator_latency_test import FPS
from profile_startup import symbols

def run(rom,initial,expected=None):
    with TemporaryDirectory(prefix="starport-local-hud-") as tmp:
        local=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            guards=protected_wram(p,157)
            page(p,"hub")
            first=transition(p,"b","local-direct",None if expected is None else expected[0])
            initial_state=state(p)
            # Time the actual footer routine with non-instrumenting ROM
            # hooks in addition to complete controller-to-pixel frames.
            names=symbols(rom.with_suffix(".noi"))
            starts=[];durations=[];palette_count=[0]
            def enter(_):
                starts.append(p._cycles())
                palette_count[0]=0
            def palette(_):
                if len(starts)>len(durations):
                    palette_count[0]+=1
                    if palette_count[0]==3:
                        durations.append(p._cycles()-starts[-1])
            for name,cb in (("st_move_local_target",enter),("st_ui_color_row",palette)):
                bank,addr=names[name]
                p.hook_register(bank,addr,cb,None)
            snapshots=[first];frames=[];costs=[]
            old=initial_state
            for index,key in enumerate(("down","down","up","up","down","up")):
                prior=len(durations)
                timing=transition(p,key,"local-cursor",None if expected is None else expected[index+1])
                actual=state(p)
                snapshots.append(actual)
                if actual!=old:
                    assert len(durations)==prior+1,(key,local_rows(p),durations)
                    frames.append(timing if expected is not None else 0)
                    costs.append(durations[-1])
                old=actual
                assert protected_wram(p,157)==guards
            assert len(starts)==len(durations), (starts,durations)
            assert cartridge(p)==before
            return snapshots,frames,costs
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast_frames=[];slow_frames=[];fast_cycles=[];slow_cycles=[]
    for fixture in ("--local-trade-chart","--quest-navigator","--local-low-fuel-quest",
                    "--local-edge-quest","--equipment-overview","--map-header-width"):
        initial=subprocess.check_output([planner.resolve(),fixture])
        snapshots,_,_=run(reference,initial)
        _,old,old_cycles=run(reference,initial,snapshots)
        _,new,new_cycles=run(candidate,initial,snapshots)
        assert len(new)==len(old)==len(new_cycles)==len(old_cycles),(fixture,new,old)
        assert all(a<=b+1 for a,b in zip(new,old)),(fixture,new,old)
        fast_frames.extend(new);slow_frames.extend(old)
        fast_cycles.extend(new_cycles);slow_cycles.extend(old_cycles)
        print(f"LOCAL_HUD {fixture}: {len(new)} changed cursor states, {new}f vs {old}f",flush=True)
    assert len(fast_frames)>=6
    print(f"LOCAL_HUD cursor mean {statistics.mean(fast_frames):.2f}f vs {statistics.mean(slow_frames):.2f}f; "
          f"footer {statistics.mean(fast_cycles)/4194304*1000:.2f}ms vs {statistics.mean(slow_cycles)/4194304*1000:.2f}ms",flush=True)
    assert sum(fast_frames)<=sum(slow_frames)
    assert sum(fast_cycles)<sum(slow_cycles)
    print("PASS: exact changed cursor pixels, tile maps, patterns, OAM and SRAM; faster footer kernel")
if __name__=="__main__":main()
