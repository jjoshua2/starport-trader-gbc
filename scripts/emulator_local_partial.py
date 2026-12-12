#!/usr/bin/env python3
"""Native A/B at real checkpoints already retained by the idle chart worker."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import page, state, transition
from emulator_local_precache import guards
from emulator_latency_test import FPS
from profile_startup import symbols

# Meta is private. Count actual finished publication slices instead of
# duplicating its byte offsets. PREP_BASE=6, PREP_PUBLISH=10, marker
# preparation follows the 13th completed row. Every row publishes 6/6/6
# tiles. Sample only between completed worker calls.
BASE, PUBLISH, ROWS = 6, 10, 13


class CheckpointDrift(Exception):
    """Controller input reached the renderer at a different real idle boundary."""


def exercise_once(rom, initial, target, checkpoint, expected=None, candidate=False,
                  poison=False, *, batch=0, request_batch=0, hold=2):
    with TemporaryDirectory(prefix="starport-partial-map-") as tmp:
        local=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        active=[];publishes=[];seals=[];entered=[];render=[]
        try:
            names=symbols(rom.with_suffix(".noi"))
            assert ("st_local_precache_take_plan" in names)==candidate
            _,phase_addr=names["st_local_precache_phase"]
            def hook(name,callback):
                bank,addr=names[name];p.hook_register(bank,addr,callback,None)
            def begin(_):
                assert not active and not p.memory[0xff4d]&0x80
                phase=p.memory[phase_addr]
                if phase==0:
                    publishes.clear();seals.clear()
                active.append(phase)
            def end(_):
                assert len(active)==1
                if active.pop()==PUBLISH:publishes.append(1)
            def draw(_):
                assert not active
                entered.append((p.memory[phase_addr],len(publishes)//3,bool(seals),len(publishes)%3))
                render.append({"strips":0,"range":0,"project":0,"labels":0,"ring":0})
            def count(name):
                def f(_):
                    if render:render[-1][name]+=1
                return f
            hook("st_local_precache_work",begin)
            hook("st_local_precache_slice_end",end)
            hook("st_local_cache_seal",lambda _:seals.append(1) if active else None)
            hook("st_draw_local_chart",draw)
            for name,key in (("st_local_raster_strip","strips"),
                ("st_map_reachable_set","range"),("st_local_raster_project","project"),
                ("st_local_raster_labels","labels"),("st_local_raster_ring","ring")):
                hook(name,count(key))
            if hold==2:
                press(p,"a",settle=16 if checkpoint<0 else 30)
            else:
                # Holding Continue through the return to port delays idle
                # work without changing the career, selection or chart.
                p.button_press("a")
                p.tick(hold)
                p.button_release("a")
                p.tick()
            for _ in range(80):
                try:page(p,"hub");break
                except AssertionError:p.tick(1)
            else:raise AssertionError("resume did not reach hub")
            if target:
                press(p,"select",settle=40);press(p,"right",settle=40)
                press(p,"select",settle=40)
                assert "TRACK DESTINATION" in screen_lines(p),screen_lines(p)
                for _ in range(9):
                    if "> "+target in screen_lines(p):break
                    press(p,"down",settle=20)
                else:raise AssertionError(screen_lines(p))
                press(p,"a",settle=20);press(p,"b",settle=25);press(p,"b",settle=25)
                page(p,"hub")
            before=cartridge(p);protected=guards(p)
            for _ in range(360):
                phase=p.memory[phase_addr]
                done=len(publishes)//3
                if not active and not seals:
                    if checkpoint<0 and 0<phase<BASE:break
                    if (checkpoint>=0 and phase>=BASE and done==checkpoint
                        and len(publishes)%3==request_batch and (not batch or phase==PUBLISH)):
                        break
                if seals or (checkpoint>=0 and done>checkpoint):
                    if batch:
                        raise CheckpointDrift(("request boundary passed",checkpoint,batch,request_batch,phase,done))
                    raise AssertionError(("missed incomplete checkpoint",checkpoint,phase,done,seals))
                p.tick(1)
            else:
                if batch:
                    raise CheckpointDrift(("request boundary not sampled",checkpoint,batch,request_batch,phase,done))
                raise AssertionError(("checkpoint not reached",checkpoint,phase,done))
            if poison:
                # A partial context mismatch must never authorize even
                # already published rows. Make a visible prefix stale.
                p.memory[5,0xd000]^=1
                p.memory[4,0xd000]^=0xff
            measured=transition(p,"b","local-partial",None if expected is None else expected[0])
            phase,completed,ready,published_batches=entered[0]
            if batch and (ready or phase!=PUBLISH or completed!=checkpoint or published_batches!=batch):
                # A frame can already have sampled input before PyBoy
                # returns from tick(). Require the EXACT renderer-entry
                # checkpoint, but replay with the request one slice
                # earlier rather than mistake input sampling for a bug.
                raise CheckpointDrift(("actual renderer entry",phase,completed,published_batches,ready,
                                       "wanted",checkpoint,batch,"requested",request_batch))
            assert not ready,(phase,completed)
            if checkpoint<0:assert phase<BASE and completed==0,(phase,completed)
            else:
                assert phase>=BASE and completed==checkpoint and published_batches==batch,(phase,completed,checkpoint,published_batches,batch)
                if batch:assert phase==PUBLISH,(phase,batch)
            first=state(p)
            # For packed variants, all dynamic IDs must be dense and
            # ordered after synchronous completion. Exact visible pixel
            # parity alone could miss a leaked incomplete-prefix gap.
            if "--packed" in sys.argv:
                ids=bytes(p.memory[4,0xdea0:0xdf8a])
                dynamic=[tile for tile in ids if tile<234]
                assert dynamic==list(range(len(dynamic))),(checkpoint,batch,dynamic)
                payload=bytes(p.memory[4,0xd000:0xd000+16*len(dynamic)])
                packed_state=(ids,payload)
            else:packed_state=()
            counters=dict(render[0])
            reused=candidate and checkpoint>=0 and not poison
            assert counters["strips"]==(ROWS-completed if reused else ROWS),counters
            for key in ("range","project","labels","ring"):
                assert counters[key]==(0 if reused else 1),(key,counters)
            assert cartridge(p)==before and guards(p)==protected
            # A synchronous completion must seal the same cache and
            # support a normal warm return; no partial plan survives it.
            press(p,"b",settle=100);page(p,"hub")
            repeated=transition(p,"b","local-repeat",first)
            assert render[-1]["strips"]==0,render[-1]
            assert cartridge(p)==before and guards(p)==protected
            return (first,before,packed_state),measured,repeated,counters
        finally:p.stop(save=False)


def exercise(rom, initial, target, checkpoint, expected=None, candidate=False, poison=False, *, batch=0):
    # A frame boundary can fall between the joypad poll and idle work.
    # If adjacent B requests straddle the requested batch, shift the
    # first idle tick by holding Continue through resume. Still require
    # the exact renderer-entry checkpoint. Never retry a failed assertion.
    requests=(batch,batch-1) if batch else (0,)
    drift=[]
    for hold in ((2,32,33,34) if batch else (2,)):
        for request in requests:
            try:
                return exercise_once(rom,initial,target,checkpoint,expected,candidate,poison,
                                     batch=batch,request_batch=request,hold=hold)
            except CheckpointDrift as e:
                drift.append((hold,e.args))
                print(f"PARTIAL checkpoint replay (Continue held {hold}f) {e}",flush=True)
    raise AssertionError(("could not reach exact mid-publication entry",checkpoint,batch,drift))


def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    cases=(("--local-trade-chart",None,-1,False),
           ("--local-trade-chart",None,0,False),
           ("--local-trade-chart",None,6,False),
           ("--local-trade-chart",None,12,False),
           ("--local-trade-chart",None,13,False),
           ("--local-trade-chart",None,6,True),
           ("--equipment-overview",None,6,False),
           ("--equipment-overview",None,12,False),
           ("--map-header-width","Gemulon",6,False),
           ("--map-header-width","Gemulon",12,False))
    cases=tuple((*case,0) for case in cases)
    if "--packed" in sys.argv:
        cases+=tuple((fixture,target,row,False,batch)
                     for fixture,target in (("--local-trade-chart",None),
                                            ("--map-header-width","Gemulon"))
                     for row in (0,6,12) for batch in (1,2))
    fast=[];slow=[];late_fast=[];late_slow=[]
    for fixture,target,checkpoint,poison,batch in cases:
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,_,_,_=exercise(reference,initial,target,checkpoint,poison=poison,batch=batch)
        old,b,warm_old,_=exercise(reference,initial,target,checkpoint,expected,poison=poison,batch=batch)
        new,a,warm_new,counters=exercise(candidate,initial,target,checkpoint,expected,True,poison,batch=batch)
        assert new==old==expected,(fixture,checkpoint,poison)
        print(f"PARTIAL {fixture} rows={checkpoint} batches={batch} poison={poison}: {a}f vs {b}f, "
              f"rendered {counters['strips']}/{ROWS} strips, warm {warm_new}f vs {warm_old}f",flush=True)
        assert a<=b+1 and warm_new<=warm_old+1,(fixture,checkpoint,poison,a,b,warm_new,warm_old)
        if checkpoint>=0 and not poison:
            fast.append(a);slow.append(b)
            if checkpoint>=6:late_fast.append(a);late_slow.append(b)
    print(f"PARTIAL mean geometry-ready {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f; "
          f"half-or-later {statistics.mean(late_fast):.2f}f vs {statistics.mean(late_slow):.2f}f "
          f"({statistics.mean(late_fast)/FPS*1000:.1f} vs {statistics.mean(late_slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow) and sum(late_fast)<sum(late_slow),(fast,slow,late_fast,late_slow)
    print("PASS: existing partial geometry and complete rows reused; incomplete/stale work falls back; exact native output and SRAM")


if __name__=="__main__":main()
