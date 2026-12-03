#!/usr/bin/env python3
"""Native boundary coverage for unusually dense, genuinely generated maps."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import page, state, transition
from emulator_local_precache import guards
from emulator_local_resident_font import audit_font, canonical_thin
from profile_startup import symbols

CASES=(("--local-dense-110",None,[106,4]),
       ("--local-dense-132","Daled",[106,22,4]))

def run(rom,initial,fixture,target,chunks,expected=None,packed=False):
    with TemporaryDirectory(prefix="starport-dense-limits-") as tmp:
        cart=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,cart)
        cart.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(cart)
        try:
            names=symbols(rom.with_suffix(".noi"))
            assert "st_local_precache_work" in names
            assert ("st_local_font_dma_transfer" not in names)==packed
            calls=[];seals=[]
            def write(_):
                calls.append((p.register_file.A+1,p.memory[0xff44],
                              p.memory[0xff70]&7,p.memory[0xff4f]&1))
            bank,addr=names["st_local_cache_dma_write"]
            p.hook_register(bank,addr,write,None)
            bank,addr=names["st_local_cache_seal"]
            p.hook_register(bank,addr,lambda _:seals.append(p._cycles()),None)
            press(p,"a",settle=1200);page(p,"hub")
            before=cartridge(p)
            if target:
                press(p,"select");press(p,"right");press(p,"select")
                assert "TRACK DESTINATION" in screen_lines(p),screen_lines(p)
                for _ in range(9):
                    if "> "+target in screen_lines(p):break
                    press(p,"down")
                else:raise AssertionError(screen_lines(p))
                press(p,"a");press(p,"b");press(p,"b");page(p,"hub")
            p.tick(360)
            assert seals,"expected sealed prepared raster"
            protected=guards(p)
            if packed:
                ids=bytes(p.memory[4,0xdea0:0xdf8a])
                dynamic=[t for t in ids if t<234]
                assert dynamic==list(range(sum(chunks))),(fixture,dynamic,chunks)
                assert all(t in (234,236,237) or t<sum(chunks) for t in ids)
            out=[];frames=[]
            for key,label in (("b","local-direct"),("start","galaxy"),("start","local-scale"),
                              ("b","hub"),("b","local-repeat"),("b","hub")):
                prior=len(calls)
                if packed and label.startswith("local"):
                    audit_font(p,fixture,label+" predecessor",canonical_thin())
                result=transition(p,key,label,None if expected is None else expected[len(out)])
                observed=calls[prior:]
                if label.startswith("local"):
                    lengths=chunks if packed else [64,64,106]
                    assert [n for n,*_ in observed]==lengths,(fixture,label,observed,lengths)
                    assert all(bank==4 and vbk==1 and 144<=ly<=(145 if n>64 else 148)
                               for n,ly,bank,vbk in observed),(fixture,label,observed)
                    if packed:audit_font(p,fixture,label,canonical_thin())
                    if expected is not None:frames.append(result)
                    print(f"DENSE {fixture} {label}: {lengths}, LCDC mode {p.memory[0xff40]&0x10}, "
                          f"{result if expected is not None else 'baseline'}",flush=True)
                else:assert not observed,(fixture,label,observed)
                out.append(state(p))
                assert guards(p)==protected
            assert cartridge(p)==before
            return out,frames
        finally:p.stop(save=False)

def main():
    assert "--combined-layout" in sys.argv,"intentional HUD/raster remap must use per-cell parity"
    candidate,reference,planner=map(Path,sys.argv[1:4])
    for fixture,target,chunks in CASES:
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,_=run(reference,initial,fixture,target,chunks)
        _,old=run(reference,initial,fixture,target,chunks,expected)
        _,new=run(candidate,initial,fixture,target,chunks,expected,True)
        assert len(new)==len(old)==3 and all(a<=b+1 for a,b in zip(new,old)),(fixture,new,old)
        print(f"DENSE {fixture}: {sum(chunks)} dynamic tiles, {new}f vs {old}f",flush=True)
    print("PASS: 106+4 and 106+22+4 actual guarded DMA, exact cell patterns/attributes/RGB/OAM and SRAM")
if __name__=="__main__":main()
