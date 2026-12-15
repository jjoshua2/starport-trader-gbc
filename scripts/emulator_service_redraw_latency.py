#!/usr/bin/env python3
"""Full native-pixel A/B of service, direct shipyard repairs and saves."""
from pathlib import Path
from emulator_resource_track import check_track
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import transition
from emulator_latency_test import FPS
import emulator_clock_policy as clock
from profile_startup import symbols

def exercise(rom,initial,rich,expected=None,*,clock_pair=False):
    with TemporaryDirectory(prefix="starport-service-redraw-") as tmp:
        local=Path(tmp)/"service.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            if clock_pair:
                clock.BANK_GUARD=clock.WorkerBankGuard(p,symbols(rom.with_suffix(".noi")))
            press(p,"a",settle=1200)
            before=cartridge(p)
            out=[]
            def step(key,page,measure=True):
                want=None if expected is None else expected[len(out)][2]
                out.append((page,measure,transition(p,key,page,want)))
            if rich:
                for _ in range(2):press(p,"down",settle=12)
                step("a","shipyard",False)
                assert screen_lines(p)[3]=="Credits: 99999999"
                step("a","shipyard")
                # Compare precisely the 12 text cells, not the gauge
                # tiles that begin at column 12. Full visual parity is
                # separately checked by transition().
                assert screen_lines(p)[5][:12].rstrip()=="Fuel  14/14",screen_lines(p)
                assert screen_lines(p)[14:16]==["Tank full","DONE"],screen_lines(p)
                step("down","shipyard",False)
                step("a","shipyard")
                assert screen_lines(p)[6][:12].rstrip()=="Hull 100/100",screen_lines(p)
                assert screen_lines(p)[14:16]==["Hull sound","DONE"],screen_lines(p)
                step("right","service",False)
                assert screen_lines(p)[4:7]==["Credits: 99999969","Fuel: 14/14","Hull: 100/100"]
                step("up","service")
                step("up","service")
                step("up","service")
                step("b","shipyard",False)
                step("b","hub-shipyard",False)
            else:
                for _ in range(3):press(p,"down",settle=12)
                step("a","service",False)
                art=p.screen.image.convert("RGB").crop((120,40,160,88)).tobytes()
                assert screen_lines(p)[12:15]==["Fuel +5: 10 cr","Hull +15: 15 cr","Total: 25 cr"]
                step("up","service")
                assert screen_lines(p)[12:15]==["Fuel +0: 0 cr","Hull +20: 20 cr","Total: 20 cr"]
                step("up","service")
                assert screen_lines(p)[12:15]==["Fuel +5: 10 cr","Hull +0: 0 cr","Total: 10 cr"]
                step("up","service")
                # The forecast cannot borrow the caution text's palette.
                check_track(p,1,7,204,6,9,14,14)
                check_track(p,8,7,209,6,80,95,100)
                step("a","service")
                assert screen_lines(p)[4:7]==["Credits: 0","Fuel: 14/14","Hull: 95/100"]
                assert screen_lines(p)[15]=="Partial service"
                assert p.memory[1,0x9800+16*32]==4
                check_track(p,1,7,204,6,14,14,14)
                check_track(p,8,7,209,6,95,95,100)
                step("up","service")
                assert screen_lines(p)[15]==""
                assert p.screen.image.convert("RGB").crop((120,40,160,88)).tobytes()==art
                step("down","service")
                step("b","hub-service",False)
            assert cartridge(p)==before,"unexpected early save"
            press(p,"start",settle=120)
            saved=cartridge(p)
            assert saved!=before and saved[8192:]==before[8192:],"incorrect family-bank commit"
            if clock_pair:clock.BANK_GUARD.finish()
            return out,saved
        finally:
            if clock_pair:
                guard=clock.BANK_GUARD
                clock.BANK_GUARD=None
                if guard is not None:
                    print(f"CLOCK_SERVICE_BANK completed={guard.completed} mid-worker samples={guard.sampled}",flush=True)
            p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast,slow=[],[]
    for fixture in ("--quick-service","--service-rich"):
        rich=fixture=="--service-rich"
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,raw=exercise(reference,initial,rich)
        old,old_raw=exercise(reference,initial,rich,expected)
        new,new_raw=exercise(candidate,initial,rich,expected)
        assert raw==old_raw==new_raw,"committed cartridge mismatch"
        for (label,measure,a),(old_label,old_measure,b) in zip(new,old):
            assert (label,measure)==(old_label,old_measure)
            print(f"SERVICE_REDRAW {fixture} {label}: {a}f vs {b}f",flush=True)
            assert a<=b+1,(fixture,label,a,b)
            if measure:fast.append(a);slow.append(b)
    print(f"SERVICE_REDRAW repeated mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f ({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: exact full tile/attribute maps, native pixels, service quotes, partial service, shipyard actions, unchanged art and exact saves")

if __name__=="__main__":main()
