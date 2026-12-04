#!/usr/bin/env python3
"""Exact full-screen A/B for repeated buy/sell quantity rendering."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import transition, capture
from emulator_latency_test import FPS

def exercise(rom,initial,large,expected=None):
    with TemporaryDirectory(prefix="starport-trade-text-") as tmp:
        local=Path(tmp)/"trade.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            out=[]
            def step(key,label):
                want=None if expected is None else expected[len(out)][1]
                result=transition(p,key,label,want)
                out.append((label,result))
            step("a","market-buy")
            if not large:
                step("a","quantity")
                assert int(screen_lines(p)[10].split(" / ")[1])>=2
                step("up","quantity")
                step("down","quantity")
                step("up","quantity")
                step("a","market-purchase")
                assert "HOLD 2/" in screen_lines(p)[0]
            step("right","market-sell")
            step("a","quantity")
            assert screen_lines(p)[12].startswith("Basis: ")
            if large:
                assert screen_lines(p)[11]=="Total: 65535"
                assert screen_lines(p)[12]=="Basis: 65535"
                assert screen_lines(p)[13]=="Loss: 53190*"
            step("up","quantity")
            step("select","quantity")
            step("down" if large else "up","quantity")
            step("select","quantity")
            step("b","market-sell")
            assert cartridge(p)==before, "premature or read-only save"
            return out
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    all_a,all_b=[],[]
    for fixture in ("--compact-stock","--trade-text-large"):
        initial=subprocess.check_output([planner.resolve(),fixture])
        large=fixture=="--trade-text-large"
        expected=exercise(reference,initial,large)
        old=exercise(reference,initial,large,expected)
        new=exercise(candidate,initial,large,expected)
        assert len(old)==len(new)==len(expected)
        for (label,a),(old_label,b) in zip(new,old):
            assert label==old_label
            print(f"TRADE_TEXT {fixture} {label}: {a}f vs {b}f",flush=True)
            if label=="quantity":all_a.append(a);all_b.append(b)
            assert a<=b+1,(fixture,label,a,b)
    print(f"TRADE_TEXT quantity mean {statistics.mean(all_a):.2f}f vs {statistics.mean(all_b):.2f}f ({statistics.mean(all_a)/FPS*1000:.1f} vs {statistics.mean(all_b)/FPS*1000:.1f}ms)",flush=True)
    assert sum(all_a)<sum(all_b),(all_a,all_b)
    print("PASS: identical full tiles, attributes, native pixels, buy/sell and capped large-value quantities; faster aggregate dialog updates")

if __name__=="__main__":main()
