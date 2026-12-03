#!/usr/bin/env python3
"""Resident same-port scenery: complete pixels, invalidation and latency."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, terminal_hud, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import transition, capture
from emulator_latency_test import FPS
from emulator_service_test import check_native_berth

def local_title(p):
    tiles=p.memory[0,0x9800:0x9814]
    return "".join(chr(t-191+65) if 191<=t<217 else
                   chr(t-96+32) if 96<=t<191 else chr(t+32) for t in tiles)

def exercise(rom,initial,fixture,expected=None):
    with TemporaryDirectory(prefix="starport-hub-resident-") as tmp:
        local=Path(tmp)/"hub.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            hud=terminal_hud(p)
            assert hud is not None,screen_lines(p)
            home=hud[0]
            out=[]
            def step(key,label,measured=False):
                want=None if expected is None else expected[len(out)][2]
                out.append((label,measured,transition(p,key,label,want)))
            if fixture=="--autosave-quiet-voyage":
                # Actual quiet voyage with reduced motion: no arrival
                # scene to invalidate the old port for us.
                press(p,"right")
                assert screen_lines(p)[2]=="GALAXY MAP SEL:VIEW"
                dest=screen_lines(p)[14]
                assert dest and dest!=home
                press(p,"a")
                assert screen_lines(p)[3].startswith("Target:")
                press(p,"a",settle=1200)
                assert terminal_hud(p)[0]==dest,(dest,screen_lines(p))
                assert cartridge(p)!=before
                return [("arrival",False,capture(p))],cartridge(p)
            initial_scene=capture(p)
            step("left","market-buy")
            step("right","market-sell")
            step("left","market-buy")
            if fixture=="--compact-stock":
                step("a","quantity")
                step("a","market-purchase")
                assert "HOLD 1/" in screen_lines(p)[0]
            step("b","hub-market",True)
            assert terminal_hud(p)[0]==home
            if fixture=="--compact-stock":
                assert cartridge(p)==before,"trade committed prematurely"
                press(p,"start",settle=120)
                committed=cartridge(p)
                assert committed!=before and committed[8192:]==before[8192:]
            else:
                committed=before
                assert capture(p)==initial_scene,"unchanged market roundtrip"
            step("right","navigator")
            step("select","technology")
            step("b","hub-map",True)
            assert terminal_hud(p)[0]==home
            if fixture=="--compact-stock":
                # An actual reachable normal route is guaranteed by this
                # existing market/warp fixture. Average Prices must not
                # overwrite either retained art or the medium font.
                step("right","navigator")
                step("a","warp")
                press(p,"select",settle=40)
                assert screen_lines(p)[2].startswith("AVG: "),screen_lines(p)
                step("b","warp")
                step("b","navigator")
                step("b","hub-map",True)
                assert terminal_hud(p)[0]==home
            # Direct report return was already optimized; retain parity.
            step("select","report")
            step("b","hub-report")
            # Bank and service both upload bank-1 artwork: they must
            # invalidate the retained flag, even on the same planet.
            for _ in range(3):press(p,"down",settle=12)
            step("a","bank")
            step("b","hub-bank")
            press(p,"up",settle=12)
            step("a","service")
            if fixture=="--dock-frontier-damage":
                assert screen_lines(p)[6]=="Hull: 25/100"
                step("a","service")
                assert screen_lines(p)[6]=="Hull: 100/100",screen_lines(p)
            step("b","hub-service")
            if fixture=="--dock-frontier-damage":
                # A genuine repair changes the native owned-hull tiles.
                # Same-port identity alone cannot justify retention.
                check_native_berth(p,1,0)
                assert not p.memory[0xff40]&2,"stale heavy-damage fire"
                assert cartridge(p)==before,"repair committed before idle"
                press(p,"start",settle=120)
                committed=cartridge(p)
                assert committed!=before and committed[8192:]==before[8192:]
            # Local chart also overwrites bank-1 patterns and bank-0 font
            # range. Then prove the new full hub draw reestablishes ownership.
            press(p,"b",settle=120)
            assert local_title(p).startswith("NAV / LOCAL"),screen_lines(p)
            step("b","hub-local")
            step("left","market-buy")
            step("b","hub-market",True)
            assert terminal_hud(p)[0]==home
            if fixture=="--dock-frontier-damage":check_native_berth(p,1,0)
            if fixture in ("--compact-stock","--dock-frontier-damage"):assert terminal_hud(p)[2]!=hud[2]
            saved=cartridge(p)
            assert saved==committed,"read-only browsing wrote SRAM"
            return out,saved
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast,slow=[],[]
    fixtures=[f"--dock-tech-{t}" for t in range(8)]+[
        "--compact-stock","--dock-frontier-damage","--autosave-quiet-voyage"]
    for fixture in fixtures:
        raw=bytearray(subprocess.check_output([planner.resolve(),fixture]))
        # Official metadata encoding (sound/music/reduced motion = 7).
        # Fix the heavy-damage animation phase and exercise quiet warp.
        raw[8190]=0x87
        initial=bytes(raw)
        expected,saved=exercise(reference,initial,fixture)
        if fixture=="--autosave-quiet-voyage":
            actual,actual_saved=exercise(candidate,initial,fixture)
            assert actual==expected and actual_saved==saved,"stale arrival scene or different commit"
            print("HUB_RESIDENT reduced-motion arrival: exact destination pixels and cartridge",flush=True)
            continue
        old,old_saved=exercise(reference,initial,fixture,expected)
        new,new_saved=exercise(candidate,initial,fixture,expected)
        assert old_saved==new_saved==saved,(fixture,"save mismatch")
        assert len(old)==len(new)==len(expected)
        a,b=[],[]
        for (label,measured,x),(old_label,old_measured,y) in zip(new,old):
            assert (label,measured)==(old_label,old_measured)
            assert x<=y+1,(fixture,label,x,y)
            if measured:a.append(x);b.append(y)
        fast+=a;slow+=b
        print(f"HUB_RESIDENT {fixture}: returns {a}f vs {b}f; all pixels and invalidating pages exact",flush=True)
    print(f"HUB_RESIDENT mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f ({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: eight tech levels, actual repair/trade, warp/average preview, invalidations, quiet arrival, exact cartridge and native pixel parity")

if __name__=="__main__":main()
