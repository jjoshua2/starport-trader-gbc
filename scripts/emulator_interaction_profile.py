#!/usr/bin/env python3
"""Separate stage costs on a diagnostic ROM; validate against untouched shipping ROM."""
from collections import defaultdict
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, open_hub_option, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import capture, transition
from emulator_local_chart_latency import page
from emulator_save_run_latency import FIXTURES, save
from emulator_clock_policy import assert_speed
from profile_startup import symbols

STAGES={
    "save": ("st_save_store_profile_slots","st_profile_save_validated","st_profile_save_encoded",
             "st_profile_save_metadata","st_profile_save_crc_done","st_profile_save_published"),
    "hub": ("st_draw_hub","st_profile_hub_scene","st_profile_hub_hud","st_profile_hub_done"),
    "warp": ("st_draw_warp_confirm","st_profile_warp_rules","st_profile_warp_target",
             "st_profile_warp_gauge","st_profile_warp_done"),
}
LABELS={
    "save": ("validate previous CRC/header","encode game","rankings/progress/header",
             "new CRC","publish commit marker"),
    "hub": ("palette + scenery/deck","HUD/font/gauges","notice/focus/animation"),
    "warp": ("travel/service rules","target/quest rows + palette",
             "cash/fuel rows + gauge","remaining costs/confirmation/footer"),
}
samples=defaultdict(list)


class Profile:
    def __init__(self,p,rom,kind):
        self.p=p;self.kind=kind;self.events=[];self.error=None
        # Calibrate cycle-counter units against actual double-speed display
        # intervals. Report wall-display milliseconds, not host CPU time.
        start=p._cycles()
        p.tick(8)
        elapsed=(p._cycles()-start)/8
        self.period=min((70224,140448),key=lambda n:abs(n-elapsed))
        assert abs(elapsed-self.period)<3000,elapsed
        names=symbols(rom.with_suffix(".noi"))
        for name in STAGES[kind]:
            bank,addr=names[name]
            def hook(_, name=name):
                try:
                    assert_speed(p)
                    self.events.append((name,p._cycles()))
                except Exception as e:
                    self.error=e
            p.hook_register(bank,addr,hook,None)
    def begin(self):
        self.events.clear()
        assert self.error is None,self.error
    def end(self,label,frames):
        if self.error:raise RuntimeError("profile hook failed") from self.error
        assert tuple(name for name,_ in self.events)==STAGES[self.kind],(label,self.events)
        cycles=[b[1]-a[1] for a,b in zip(self.events,self.events[1:])]
        assert all(c>0 for c in cycles),(label,cycles)
        # The renderer/serializer is only part of end-to-end controller
        # latency. Retain measured frame count alongside its own stages.
        ms=[c/self.period*(1000/59.7275) for c in cycles]
        samples[(self.kind,label)].append(ms)
        print(f"STAGE {self.kind}/{label} input-to-complete={frames}f "
              +"; ".join(f"{n}={t:.2f}ms" for n,t in zip(LABELS[self.kind],ms)),flush=True)


def initial(planner,name):
    raw=bytearray(subprocess.check_output([planner.resolve(),name]))
    raw[8190]=0x87
    return bytes(raw)


def run(rom,data,kind,fixture,expected=None,profile=False):
    with TemporaryDirectory(prefix="starport-interaction-profile-") as tmp:
        path=Path(tmp)/"test.gbc"
        shutil.copyfile(rom,path)
        path.with_suffix(".gbc.ram").write_bytes(data)
        p=boot(path)
        try:
            press(p,"a",settle=1200)
            assert screen_lines(p)[17] in HUB_FOOTERS,screen_lines(p)
            assert_speed(p)
            meter=Profile(p,rom,kind) if profile else None
            if not profile:p.tick(8)
            before=cartridge(p)
            states=[];frames=[]
            def step(key,label):
                if meter:meter.begin()
                if expected is None:
                    result=transition(p,key,label)
                else:
                    result=transition(p,key,label,expected[len(states)])
                    frames.append(result)
                    result=capture(p)
                states.append(result)
                if meter:meter.end(fixture+"/"+label,frames[-1])
            if kind=="save":
                for n in range(3):
                    if meter:meter.begin()
                    elapsed,raw=save(p,(fixture,n))
                    frames.append(elapsed);states.append(raw)
                    if meter:meter.end(fixture,elapsed)
                assert cartridge(p)==states[-1]
            elif kind=="hub":
                for option,label in (("BANK","hub-bank"),("SERVICE SHIP","hub-service"),
                                     ("SHIPYARD","hub-shipyard")):
                    open_hub_option(p,option)
                    step("b",label)
                press(p,"b",settle=120)
                page(p,"local-direct")
                step("b","hub-local")
                assert cartridge(p)==before
            elif kind=="warp":
                open_hub_option(p,"GALAXY MAP")
                step("a","warp")
                press(p,"select",settle=80)
                assert screen_lines(p)[2].startswith("AVG: ")
                step("b","warp")
                assert cartridge(p)==before
            else:raise AssertionError(kind)
            return states,frames,cartridge(p)
        finally:p.stop(save=False)


def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    names=symbols(candidate.with_suffix(".noi"))
    marked="--unmarked" not in sys.argv
    assert all((n in names)==marked for stages in STAGES.values() for n in stages[1:])
    reference_names=symbols(reference.with_suffix(".noi"))
    assert all(n not in reference_names for stages in STAGES.values() for n in stages[1:])
    if "--require-warp-gain" in sys.argv:
        assert "st_service_print_amount" in names,"shipping fast formatter missing"
        assert "st_service_print_amount" not in reference_names,"reference must retain original formatter"
    cases={"save":FIXTURES,
           "hub":tuple(f"--dock-tech-{i}" for i in range(8))+("--dock-frontier-damage","--ui-layout-extremes"),
           "warp":("--compact-stock","--voyage-fee-preview","--voyage-fee-blocked",
                   "--voyage-debt-blocked","--ui-layout-extremes")}
    totals=defaultdict(list)
    for kind,fixtures in cases.items():
        for fixture in fixtures:
            data=initial(planner,fixture)
            expected,old_frames,old_sram=run(reference,data,kind,fixture)
            if kind!="save":
                expected,old_frames,old_sram=run(reference,data,kind,fixture,expected)
            actual,new_frames,new_sram=run(candidate,data,kind,fixture,expected,marked)
            assert actual==expected and new_sram==old_sram,(kind,fixture,"diagnostic parity")
            assert len(new_frames)==len(old_frames) and all(b<=a+1 for a,b in zip(old_frames,new_frames)),(
                kind,fixture,"instrumentation perturbed frame latency",old_frames,new_frames)
            totals[kind].extend(zip(old_frames,new_frames))
            print(f"PROFILE_PARITY {kind} {fixture}: {old_frames} -> {new_frames}f",flush=True)
    for kind,pairs in totals.items():
        print(f"FRAME_MEAN {kind} n={len(pairs)} old={statistics.mean(a for a,b in pairs):.3f}f new={statistics.mean(b for a,b in pairs):.3f}f max={max(a for a,b in pairs)}->{max(b for a,b in pairs)}f",flush=True)
    if "--voyage-budget" in sys.argv:
        # The terminal now publishes batched numeric rows in both modes.
        # Compare instrumented and uninstrumented *identical layouts*.
        # The historical shipping warp ceiling remains in force; the
        # separate native voyage workflow compares against the actual old ROM.
        warp=totals["warp"]
        assert max(a for a,b in warp)<=6,("shipping warp budget",warp)
        assert max(b for a,b in warp)<=6+(1 if marked else 0),("diagnostic warp budget",warp)
        if not marked:assert all(a==b for a,b in warp),("unmarked parity",warp)
        print("PASS: retained shipping warp frame ceiling and exact pixel/SRAM parity",flush=True)
    if not marked:
        if "--require-warp-gain" in sys.argv:
            warp=totals["warp"]
            assert statistics.mean(a-b for a,b in warp)>=1.0,("insufficient warp gain",warp)
            assert max(b for a,b in warp)<=6,("warp stretch goal missed",warp)
            for kind,pairs in totals.items():
                assert all(b<=a for a,b in pairs),(kind,"frame regression",pairs)
            print("PASS: shipping default meets warp target without frame regressions",flush=True)
        print("PASS: uninstrumented candidate, exact screen/SRAM parity and frame bounds",flush=True)
        return
    for kind in STAGES:
        data=[v for (group,_),rows in samples.items() if group==kind for v in rows]
        assert data
        print("PROFILE_MEAN "+kind+" n="+str(len(data))+"; "+
              "; ".join(f"{n}={statistics.mean(col):.2f}ms" for n,col in zip(LABELS[kind],zip(*data))),flush=True)
    print("PASS: disjoint native stages, exact completed screen/SRAM parity, unchanged hard frame budgets",flush=True)


if __name__=="__main__":
    main()
