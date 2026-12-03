#!/usr/bin/env python3
"""Opt-in real-ROM local chart precache benchmark, with no timing claims from host tests."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, save_and_exit_port, open_hub_option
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
        starts=[];slices=[];hits=[];seals=[];by_phase={};preparations=[];init_cycles=[];marker_calls=[];audio_cycles=[];slice_audio_gaps=[];await_audio=[]
        try:
            if preview:
                names=symbols(rom.with_suffix(".noi"))
                def hook(name,callback):
                    bank,addr=names[name];p.hook_register(bank,addr,callback,None)
                _,phase_addr=names["st_local_precache_phase"]
                def audio(_):
                    cycle=p._cycles()
                    if await_audio:
                        slice_audio_gaps.append(cycle-await_audio.pop())
                    audio_cycles[:]=[cycle]
                hook("st_audio_tick",audio)
                def begin(_):
                    assert not starts and audio_cycles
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
                    assert not await_audio
                    await_audio.append(audio_cycles[-1])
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
            # A read-only report is no longer an invalidation boundary.
            previous_seals=len(seals)
            press(p,"select");page(p,"report")
            press(p,"b");page(p,"hub")
            if preview:assert len(seals)==previous_seals
            assert cartridge(p)==before
            # A real lifecycle boundary still resets the cache. Poison
            # the old data only AFTER leaving the active career. Resume
            # and reopen before idle preparation seals the new raster.
            save_and_exit_port(p)
            after_save=cartridge(p)
            p.memory[4,0xd000]^=0xff
            p.memory[6,0xd000]=0xff
            p.memory[6,0xd001]=0xff
            before_slices=len(slices)
            before_seals=len(seals)
            press(p,"a",settle=20)
            for _ in range(80):
                try:page(p,"hub");break
                except AssertionError:p.tick(1)
            else:raise AssertionError("career resume never completed")
            if preview:
                for _ in range(12):
                    if len(slices)>before_slices and not starts:break
                    p.tick(1)
                else:raise AssertionError(("no released-key idle slice after resume",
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
                # Compare entire main-loop audio/controller cadence, not
                # just the worker's own execution. An IRQ may shift entry
                # slightly; two full VBlank intervals is a missed tick.
                assert slice_audio_gaps
                missed=sum(n>70224+2048 for n in slice_audio_gaps)
                print(f"PRECACHE full-loop after worker max {max(slice_audio_gaps)} cycles; "
                      f"missed-tick intervals {missed}",flush=True)
                assert missed==0,("idle worker lost audio/input ticks",missed,max(slice_audio_gaps))
            assert guards(p)==protected and cartridge(p)==after_save
            if preview:
                assert not starts
                print(f"PRECACHE slices={len(slices)} max_cycles={max(slices)} "
                      f"max_ms={max(slices)/4194304*1000:.2f}",flush=True)
            return out,slices
        finally:p.stop(save=False)

def market_continuity(rom,initial,expected=None,preview=False):
    """Real market controls: pause/resume partial plan; seal in market."""
    with TemporaryDirectory(prefix="starport-precache-market-") as tmp:
        local=Path(tmp)/"market.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        started=[];slices=[];inits=[];seals=[];hits=[]
        try:
            if preview:
                names=symbols(rom.with_suffix(".noi"))
                _,phase_addr=names["st_local_precache_phase"]
                def hook(name,callback):
                    bank,addr=names[name]
                    p.hook_register(bank,addr,callback,None)
                def begin(_):
                    assert not started and not p.memory[0xff4d]&0x80
                    started.append(p._cycles())
                    if p.memory[phase_addr]==0:inits.append(p._cycles())
                def end(_):
                    assert len(started)==1
                    slices.append(p._cycles()-started.pop())
                hook("st_local_precache_work",begin)
                hook("st_local_precache_slice_end",end)
                hook("st_local_cache_seal",lambda _:seals.append(p._cycles()) if started else None)
                hook("st_local_cache_try_dma",lambda _:hits.append(p._cycles()))
            # Do not wait 1200 frames on the hub: enter the market with
            # an actual incomplete plan, before the first idle seal.
            press(p,"a",settle=36)
            page(p,"hub")
            before=cartridge(p)
            protected=guards(p)
            if preview:
                assert len(inits)==1 and slices and not seals,(len(inits),len(slices),seals)
            def market():
                assert screen_lines(p)[0].startswith("MARKET"),screen_lines(p)
            def idle_progress(frames):
                old=len(slices)
                p.tick(frames)
                if preview:
                    assert len(slices)>old,"worker paused in a safe market page"
                    assert len(inits)==1,"safe menu discarded partial preparation"
            press(p,"left",settle=24)
            market()
            idle_progress(20)
            # Return to the port while the cache is still incomplete.
            if preview:assert not seals
            press(p,"b",settle=24)
            page(p,"hub")
            if preview:assert len(inits)==1 and not seals
            press(p,"left",settle=24)
            market()
            if preview:assert len(inits)==1 and not seals
            assert cartridge(p)==before,"market browsing wrote the career"
            press(p,"a",settle=24)
            assert screen_lines(p)[10].startswith("Quantity:"),screen_lines(p)
            idle_progress(24)
            assert cartridge(p)==before
            # Buy the selected Water. The real autosave may pause the
            # worker, but a cargo/stock/cash change must not restart it.
            press(p,"a",settle=24)
            market()
            assert "HOLD 1/" in screen_lines(p)[0],screen_lines(p)
            p.tick(360)
            market()
            after_purchase=cartridge(p)
            assert after_purchase!=before,"legal purchase did not autosave"
            if preview:
                assert len(inits)==len(seals)==1,(len(inits),len(seals))
                assert not started
            # Both the first opening and an opening after another market
            # visit must hit the already sealed raster. Exact reference
            # tile maps, native RGB and OAM still govern timing.
            if preview:prior=len(hits)
            press(p,"b",settle=24)
            page(p,"hub")
            first=transition(p,"b","local-direct",None if expected is None else expected[0])
            if preview:assert len(hits)==prior+1
            press(p,"b",settle=100)
            page(p,"hub")
            press(p,"left",settle=40)
            market()
            press(p,"b",settle=40)
            page(p,"hub")
            second=transition(p,"b","local-repeat",None if expected is None else expected[1])
            assert cartridge(p)==after_purchase,"read-only chart or menu changed SRAM"
            assert guards(p)==protected
            if preview:
                assert len(inits)==len(seals)==1 and len(hits)==prior+2
                assert max(slices)<70224,("market worker exceeds one frame",max(slices))
                assert after_purchase==expected[2],"purchase SRAM differs from reference"
                print(f"PASS: one uninterrupted market/hub/quantity plan, legal purchase and autosave; "
                      f"first/repeat {first}/{second}f, max idle {max(slices)} cycles",flush=True)
            return first,second,after_purchase
        finally:p.stop(save=False)

def planet_continuity(rom,initial,expected=None,preview=False,*,rebuild=False):
    """Keep a partial plan through banking, report and service browsing;
    invalidate only after real refueling changes the map's reachability.
    Test both immediate fallback and rebuilding while still in shipyard."""
    with TemporaryDirectory(prefix="starport-precache-planet-") as tmp:
        local=Path(tmp)/"planet.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        started=[];slices=[];inits=[];seals=[];hits=[];audio_cycles=[];gaps=[];await_audio=[]
        try:
            if preview:
                names=symbols(rom.with_suffix(".noi"))
                _,phase_addr=names["st_local_precache_phase"]
                def hook(name,callback):
                    bank,addr=names[name];p.hook_register(bank,addr,callback,None)
                def audio(_):
                    cycle=p._cycles()
                    if await_audio:gaps.append(cycle-await_audio.pop())
                    audio_cycles[:]=[cycle]
                hook("st_audio_tick",audio)
                def begin(_):
                    assert not started and audio_cycles and not p.memory[0xff4d]&0x80
                    started.append(p._cycles())
                    if p.memory[phase_addr]==0:inits.append(p._cycles())
                def end(_):
                    assert len(started)==1
                    slices.append(p._cycles()-started.pop())
                    assert not await_audio
                    await_audio.append(audio_cycles[-1])
                hook("st_local_precache_work",begin)
                hook("st_local_precache_slice_end",end)
                hook("st_local_cache_seal",lambda _:seals.append(p._cycles()) if started else None)
                hook("st_local_cache_try_dma",lambda _:hits.append(p._cycles()))
            press(p,"a",settle=30);page(p,"hub")
            protected=guards(p)
            if preview:assert len(inits)==1 and slices and not seals
            # From default MARKET focus, wrap through CAREER to BANK.
            press(p,"up",settle=8);press(p,"up",settle=8);press(p,"a",settle=24)
            assert screen_lines(p)[8].startswith("Credits:"),screen_lines(p)
            old=len(slices);p.tick(20)
            if preview:assert len(slices)>old and len(inits)==1 and not seals
            press(p,"a",settle=24)
            assert screen_lines(p)[9].split()==["Debt:", "500"],screen_lines(p)
            press(p,"select",settle=24)
            assert screen_lines(p)[9].split()==["Debt:", "0"],screen_lines(p)
            # The pending autosave countdown must not starve the worker.
            p.tick(360)
            bank_save=cartridge(p)
            if preview:assert len(inits)==len(seals)==1 and not started
            press(p,"b",settle=24);page(p,"hub")
            press(p,"select",settle=24);page(p,"report")
            press(p,"right",settle=24)
            press(p,"b",settle=24);page(p,"report")
            press(p,"b",settle=24);page(p,"hub")
            assert cartridge(p)==bank_save
            first=transition(p,"b","local-direct",None if expected is None else expected[0])
            if preview:assert len(hits)==1 and len(inits)==len(seals)==1
            press(p,"b",settle=100);page(p,"hub")
            if rebuild:
                open_hub_option(p,"SHIPYARD")
                assert screen_lines(p)[2].endswith("SHIPYARD"),screen_lines(p)
                # Browsing equipment is not a chart mutation.
                press(p,"select",settle=30)
                press(p,"b",settle=30)
                assert screen_lines(p)[2].endswith("SHIPYARD"),screen_lines(p)
                if preview:assert len(inits)==len(seals)==1,"shipyard browsing discarded chart"
                press(p,"right",settle=40)
                assert screen_lines(p)[3]=="SERVICE SHIP",screen_lines(p)
            else:
                open_hub_option(p,"SERVICE SHIP")
            old_fuel=screen_lines(p)[5]
            assert old_fuel.startswith("Fuel: "),screen_lines(p)
            if preview:assert len(inits)==len(seals)==1
            press(p,"a",settle=28)
            new_fuel=screen_lines(p)[5]
            assert new_fuel.startswith("Fuel: ") and new_fuel!=old_fuel,screen_lines(p)
            if preview:assert len(inits)==2 and len(seals)==1,(inits,seals)
            press(p,"b",settle=24)
            if rebuild:
                assert screen_lines(p)[2].endswith("SHIPYARD"),screen_lines(p)
                # Service returned to shipyard. The changed fuel key
                # must be prepared here, not after opening navigation.
                before_work=len(slices)
                if preview:assert len(inits)==2 and len(seals)==1,(inits,seals)
                p.tick(360)
                if preview:
                    assert len(slices)>before_work and len(inits)==len(seals)==2,(
                        "no completed post-refuel plan in shipyard",len(inits),len(seals),len(slices)-before_work)
                    assert len(hits)==1,"unexpected map publication during preparation"
                assert screen_lines(p)[2].endswith("SHIPYARD"),screen_lines(p)
                press(p,"b",settle=24)
            page(p,"hub")
            changed=transition(p,"b","local-refueled" if rebuild else "local-interrupted",
                               None if expected is None else expected[1])
            if preview:
                assert len(hits)==(2 if rebuild else 1),("wrong post-refuel cache path",rebuild,hits)
                if rebuild:
                    assert changed<=first+1,(first,changed,"prepared refueled opening regressed")
                    from emulator_local_chart_latency import local_rows
                    fuel=new_fuel.split()[-1]
                    assert local_rows(p)[0].endswith(fuel+"pc"),local_rows(p)
            p.tick(360)
            fuel_save=cartridge(p)
            assert fuel_save!=bank_save
            assert guards(p)==protected
            if preview:
                assert not started and max(slices)<60000
                assert gaps and max(gaps)<=70224+2048,("port-loop worker lost audio/input tick",max(gaps,default=0))
                assert (bank_save,fuel_save)==expected[2:]
                print(f"PASS: bank/report/shipyard continuity, real fuel invalidation and exact saves; "
                      f"{'warm/rebuilt' if rebuild else 'warm/cold'} {first}/{changed}f; "
                      f"max worker {max(slices)} cycles, max tick gap {max(gaps)}",flush=True)
            return first,changed,bank_save,fuel_save
        finally:p.stop(save=False)

def arrival_continuity(rom,initial,expected=None,preview=False):
    """Begin only after the resolved quiet voyage's save is committed."""
    with TemporaryDirectory(prefix="starport-precache-arrival-") as tmp:
        local=Path(tmp)/"arrival.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        starts=[];slices=[];arriving=[];hits=[];seals=[]
        try:
            if preview:
                names=symbols(rom.with_suffix(".noi"))
                _,phase_addr=names["st_local_precache_phase"]
                def hook(name,callback):
                    bank,addr=names[name];p.hook_register(bank,addr,callback,None)
                def begin(_):
                    assert not starts and not p.memory[0xff4d]&0x80
                    starts.append(p._cycles())
                    if screen_lines(p)[14]=="ARRIVING AT":
                        phase=p.memory[phase_addr]
                        assert phase in (0,1),phase
                        arriving.append(phase)
                def end(_):
                    assert len(starts)==1
                    slices.append(p._cycles()-starts.pop())
                hook("st_local_precache_work",begin)
                hook("st_local_precache_slice_end",end)
                hook("st_local_cache_try_dma",lambda _:hits.append(p._cycles()))
                hook("st_local_cache_seal",lambda _:seals.append(p._cycles()) if starts else None)
            press(p,"a",settle=1200);page(p,"hub")
            before=cartridge(p);home=screen_lines(p)[1]
            protected=guards(p)
            press(p,"right",settle=80);page(p,"galaxy")
            press(p,"a",settle=40)
            assert screen_lines(p)[3].startswith("Target:"),screen_lines(p)
            press(p,"a",settle=150);page(p,"hub")
            assert screen_lines(p)[1]!=home and cartridge(p)!=before
            if preview:assert arriving and 0 in arriving,(arriving,slices)
            p.tick(360)
            after=cartridge(p)
            first=transition(p,"b","local-direct",None if expected is None else expected[0])
            assert cartridge(p)==after and guards(p)==protected
            if preview:
                assert len(hits)==1 and not starts and max(slices)<60000
                assert after==expected[1]
                print(f"PASS: {len(arriving)} bounded arrival slices, no stale destination or save writes; "
                      f"prepared opening {first}f",flush=True)
            return first,after
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    assert "st_local_precache_work" in symbols(candidate.with_suffix(".noi")), "production ROM lacks worker"
    assert "st_local_precache_work" not in symbols(reference.with_suffix(".noi")), "synchronous control unexpectedly has worker"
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
    assert max(budgets)<60000,("idle work exceeds safe remaining-frame budget",max(budgets))
    print("PASS: first-opening gain, exact native output, interrupted fallback and bounded idle work")
    initial=subprocess.check_output([planner.resolve(),"--compact-stock"])
    market_expected=market_continuity(reference,initial)
    market_continuity(candidate,initial,market_expected,True)
    initial=subprocess.check_output([planner.resolve(),"--local-low-fuel-quest"])
    expected=planet_continuity(reference,initial)
    planet_continuity(candidate,initial,expected,True)
    rebuilt=planet_continuity(reference,initial,rebuild=True)
    planet_continuity(candidate,initial,rebuilt,True,rebuild=True)
    initial=subprocess.check_output([planner.resolve(),"--autosave-quiet-voyage"])
    expected=arrival_continuity(reference,initial)
    arrival_continuity(candidate,initial,expected,True)
if __name__=="__main__":main()
