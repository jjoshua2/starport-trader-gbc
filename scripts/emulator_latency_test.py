#!/usr/bin/env python3
"""Measure real GBC frame latency (not host wall clock) for start and resume."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_defeat_test import boot, screen_lines

FPS=4194304/70224

def wait_hub(p,button,max_frames):
    p.button_press(button)
    for frame in range(1,max_frames+1):
        p.tick(1,render=False)
        if frame==2:p.button_release(button)
        rows=screen_lines(p)
        if "Credits: 1000" in rows and any("MARKET" in row for row in rows) and any("Day " in row for row in rows):
            return frame
    raise AssertionError(f"Hub did not appear in {max_frames} frames: {rows}")

def measure(rom, require_fast):
    results=[]
    for delay in (0,17,59,103):
        with TemporaryDirectory(prefix="starport-latency-") as temp:
            local=Path(temp)/"latency.gbc"
            shutil.copyfile(rom,local)
            p=boot(local)
            assert "START: NEW GAME" in screen_lines(p)
            if require_fast:assert p.memory[0xFF4D]&0x80,"CGB double speed not enabled"
            p.tick(delay,render=False)
            new=wait_hub(p,"start",3600)
            p.tick(120,render=False)
            p.stop()
            p=boot(local)
            load=wait_hub(p,"a",1200)
            p.stop()
            results.append((new,load))
            print(f"seed delay {delay:3d}: new {new} frames ({new/FPS:.2f}s), continue {load} frames ({load/FPS:.2f}s)",flush=True)
    return results

if __name__=="__main__":
    candidate=measure(Path(sys.argv[1]),True)
    if len(sys.argv)>2:
        baseline=measure(Path(sys.argv[2]),False)
        print(f"Median-ish total new-game speedup: {sum(x[0] for x in baseline)/sum(x[0] for x in candidate):.2f}x",flush=True)
    assert max(x[0] for x in candidate)<=600, candidate
    assert max(x[1] for x in candidate)<=120, candidate
    print("PASS: four new careers within 10.1s and restores within 2.1s; tighten budgets after measurement")
