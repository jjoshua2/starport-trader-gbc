#!/usr/bin/env python3
"""Complete market packet A/B on the same real controller and cartridge states."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import transition
from emulator_latency_test import FPS
from profile_startup import symbols

FIXTURES=("--compact-stock","--market-local-event","--market-restrictions","--market-packet-large")

def exercise(rom,initial,fixture,expected=None,*,direct_candidate=False):
    with TemporaryDirectory(prefix="starport-market-packet-") as tmp:
        local=Path(tmp)/"market.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            clears=[];draws=[]
            if "--direct" in sys.argv:
                names=symbols(rom.with_suffix(".noi"))
                for name,events in (("st_ui_clear_screen",clears),
                                    ("st_draw_market_prices",draws)):
                    bank,addr=names[name]
                    p.hook_register(bank,addr,lambda _,events=events:events.append(p._cycles()),None)
            press(p,"a",settle=1200)
            before=cartridge(p)
            out=[]
            def step(key,label,full=True):
                want=None if expected is None else expected[len(out)][2]
                old_clears,old_draws=len(clears),len(draws)
                result=transition(p,key,label,want)
                if "--direct" in sys.argv and full and label.startswith("market"):
                    assert len(draws)-old_draws==1,(fixture,label,draws[old_draws:])
                    assert len(clears)-old_clears==(0 if direct_candidate else 1),(
                        fixture,label,direct_candidate,clears[old_clears:])
                out.append((label,full,result))
            step("a","market-buy")
            if fixture=="--market-packet-large":
                rows=screen_lines(p)
                assert rows[2]=="BUY  Cr:99999999",rows
                assert rows[4].split()[-2:]==["65535","65K"],rows
                assert rows[5].endswith("9999"),rows
            if fixture=="--market-local-event":
                assert screen_lines(p)[6].startswith("!")
            step("right","market-sell")
            step("left","market-buy")
            # Visit every commodity, including wraparound and the event
            # row, and require exact partial/full attributes and pixels.
            for _ in range(10):step("down","market-buy",False)
            step("down","market-buy",False)
            step("down","market-buy",False)
            if fixture=="--market-local-event":
                assert screen_lines(p)[14]=="Food!Crop failure"
            step("right","market-sell")
            step("left","market-buy")
            step("up","market-buy",False)
            step("up","market-buy",False)
            step("b","hub-market",False)
            step("a","market-buy")
            if fixture=="--compact-stock":
                if "--direct" in sys.argv:
                    step("a","quantity",False)
                    step("b","market-cancel")
                    assert cartridge(p)==before
                step("a","quantity",False)
                step("a","market-purchase")
                assert "HOLD 1/" in screen_lines(p)[0]
                step("right","market-sell")
                step("a","quantity",False)
                step("a","market-sell")
                assert "HOLD 0/" in screen_lines(p)[0]
                if "--direct" in sys.argv:
                    # Actual buy -> sell tab -> dump -> market return.
                    step("left","market-buy")
                    step("a","quantity",False)
                    step("a","market-purchase")
                    step("right","market-sell")
                    step("select","quantity",False)
                    step("a","market-sell")
                    assert "HOLD 0/" in screen_lines(p)[0]
            assert cartridge(p)==before,"read-only or deferred trade unexpectedly wrote SRAM"
            if "--direct" in sys.argv and fixture=="--compact-stock":
                press(p,"b",settle=60)
                press(p,"start",settle=120)
                saved=cartridge(p)
                assert saved!=before and saved[8192:]==before[8192:],"transaction commit mismatch"
            else:saved=before
            return out,saved
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast,slow=[],[]
    for fixture in FIXTURES:
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,saved=exercise(reference,initial,fixture)
        old,old_saved=exercise(reference,initial,fixture,expected)
        new,new_saved=exercise(candidate,initial,fixture,expected,direct_candidate=True)
        assert saved==old_saved==new_saved,(fixture,"committed SRAM mismatch")
        assert len(old)==len(new)==len(expected)
        a,b=[],[]
        for (label,full,x),(old_label,old_full,y) in zip(new,old):
            assert (label,full)==(old_label,old_full)
            assert x<=y+1,(fixture,label,x,y)
            if full:a.append(x);b.append(y)
        fast+=a;slow+=b
        print(f"MARKET_PACKET {fixture}: candidate {a}f vs reference {b}f; exact full and partial pixels",flush=True)
    print(f"MARKET_PACKET mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f ({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: exact full tile/attribute maps, native pixels, transaction/redraw parity, no premature SRAM writes and faster market publication")

if __name__=="__main__":main()
