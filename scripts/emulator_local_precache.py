#!/usr/bin/env python3
"""Opt-in real-ROM local chart precache benchmark, with no timing claims from host tests."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import page, state, transition
from emulator_latency_test import FPS
from profile_startup import symbols

def guards(p):
    def read(bank,start):
        return bytes(p.memory[bank,start:0xdfff])+bytes([p.memory[bank,0xdfff]])
    assert p.memory[0xff70]&7<=1
    return tuple(read(b,0xd000) for b in (2,7))+(read(4,0xd000+4007),read(6,0xd000+157))

def run(rom,initial,target,expected=None,preview=False):
    with TemporaryDirectory(prefix="starport-precache-") as tmp:
        local=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        starts=[];slices=[];hits=[];seals=[];by_phase={};preparations=[];init_cycles=[];marker_calls=[]
        try:
            if preview:
                names=symbols(rom.with_suffix(".noi"))
                def hook(name,callback):
                    bank,addr=names[name];p.hook_register(bank,addr,callback,None)
                _,phase_addr=names["st_local_precache_phase"]
                def begin(_):
                    assert not starts
                    assert not p.memory[0xff4d]&0x80
                    phase=p.memory[phase_addr]
                    cycle=p._cycles()
                    if phase==0:init_cycles[:]=[cycle]
                    starts.append((cycle,phase))
                def end(_):
                    assert len(starts)==1
                    cycle,phase=starts.pop()
                    elapsed=p._cycles()-cycle
                    slices.append(elapsed)
                    by_phase.setdefault(phase,[]).append(elapsed)
                def report_phases():
                    names_by_phase=("init","range","arrow","ring","project","label","base","arrows","points","text","publish","markers-init","markers")
                    for phase,cycles in sorted(by_phase.items()):
                        print(f"PRECACHE_PHASE {names_by_phase[phase]}: {len(cycles)} slices max {max(cycles)} cycles",flush=True)
                hook("st_local_precache_work",begin)
                hook("st_local_precache_slice_end",end)
                hook("st_local_cache_try_dma",lambda _:hits.append(p._cycles()))
                for name in ("st_local_markers_draw","st_local_markers_restore"):
                    hook(name,lambda _,name=name:marker_calls.append(name))
                def seal(_):
                    cycle=p._cycles()
                    seals.append(cycle)
                    # Only count cache seals performed by the idle worker,
                    # not the ordinary synchronous fallback.
                    if starts and init_cycles:
                        preparations.append(cycle-init_cycles[-1])
                hook("st_local_cache_seal",seal)
            press(p,"a",settle=1200)
            before=cartridge(p);protected=guards(p)
            if target:
                press(p,"select");press(p,"right");press(p,"select")
                assert "TRACK DESTINATION" in screen_lines(p)
                for _ in range(9):
                    if "> "+target in screen_lines(p):break
                    press(p,"down")
                else:raise AssertionError(screen_lines(p))
                press(p,"a");press(p,"b");press(p,"b")
            page(p,"hub")
            # Give the idle worker time, never open the map to prime it.
            # This integration adds CPU-only sprite admission. Measure
            # the actual init-to-seal time, with a separate six-second
            # ceiling; the first-open and per-slice gates are unchanged.
            p.tick(360)
            if preview:
                report_phases()
                assert slices and seals and preparations and not starts,(len(slices),len(seals),starts)
                assert preparations[-1] <= 360*70224, ("preparation readiness exceeded six seconds",preparations[-1])
                print(f"PRECACHE ready latest={preparations[-1]/70224:.2f} frames "
                      f"({preparations[-1]/4194304*1000:.1f}ms), "
                      f"all={[round(v/70224,2) for v in preparations]}",flush=True)
                prior=len(hits)
                assert not marker_calls,"idle preparation touched the live sprite renderer"
            out=[]
            def step(key,label):
                idx=len(out)
                out.append(transition(p,key,label,None if expected is None else expected[idx]))
            step("b","local-direct")
            if preview:
                assert len(hits)==prior+1,"first opening did not use prepared raster"
                assert marker_calls==["st_local_markers_restore"],marker_calls
                count=p.memory[6,0xd000]
                assert 1<=count<=39,count
                for slot in range(1,count+1):
                    addr=0xd001+4*(slot-1)
                    oam=0xfe00+4*slot
                    assert bytes(p.memory[6,addr:addr+4])==bytes(p.memory[oam:oam+4]),slot
            step("b","hub")
            step("b","local-repeat")
            step("b","hub")
            # Read-only report invalidates. Poison the old raster after
            # returning to report; next idle preparation must rebuild it.
            press(p,"select")
            p.memory[4,0xd000]^=0xff
            p.memory[6,0xd000]=0xff
            p.memory[6,0xd001]=0xff
            # Release B and reopen while the new plan is incomplete.
            # A rendered footer can appear before the frame's input
            # loop resumes, so don't re-press B until a released-key
            # iteration has actually executed. The preview worker only
            # starts after such an iteration; a completed first slice
            # is positive evidence of both release and partial work.
            before_slices=len(slices)
            before_seals=len(seals)
            press(p,"b",settle=1)
            for _ in range(80):
                try:page(p,"hub");break
                except AssertionError:p.tick(1)
            else:raise AssertionError("report return never completed")
            if preview:
                for _ in range(12):
                    if len(slices)>before_slices and not starts:break
                    p.tick(1)
                else:raise AssertionError(("no released-key idle slice after report",
                                           len(slices)-before_slices,starts))
                assert len(seals)==before_seals,"interruption must precede cache seal"
                assert max(slices)<70224,("idle slice exceeds one frame",max(slices),{k:max(v) for k,v in by_phase.items()})
                prior_hits=len(hits)
            else:
                # One complete no-key iteration in the synchronous
                # reference; the controller is sampled each VBlank.
                p.tick(2)
            step("b","local-interrupted")
            if preview:
                assert len(hits)==prior_hits,"partial cache must take synchronous fallback"
                assert marker_calls==["st_local_markers_restore","st_local_markers_restore","st_local_markers_draw"],marker_calls
            assert guards(p)==protected and cartridge(p)==before
            if preview:
                assert not starts
                print(f"PRECACHE slices={len(slices)} max_cycles={max(slices)} "
                      f"max_ms={max(slices)/4194304*1000:.2f}",flush=True)
            return out,slices
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    results=[];budgets=[]
    for fixture,target in (("--local-trade-chart",None),("--quest-navigator","Daled"),
                           ("--local-edge-quest",None),("--local-low-fuel-quest",None),
                           ("--equipment-overview",None),("--map-header-width","Gemulon")):
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,_=run(reference,initial,target)
        old,_=run(reference,initial,target,expected)
        new,slices=run(candidate,initial,target,expected,True)
        budgets.extend(slices)
        print(f"PRECACHE {fixture}: first {new[0]}f vs {old[0]}f, "
              f"repeat {new[2]}f vs {old[2]}f, interrupted {new[4]}f vs {old[4]}f",flush=True)
        results.append((new,old))
    print("PRECACHE mean first",statistics.mean(a[0] for a,b in results),
          "vs",statistics.mean(b[0] for a,b in results),"frames",flush=True)
    print("PRECACHE worst idle slice",max(budgets),"cycles; frame budget 70224",flush=True)
    assert all(a[0]<=b[0]-5 and a[2]<=b[2]+1 and a[4]<=b[4]+1 for a,b in results),results
    # Not a soft metric: do not adopt work that consumes a full input frame.
    assert max(budgets)<70224,budgets
    print("PASS: first-opening gain, exact native output, interrupted fallback and bounded idle work")
if __name__=="__main__":main()
