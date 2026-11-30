#!/usr/bin/env python3
"""Real controller tests for fast, RAM-only continuous combat."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import sys
from emulator_encounter_actions import boot, press, screen_lines
from emulator_autosave_test import raw
from emulator_interrupted_save import newest

def wait_for(p,predicate,budget=180):
    for frame in range(1,budget+1):
        p.tick(1,render=False)
        if predicate():return frame
    raise AssertionError(screen_lines(p))

def check(rom,planner,mode,button,label,target):
    with TemporaryDirectory(prefix="starport-ram-combat-") as tmp:
        local=Path(tmp)/"combat.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-"+mode]))
        p=boot(local)
        try:
            press(p,"a",1200)
            assert "Battle round: 0" in screen_lines(p)
            initial=raw(p)
            size=14+int.from_bytes(initial[6:8],"little")
            _,seq=newest(initial,size)
            foreign=[raw(p,i) for i in range(1,4)]
            p.button_press(button);p.tick(2,render=False);p.button_release(button)
            if mode=="low-hull":
                p.tick(300,render=False)
                assert "Battle round: 1" in screen_lines(p) and "ANY BUTTON: STOP" not in screen_lines(p)
                assert raw(p)==initial
                return
            wait_for(p,lambda: label in screen_lines(p) and "ANY BUTTON: STOP" in screen_lines(p))
            assert "Battle round: 1" in screen_lines(p)
            assert raw(p)==initial
            periods=[]
            for n in (2,3):
                for elapsed in range(1,target+8):
                    p.tick(1,render=False)
                    assert raw(p)==initial,"Ordinary auto combat wrote SRAM"
                    if screen_lines(p)[9]==f"Battle round: {n}":
                        periods.append(elapsed)
                        assert target-2<=elapsed<=target+3,(mode,elapsed,target)
                        break
                else:raise AssertionError((mode,screen_lines(p)))
            print(f"{mode}: visible intervals {periods}f ({[round(x*70224/4194304*1000,1) for x in periods]} ms), zero SRAM writes",flush=True)
            # Interrupt close to the next scheduled action. A new button
            # is consumed, never reused to launch another attack.
            p.tick(max(0,target-4),render=False)
            p.button_press("a");p.tick(100,render=False);p.button_release("a")
            p.tick(100,render=False)
            assert "Battle round: 3" in screen_lines(p) and "ANY BUTTON: STOP" not in screen_lines(p),screen_lines(p)
            assert raw(p)==initial
            hulls=screen_lines(p)[7:10]
            press(p,"start",120)
            committed=raw(p)
            assert newest(committed,size)[1]==seq+1
            assert [raw(p,i) for i in range(1,4)]==foreign
            p.stop();p=boot(local);press(p,"a",1200)
            assert screen_lines(p)[7:10]==hulls
            assert raw(p)==committed
            p.tick(180,render=False)
            assert "Battle round: 3" in screen_lines(p) and "ANY BUTTON: STOP" not in screen_lines(p)
        finally:p.stop(save=False)

if __name__=="__main__":
    rom,planner=map(Path,sys.argv[1:3])
    for mode,button,label,target in (
        ("attack","select","AUTO ATTACK",30),("flee","b","AUTO RETREAT",30),
        ("fast","select","AUTO ATTACK",14),("slow","select","AUTO ATTACK",45),
        ("low-hull","select","AUTO ATTACK",30)):
        check(rom,planner,mode,button,label,target)
    print("PASS: RAM-only manual/automatic combat, timed speeds, late cancellation, explicit save, cold resume and foreign-bank isolation")
