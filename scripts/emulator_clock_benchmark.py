#!/usr/bin/env python3
"""Same production ROM configuration, same real saved careers, different clock.
Measure complete native frames or durable SRAM publication, never host time.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from collections import defaultdict
import math
import shutil
import statistics
import subprocess
import sys

import emulator_clock_policy as clock
import emulator_market_packet_latency as market
import emulator_hub_resident_latency as hub
import emulator_galaxy_visit as galaxy
import emulator_service_redraw_latency as service
import emulator_save_run_latency as save
import emulator_local_chart_latency as local
from emulator_defeat_test import boot, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import capture, transition
from emulator_latency_test import FPS
from profile_startup import symbols

results = defaultdict(list)
def sample(name, old, new, fixture):
    results[name].append((old, new))
    print(f"CLOCK_PAIR {fixture} {name}: {old}f -> {new}f ({old/FPS*1000:.1f} -> {new/FPS*1000:.1f}ms)", flush=True)

def call(fast, fn, *args, **kwargs):
    clock.EXPECT_FAST = fast
    return fn(*args, **kwargs)

def fixture(planner, name, reduced=False):
    data = bytearray(subprocess.check_output([planner.resolve(), name]))
    if reduced:
        data[8190] = 0x87
    return bytes(data)

def menu_rows(kind, name, old, new):
    assert len(old)==len(new)
    for i, ((label, full, a), (other, full2, b)) in enumerate(zip(old,new)):
        assert (label,full)==(other,full2)
        category = f"{kind}/{label}"
        if kind == "market" and not full and label.startswith("market"):
            category = "market/cursor"
        if kind == "hub" and full:
            category = "hub/resident-return"
        if kind == "service" and full:
            category = "service/repeated-action"
        sample(category,a,b,f"{name}/{i}")

def run_market(fast, normal, planner):
    # Both builds use the production direct market renderer; its existing
    # exact tests include real buy/sell/dump/cancel and committed SRAM.
    sys.argv.append("--direct")
    try:
        for name in market.FIXTURES:
            data=fixture(planner,name,True)
            expected,saved=call(False,market.exercise,normal,data,name,direct_candidate=True)
            old,old_s=call(False,market.exercise,normal,data,name,expected,direct_candidate=True)
            new,new_s=call(True,market.exercise,fast,data,name,expected,direct_candidate=True)
            assert saved==old_s==new_s,(name,"committed cartridge mismatch")
            menu_rows("market",name,old,new)
    finally:
        sys.argv.remove("--direct")

def run_hub(fast, normal, planner):
    for name in ("--dock-tech-0","--dock-tech-3","--dock-tech-7","--compact-stock","--dock-frontier-damage","--autosave-quiet-voyage"):
        data=fixture(planner,name,True)
        expected,saved=call(False,hub.exercise,normal,data,name)
        if name=="--autosave-quiet-voyage":
            actual,actual_s=call(True,hub.exercise,fast,data,name)
            assert actual==expected and actual_s==saved
            print("CLOCK_PARITY quiet arrival",flush=True)
            continue
        old,old_s=call(False,hub.exercise,normal,data,name,expected)
        new,new_s=call(True,hub.exercise,fast,data,name,expected)
        assert saved==old_s==new_s,(name,"committed cartridge mismatch")
        menu_rows("hub",name,old,new)

def run_galaxy(fast, normal, planner):
    for name in ("--compact-stock","--quest-navigator","--local-low-fuel-quest","--autosave-quiet-voyage"):
        data=fixture(planner,name,True)
        expected,_,saved=call(False,galaxy.exercise,normal,data,name,candidate=True)
        old,ot,os=call(False,galaxy.exercise,normal,data,name,expected,True)
        new,nt,ns=call(True,galaxy.exercise,fast,data,name,expected,True)
        assert old==new==expected and os==ns==saved
        assert len(ot)==len(nt)
        for i,((label,cold,a),(other,cold2,b)) in enumerate(zip(ot,nt)):
            assert (label,cold)==(other,cold2)
            sample("galaxy/"+label+("/cold" if cold else "/warm"),a,b,f"{name}/{i}")

def local_trial(rom, data, delay, expected=None):
    with TemporaryDirectory(prefix="clock-local-") as tmp:
        path=Path(tmp)/"local.gbc"
        shutil.copyfile(rom,path)
        path.with_suffix(".gbc.ram").write_bytes(data)
        p=boot(path)
        try:
            clock.assert_speed(p)
            names=symbols(rom.with_suffix(".noi"))
            seals=[];transfers=[];audio=[]
            for name, events in (("st_local_cache_seal",seals),("st_local_cache_dma_write",transfers),("st_audio_tick",audio)):
                bank,addr=names[name]
                def hook(_, events=events):
                    events.append((p._cycles(),p.memory[0xff44]))
                p.hook_register(bank,addr,hook,None)
            p.button_press("a")
            ready=None
            for f in range(1,481):
                p.tick(1)
                if f==2:p.button_release("a")
                # The input/title transition is finished well before the
                # fixed 22f minimum. Measure time to the actual idle seal.
                if seals and ready is None:ready=f
                if f>=22 and (delay is None and ready is not None or delay is not None and f>=22+delay):
                    break
            else:raise AssertionError("local preparation never sealed")
            clock.assert_speed(p)
            local.page(p,"hub")
            before=cartridge(p)
            was_ready=bool(seals)
            prior=len(transfers)
            # The existing transition compares full tile planes, every
            # mapped pattern, actual OAM and complete native RGB.
            out=local.transition(p,"b","local-direct",expected)
            used=transfers[prior:]
            if delay is None:
                assert was_ready and used,("prepared map lost its DMA path",clock.EXPECT_FAST)
                assert all(144<=ly<=148 for _,ly in used),used
            assert cartridge(p)==before
            return out,ready,was_ready,len(used)
        finally:
            p.stop(save=False)

def run_local(fast, normal, planner):
    sys.argv.append("--clock-pair")
    try:
        for name in ("--local-trade-chart","--local-edge-quest","--local-low-fuel-quest"):
            data=fixture(planner,name,True)
            # Capture a complete normal-speed prepared map. Same page
            # must result even when the cache is incomplete or absent.
            expected,_,_,_=call(False,local_trial,normal,data,None)
            for delay in (0,60,120,None):
                old,or_,op,od=call(False,local_trial,normal,data,delay,expected)
                new,nr,np,nd=call(True,local_trial,fast,data,delay,expected)
                tag="prepared" if delay is None else f"wait-{delay}f"
                sample("local/"+tag,old,new,name)
                print(f"CLOCK_LOCAL {name} {tag} cache-ready {op}/{np}, DMA writes {od}/{nd}",flush=True)
                if delay is None:
                    sample("local/preparation-ready",or_,nr,name)
        # Full warm/re-entry and scale navigation, exact OAM and pattern
        # comparison through existing real controller paths.
        for name in ("--local-trade-chart","--quest-navigator","--map-header-width"):
            data=fixture(planner,name,True)
            target={"--quest-navigator":"Daled","--map-header-width":"Gemulon"}.get(name)
            expected=call(False,local.exercise,normal,data,target)
            old=call(False,local.exercise,normal,data,target,expected)
            new=call(True,local.exercise,fast,data,target,expected)
            assert len(old)==len(new)
            for i,((label,a),(other,b)) in enumerate(zip(old,new)):
                assert label==other
                sample("local/"+label,a,b,f"{name}/{i}")
    finally:
        sys.argv.remove("--clock-pair")

def run_service(fast, normal, planner):
    for name in ("--quick-service","--service-rich"):
        data=fixture(planner,name,True)
        rich=name=="--service-rich"
        expected,saved=call(False,service.exercise,normal,data,rich,clock_pair=True)
        old,os=call(False,service.exercise,normal,data,rich,expected,clock_pair=True)
        new,ns=call(True,service.exercise,fast,data,rich,expected,clock_pair=True)
        assert saved==os==ns
        menu_rows("service",name,old,new)
def run_save(fast, normal, planner):
    for name in save.FIXTURES:
        data=fixture(planner,name,True)
        old,os=call(False,save.exercise,normal,data,name)
        new,ns=call(True,save.exercise,fast,data,name)
        assert os==ns,(name,"CRC-valid full cartridge bytes changed")
        for a,b in zip(old,new):
            sample("save/durable-commit",a,b,name)

def run_startup(fast, normal, planner):
    # Synchronize the actual title-loop sample instead of comparing
    # boot-frame delays: faster title rendering may change random seeds.
    from emulator_startup_parity import run_matched_title, run_matched_title_pair

    def run_at_clock(rom, delay):
        return call(rom == fast, run_matched_title, rom, delay)

    for delay in (0,17,59,103,113,142,171,200):
        candidate,reference=run_matched_title_pair(fast,normal,delay,runner=run_at_clock)
        old,expected,old_input=reference
        new,actual,new_input=candidate
        assert old_input==new_input,("title input sample mismatch",delay,old_input,new_input)
        assert actual==expected,("fresh career bytes changed",delay,len(expected))
        sample("startup/new-career",old,new,f"title-sample-{old_input}")

def run_news(fast, normal, planner):
    import emulator_news_row_latency as news
    for name in news.FIXTURES:
        data=fixture(planner,name,True)
        expected,saved=call(False,news.exercise,normal,data,name)
        old,os=call(False,news.exercise,normal,data,name,expected)
        new,ns=call(True,news.exercise,fast,data,name,expected)
        assert saved==os==ns
        for i,((label,measured,a),(other,measured2,b)) in enumerate(zip(old,new)):
            assert (label,measured)==(other,measured2)
            if measured:sample("news/"+label,a,b,f"{name}/{i}")

def run_dense(fast, normal, planner):
    import emulator_local_dense_limits as dense
    sys.argv.append("--combined-layout")
    try:
        for name,target,chunks in dense.CASES:
            data=fixture(planner,name,True)
            expected,_=call(False,dense.run,normal,data,name,target,chunks,packed=True)
            old,ot=call(False,dense.run,normal,data,name,target,chunks,expected,True)
            new,nt=call(True,dense.run,fast,data,name,target,chunks,expected,True)
            assert old==new==expected
            assert len(ot)==len(nt)==3
            for label,a,b in zip(("direct","scale","repeat"),ot,nt):
                sample("dense/"+label,a,b,name)
    finally:
        sys.argv.remove("--combined-layout")

def report():
    def p95(seq):return sorted(seq)[math.ceil(.95*len(seq))-1]
    for name,rows in sorted(results.items()):
        a,b=zip(*rows)
        am,bm=statistics.mean(a),statistics.mean(b)
        print(f"CLOCK_SUMMARY {name}: n={len(a)} normal={am:.2f}f ({am/FPS*1000:.1f}ms) double={bm:.2f}f ({bm/FPS*1000:.1f}ms) reduction={(1-bm/am)*100:.1f}% p95={p95(a)}/{p95(b)}f max={max(a)}/{max(b)}f regressions={sum(y>x+1 for x,y in rows)}",flush=True)
    assert results
    print("PASS: paired real-ROM controller benchmarks and exact output/state checks; no production activation",flush=True)

if __name__=="__main__":
    fast,normal,planner=map(Path,sys.argv[1:4])
    suite=sys.argv[4]
    {"market":run_market,"hub":run_hub,"galaxy":run_galaxy,"local":run_local,"service":run_service,"save":run_save,"startup":run_startup,"news":run_news,"dense":run_dense}[suite](fast,normal,planner)
    report()
