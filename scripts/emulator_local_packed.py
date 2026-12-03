#!/usr/bin/env python3
"""Native A/B for the compact local chart raster, using production prep in both ROMs."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import page, state, transition
from emulator_local_precache import guards
from emulator_latency_test import FPS
from profile_startup import symbols

FIXTURES=(("--local-trade-chart",None,69),("--quest-navigator","Daled",70),
          ("--local-low-fuel-quest",None,58),("--local-edge-quest",None,65),
          ("--equipment-overview",None,60),("--map-header-width","Gemulon",94))

def run(rom,initial,target,expected=None,packed=None):
    with TemporaryDirectory(prefix="starport-packed-") as tmp:
        local=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            names=symbols(rom.with_suffix(".noi"))
            calls=[]
            bank,addr=names["st_local_cache_dma_write"]
            def write(_):
                calls.append((p.register_file.A+1,p.memory[0xff44],
                              p.memory[0xff70]&7,p.memory[0xff4f]&1))
            p.hook_register(bank,addr,write,None)
            press(p,"a",settle=1200);page(p,"hub")
            before=cartridge(p)
            if target:
                press(p,"select");press(p,"right");press(p,"select")
                assert "TRACK DESTINATION" in screen_lines(p)
                for _ in range(9):
                    if "> "+target in screen_lines(p):break
                    press(p,"down")
                else:raise AssertionError(screen_lines(p))
                press(p,"a");press(p,"b");press(p,"b");page(p,"hub")
            p.tick(360)
            protected=guards(p)
            if packed is not None:
                ids=bytes(p.memory[4,0xdea0:0xdf8a])
                dynamic=[t for t in ids if t<234]
                assert dynamic==list(range(packed)),(packed,dynamic)
                assert all(t in (234,236,237) or t<packed for t in ids)
                assert all(t!=236 or i<18 for i,t in enumerate(ids))
                assert all(t!=237 or i>=216 for i,t in enumerate(ids))
            out=[];frames=[]
            for key,label in (("b","local-direct"),("start","galaxy"),("start","local-scale"),
                              ("b","hub"),("b","local-repeat"),("b","hub")):
                resident=packed is not None and "--resident-layout" in sys.argv
                if resident and label.startswith("local"):
                    from emulator_local_resident_font import canonical_thin, audit_font
                    audit_font(p,target or "untracked",label+" predecessor",canonical_thin())
                prior=len(calls)
                result=transition(p,key,label,None if expected is None else expected[len(out)])
                if label.startswith("local"):
                    raw=p.memory[0,0x9804]
                    assert raw==ord("/")-32+(0 if resident else 96),(label,raw,resident)
                    if resident:audit_font(p,target or "untracked",label,canonical_thin())
                observed=calls[prior:]
                if label.startswith("local"):
                    if packed is not None:
                        assert len(observed)==1,(label,observed,packed)
                        n,ly,bank,vbk=observed[0]
                        assert n==packed and bank==4 and vbk==1,(label,observed)
                        assert 144<=ly<=(145 if n>64 else 148),(label,observed)
                    else:assert [n for n,*_ in observed]==[64,64,106],(label,observed)
                    if expected is not None:frames.append(result)
                else:assert not observed,(label,observed)
                out.append(state(p))
                assert guards(p)==protected
            assert cartridge(p)==before
            return out,frames
        finally:p.stop(save=False)

def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    fast=[];slow=[]
    for fixture,target,packed in FIXTURES:
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,_=run(reference,initial,target)
        _,old=run(reference,initial,target,expected)
        _,new=run(candidate,initial,target,expected,packed)
        assert len(new)==len(old)==3 and all(a<=b+1 for a,b in zip(new,old)),(fixture,new,old)
        print(f"PACKED {fixture}: {packed} tiles, one GDMA; {new}f vs {old}f",flush=True)
        fast.extend(new);slow.extend(old)
    print(f"PACKED mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f "
          f"({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow)
    print("PASS: one guarded DMA, exact cell patterns/attributes/native RGB/OAM, unrelated WRAM and SRAM")
if __name__=="__main__":main()
