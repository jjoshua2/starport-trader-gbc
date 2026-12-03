#!/usr/bin/env python3
"""Exact native A/B for retaining the existing galactic base planes per visit."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, terminal_hud, open_hub_option, save_and_exit_port
from emulator_menu_clear_latency import transition, capture, check_page
from emulator_local_chart_latency import local_rows
from emulator_interrupted_save import cartridge
from emulator_latency_test import FPS
from profile_startup import symbols


def protected(p):
    def region(bank,start):
        return bytes(p.memory[bank,start:0xdfff])+bytes([p.memory[bank,0xdfff]])
    assert (p.memory[0xff70]&7)<=1
    return (region(2,0xd000),region(3,0xd000+324),region(7,0xd000))


def patterns(p):
    # Every visible BG pattern, even when two cells share an ID.
    ids,attrs=capture(p)[0]
    unsigned=p.memory[0xff40]&0x10
    return tuple(bytes(p.memory[(attrs[i]>>3)&1,
        (0x8000+16*ids[i] if unsigned else 0x9000+16*(ids[i] if ids[i]<128 else ids[i]-256)):
        (0x8000+16*ids[i] if unsigned else 0x9000+16*(ids[i] if ids[i]<128 else ids[i]-256))+16])
        for i in (y*32+x for y in range(18) for x in range(20)))


def exercise(rom,initial,fixture,expected=None,candidate=False):
    with TemporaryDirectory(prefix="starport-galactic-visit-") as tmp:
        local=Path(tmp)/"visit.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            names=symbols(rom.with_suffix(".noi"))
            assert ("st_map_visit_reset" in names)==candidate
            scans=[]
            bank,addr=names["st_map_reachable_set"]
            p.hook_register(bank,addr,lambda _:scans.append(p._cycles()),None)
            press(p,"a",settle=1200);check_page(p,"hub")
            before=cartridge(p);guards=protected(p)
            home=terminal_hud(p)[0]
            states=[];timings=[]
            def step(key,label,cold):
                idx=len(states)
                prior=len(scans)
                want=None if expected is None else expected[idx][0]
                result=transition(p,key,label,want)
                now=capture(p),patterns(p)
                if expected is not None:assert now==expected[idx],(fixture,label)
                assert len(scans)-prior==(int(cold) if candidate else 1),(
                    fixture,label,cold,len(scans)-prior)
                assert protected(p)==guards,(fixture,label,"bank ownership")
                states.append(now)
                if expected is not None:timings.append((label,cold,result))
            step("right","navigator",True)
            step("select","technology",True)
            step("select","navigator",False)
            step("select","technology",False)
            step("select","navigator",False)
            # Local chart has an independent cache in banks 4..6. It
            # must not overwrite the existing galactic base in bank 3.
            press(p,"start",settle=100)
            assert local_rows(p)[0].startswith("NAV / LOCAL"),local_rows(p)
            step("start","navigator",False)
            press(p,"b",settle=60);check_page(p,"hub")
            press(p,"left",settle=40);check_page(p,"market-buy")
            if fixture=="--compact-stock":
                press(p,"a",settle=40);check_page(p,"quantity")
                press(p,"a",settle=40);check_page(p,"market-purchase")
                assert "HOLD 1/" in screen_lines(p)[0],screen_lines(p)
                assert cartridge(p)==before
            press(p,"b",settle=60);check_page(p,"hub")
            step("right","navigator",False)
            step("select","technology",False)
            step("select","navigator",False)
            if fixture in ("--compact-stock","--autosave-quiet-voyage"):
                press(p,"a",settle=40);check_page(p,"warp")
                step("b","navigator",False)
            if fixture=="--autosave-quiet-voyage":
                dest=screen_lines(p)[14]
                assert dest!=home
                press(p,"a",settle=40);check_page(p,"warp")
                press(p,"a",settle=1200);check_page(p,"hub")
                assert terminal_hud(p)[0]==dest,(dest,screen_lines(p))
                step("right","navigator",True)
                step("select","technology",True)
                step("select","navigator",False)
            press(p,"b",settle=60);check_page(p,"hub")
            if fixture=="--local-low-fuel-quest":
                open_hub_option(p,"SERVICE SHIP")
                fuel=screen_lines(p)[5]
                press(p,"a",settle=40)
                assert screen_lines(p)[5]!=fuel and screen_lines(p)[5].startswith("Fuel: "),screen_lines(p)
                press(p,"b",settle=60);check_page(p,"hub")
                step("right","navigator",True)
                step("select","technology",True)
                step("select","navigator",False)
                press(p,"b",settle=60);check_page(p,"hub")
            # Explicit save/exit and load at identical planet/fuel must
            # never authorize stale bank3 data. Poison only out of career.
            save_and_exit_port(p)
            saved=cartridge(p)
            p.memory[3,0xd000]^=0xff
            p.memory[3,0xd000+162]^=0xff
            press(p,"a",settle=1200);check_page(p,"hub")
            step("right","navigator",True)
            step("select","technology",True)
            step("select","navigator",False)
            assert cartridge(p)==saved,"read-only navigation wrote SRAM"
            assert protected(p)==guards
            return states,timings,saved
        finally:p.stop(save=False)


def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast=[];slow=[]
    for fixture in ("--compact-stock","--quest-navigator","--local-low-fuel-quest",
                    "--autosave-quiet-voyage"):
        initial=bytearray(subprocess.check_output([planner.resolve(),fixture]))
        initial[8190]=0x87  # official reduced-motion metadata; exact stable frames
        initial=bytes(initial)
        expected,_,saved=exercise(reference,initial,fixture)
        old,b,old_saved=exercise(reference,initial,fixture,expected)
        new,a,new_saved=exercise(candidate,initial,fixture,expected,True)
        assert old==new==expected and old_saved==new_saved==saved,(fixture,"native/SRAM parity")
        assert len(a)==len(b)
        for (label,cold,x),(other,cold_ref,y) in zip(a,b):
            assert (label,cold)==(other,cold_ref)
            assert x<=y+1,(fixture,label,cold,x,y)
            print(f"GALAXY_VISIT {fixture} {label} {'cold' if cold else 'warm'}: {x}f vs {y}f",flush=True)
            if not cold:fast.append(x);slow.append(y)
    assert fast and sum(fast)<sum(slow),(fast,slow)
    print(f"GALAXY_VISIT warm {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f "
          f"({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    print("PASS: exact native map/patterns/SRAM, one scan per cold plane, no scans on warm entries, market/local/warp/refuel/travel/resume invalidation")


if __name__=="__main__":main()
