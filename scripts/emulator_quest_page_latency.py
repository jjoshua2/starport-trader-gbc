#!/usr/bin/env python3
"""Compare complete quest-page latency, pixels, maps and SRAM at one clock.

Usage: emulator_quest_page_latency.py CANDIDATE.gbc BASELINE.gbc PLANNER
Set ST_TEST_ALWAYS_DOUBLE_SPEED=1 for the production-clock pair.
The baseline supplies independently rendered expected displays; measurement
stops only when both complete background maps and native pixels match.
"""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import assert_speed
from emulator_defeat_test import boot,press,screen_lines
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import planes,pixels

STEPS=[("right","open"),*[("down","within")]*3,("down","full-page-down"),
       *[("down","within")]*3,("down","short-page-down"),("up","full-page-up"),
       *[("up","within")]*3,("up","first-page-up"),("a","track"),
       ("down","tracked-page-down"),*[("down","tracked-within")]*3,
       ("down","tracked-short-page"),("up","tracked-full-page"),
       *[("up","tracked-within")]*3,("up","tracked-first-page"),("a","untrack"),("b","back")]


def display(p):
    assert_speed(p)
    return planes(p),pixels(p)


def exercise(source,initial,expected=None):
    with TemporaryDirectory(prefix="starport-quest-latency-") as temp:
        rom=Path(temp)/"quest.gbc"
        shutil.copyfile(source,rom)
        rom.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(rom)
        try:
            press(p,"a",1200);press(p,"select",40)
            results=[]
            for i,(key,label) in enumerate(STEPS):
                if expected is None:
                    press(p,key,40)
                    results.append((display(p),cartridge(p)))
                    continue
                p.button_press(key)
                for frame in range(1,61):
                    p.tick(1)
                    if frame==4:p.button_release(key)
                    if display(p)==expected[i][0]:break
                else:
                    raise AssertionError((label,screen_lines(p),"no complete matching frame"))
                p.button_release(key);p.tick(40)
                assert display(p)==expected[i][0],(label,"unstable display")
                assert cartridge(p)==expected[i][1],(label,"different SRAM")
                results.append(frame)
            return results
        finally:
            p.stop(save=False)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate",type=Path)
    parser.add_argument("baseline",type=Path)
    parser.add_argument("planner",type=Path)
    parser.add_argument("--output",type=Path,default=Path("build/quest-page-latency.json"))
    args=parser.parse_args()
    initial=subprocess.check_output([args.planner.resolve(),"--campaign-quest-overflow"])
    expected=exercise(args.baseline,initial)
    before=exercise(args.baseline,initial,expected)
    after=exercise(args.candidate,initial,expected)
    rows=[]
    for (_,label),old,new in zip(STEPS,before,after):
        rows.append(dict(action=label,before=old,after=new))
        print(f"QUEST {label}: {old} -> {new} frames",flush=True)
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text(json.dumps(rows,indent=2)+"\n")
    assert all(new<=old for old,new in zip(before,after)),rows
    assert sum(after)<sum(before),rows
    print("PASS: full quest displays and all four SRAM banks match the baseline")


if __name__=="__main__":
    main()
