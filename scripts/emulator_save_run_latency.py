#!/usr/bin/env python3
"""Compare exact full cartridge commits and real frames for both encoders."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import BANK, cartridge, newest, sequence, stride
from emulator_latency_test import FPS
from emulator_clock_policy import assert_speed

FIXTURES=("--autosave-quiet-voyage","--compact-stock","--save-seven-overflow")

def save(p, label):
    before=cartridge(p)
    size=stride(before)
    previous,seq=newest(before[:BANK],size)
    next_slot=1-previous
    p.button_press("start")
    try:
        for frame in range(1,61):
            p.tick(1,render=False)
            if frame==2:p.button_release("start")
            assert_speed(p)
            raw=cartridge(p)
            assert raw[BANK:]==before[BANK:], "another career changed"
            assert raw[previous*size:(previous+1)*size]==before[previous*size:(previous+1)*size]
            record=raw[next_slot*size:(next_slot+1)*size]
            if sequence(record,size)==(seq+1)&0xffffffff:
                assert newest(raw[:BANK],size)==(next_slot,(seq+1)&0xffffffff)
                break
        else:raise AssertionError((label,"save did not commit"))
    finally:p.button_release("start")
    p.tick(30)
    assert cartridge(p)==raw, "unexpected additional commit"
    assert screen_lines(p)[17] in HUB_FOOTERS,screen_lines(p)
    return frame,raw

def exercise(rom, initial, fixture):
    with TemporaryDirectory(prefix="starport-save-run-") as directory:
        local=Path(directory)/"test.gbc"
        shutil.copyfile(rom,local)
        ram=local.with_suffix(".gbc.ram")
        ram.write_bytes(initial)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            assert screen_lines(p)[17] in HUB_FOOTERS,screen_lines(p)
            frames,records=[],[]
            for i in range(3):
                elapsed,raw=save(p,(fixture,i))
                frames.append(elapsed);records.append(raw)
            final_screen=screen_lines(p)
        finally:p.stop(save=False)
        ram.write_bytes(records[-1])
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            assert screen_lines(p)==final_screen
            assert cartridge(p)==records[-1]
        finally:p.stop(save=False)
        return frames,records

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast,slow=[],[]
    for fixture in FIXTURES:
        initial=subprocess.check_output([planner.resolve(),fixture])
        assert len(initial)==4*BANK
        a,ar=exercise(candidate,initial,fixture)
        b,br=exercise(reference,initial,fixture)
        assert ar==br,(fixture,"committed cartridge bytes changed")
        fast+=a;slow+=b
        print(f"SAVE_RUN {fixture}: candidate {a}f reference {b}f; all cartridge bytes identical",flush=True)
    print(f"SAVE_RUN mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f ({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    assert max(fast)<=max(slow) and max(fast)<=12,(fast,slow)
    print("PASS: normal-speed saves, exact full cartridge parity, cold recovery and measurable improvement")

if __name__=="__main__":main()
