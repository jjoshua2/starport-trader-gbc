#!/usr/bin/env python3
"""Measure real GBC frame latency (not host wall clock) for start and resume."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_defeat_test import boot, screen_lines

FPS=4194304/70224

def wait_hub(p,button,max_frames,expect_turbo=False):
    turbo_frames=0
    p.button_press(button)
    for frame in range(1,max_frames+1):
        p.tick(1,render=False)
        if frame==2:p.button_release(button)
        turbo_frames+=bool(p.memory[0xFF4D]&0x80)
        rows=screen_lines(p)
        if "Credits: 1000" in rows and any("MARKET" in row for row in rows) and rows[17] == "START:SAVE SEL:INFO":
            assert not p.memory[0xFF4D]&0x80, "Hub must run at normal speed"
            assert bool(turbo_frames)==expect_turbo, (button,turbo_frames)
            return frame,turbo_frames
    raise AssertionError(f"Hub did not appear in {max_frames} frames: {rows}")

def wait_autosave(p):
    # New career publishes the first CRC record before drawing the hub.
    # Measure START until the second record's final magic is published;
    # this is commit latency, not the subsequent menu redraw.
    first=0xA000
    assert bytes(p.memory[0,first:first+4])==b"STG1"
    size=p.memory[0,first+6] | p.memory[0,first+7]<<8
    second=first+14+size
    assert second+14+size<=0xC000
    assert bytes(p.memory[0,second:second+4])!=b"STG1"
    p.button_press("start")
    for frame in range(1,601):
        p.tick(1,render=False)
        if frame==2:p.button_release("start")
        assert not p.memory[0xFF4D]&0x80, "Ordinary save entered turbo"
        if bytes(p.memory[0,second:second+4])==b"STG1":
            assert bytes(p.memory[0,second+8:second+12])==b"\x02\x00\x00\x00"
            return frame
    raise AssertionError("Second redundant save did not commit")

def measure(rom, require_fast):
    results=[]
    for delay in (0,17,59,103):
        with TemporaryDirectory(prefix="starport-latency-") as temp:
            local=Path(temp)/"latency.gbc"
            shutil.copyfile(rom,local)
            p=boot(local)
            assert "START: NEW GAME" in screen_lines(p)
            assert not p.memory[0xFF4D]&0x80,"Title must run at normal speed"
            p.tick(delay,render=False)
            new,new_turbo=wait_hub(p,"start",3600,expect_turbo=require_fast)
            p.tick(120,render=False)
            save=wait_autosave(p)
            p.tick(120,render=False)
            p.stop()
            p=boot(local)
            assert not p.memory[0xFF4D]&0x80,"Cold boot must run at normal speed"
            load,load_turbo=wait_hub(p,"a",1200,expect_turbo=require_fast)
            p.stop()
            results.append((new,load,save))
            print(f"seed delay {delay:3d}: new {new} frames ({new/FPS:.2f}s), continue {load} frames ({load/FPS:.2f}s), save commit {save} frames ({save/FPS:.2f}s), turbo new/load {new_turbo}/{load_turbo} frames",flush=True)
    return results

if __name__=="__main__":
    candidate=measure(Path(sys.argv[1]),True)
    if len(sys.argv)>2:
        baseline=measure(Path(sys.argv[2]),False)
        print(f"Mean new-game speedup (approximate; title timing may affect seeds): {sum(x[0] for x in baseline)/sum(x[0] for x in candidate):.2f}x",flush=True)
    assert max(x[0] for x in candidate)<=600, candidate
    assert max(x[1] for x in candidate)<=120, candidate
    assert max(x[2] for x in candidate)<=120, candidate
    print("PASS: four generation/restore-only turbo sessions and normal-speed autosaves within latency limits")
