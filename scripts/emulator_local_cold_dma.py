#!/usr/bin/env python3
"""Same-clock A/B of complete cold/partial raster publication.

Both ROMs use the same multi-slice background scheduler. Observe actual
controller-driven chart entry, complete native state, and guarded DMA;
never set cache metadata or mutate gameplay state in the emulator.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_clock_policy import assert_speed
from emulator_defeat_test import boot
from emulator_interrupted_save import cartridge
from emulator_local_chart_latency import page, transition
from emulator_latency_test import FPS
from profile_startup import symbols


def protected(p):
    def tail(bank, offset):
        return bytes(p.memory[bank, 0xd000+offset:0xdfff])+bytes([p.memory[bank, 0xdfff]])
    return (tail(2,0),tail(7,0),tail(4,4007),tail(6,157))


def cache_state(p):
    ids=bytes(p.memory[4,0xdea0:0xdea0+234])
    dynamic=[i for i in ids if i<234]
    assert dynamic==list(range(len(dynamic))),dynamic
    assert all(i in (234,236,237) or i<234 for i in ids),ids
    pixels=bytes(p.memory[4,0xd000:0xd000+16*len(dynamic)])
    count=p.memory[6,0xd000]
    assert 0<count<=39,count
    markers=bytes(p.memory[6,0xd000:0xd001+4*count])
    return ids,pixels,markers


def run(rom,initial,delay,expected=None,experimental=False):
    with TemporaryDirectory(prefix="starport-cold-dma-") as tmp:
        local=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            assert_speed(p)
            names=symbols(rom.with_suffix(".noi"))
            events=[];errors=[]
            def hook(name,fn):
                bank,addr=names[name]
                def checked(_):
                    if errors:return
                    try:fn()
                    except Exception as e:errors.append(e)
                p.hook_register(bank,addr,checked,None)
            def dma():
                count=p.register_file.A+1
                ly=p.memory[0xff44]
                assert 1<=count<=106,(count,ly)
                assert 144<=ly<=(145 if count>64 else 148),(count,ly)
                assert (p.memory[0xff70]&7)==4
                assert p.memory[0xff4f]&1
                events.append(("dma",count))
            hook("st_local_cache_dma_write",dma)
            hook("st_local_cache_seal",lambda:events.append(("seal",0)))
            hook("st_draw_local_chart",lambda:events.append(("draw",0)))
            if experimental:
                def before_publish():
                    # No inherited scene tile IDs may be visible in the
                    # plotting rectangle during the staged cold render.
                    for y in range(2,15):
                        a=0x9800+32*y+1
                        assert bytes(p.memory[0,a:a+18])==bytes([234])*18,(y,"unblanked plot")
                    events.append(("publish",0))
                hook("st_local_cache_publish_raster",before_publish)
            p.button_press("a")
            for frame in range(1,721):
                p.tick(1)
                if errors:raise RuntimeError("native hook failed") from errors[0]
                if frame==2:p.button_release("a")
                if frame>=22 and (delay is None and any(k=="seal" for k,_ in events)
                                  or delay is not None and frame>=22+delay):
                    break
            else:raise AssertionError("idle preparation timeout")
            if delay is None:p.tick(2)
            page(p,"hub")
            before=cartridge(p);wram=protected(p)
            result=transition(p,"b","local-direct",expected)
            if errors:raise RuntimeError("native hook failed") from errors[0]
            assert (p.memory[0xff70]&7)<=1
            assert cartridge(p)==before and protected(p)==wram
            index=next(i for i,(k,_) in enumerate(events) if k=="draw")
            prepared=any(k=="seal" for k,_ in events[:index])
            after=events[index+1:]
            transfers=[count for k,count in after if k=="dma"]
            state=cache_state(p)
            n=len(state[1])//16
            if prepared or experimental:
                assert sum(transfers)==n,(prepared,experimental,transfers,n)
            else:assert not transfers,(prepared,transfers)
            if not prepared:
                assert sum(k=="seal" for k,_ in after)==1,after
                if experimental:
                    seal=next(i for i,(k,_) in enumerate(after) if k=="seal")
                    assert sum(k=="publish" for k,_ in after)==1,after
                    assert all(k!="dma" for k,_ in after[seal+1:]),after
            else:assert not any(k=="seal" for k,_ in after),after
            print(f"COLD_DMA delay={delay} candidate={experimental} prepared={prepared} "
                  f"dynamic={n} transfers={transfers} frames={result if expected is not None else 'reference'}",flush=True)
            return result,state,prepared
        finally:p.stop(save=False)


def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    assert "--clock-pair" in sys.argv,"require exact referenced tile patterns"
    assert "st_local_cache_publish_raster" in symbols(candidate.with_suffix(".noi"))
    assert "st_local_cache_publish_raster" not in symbols(reference.with_suffix(".noi"))
    cold=[];partial=[];warm=[]
    for fixture in ("--local-trade-chart","--local-edge-quest","--local-low-fuel-quest",
                    "--local-dense-110","--local-dense-132"):
        for reduced in (False,True):
            data=bytearray(subprocess.check_output([planner.resolve(),fixture]))
            if reduced:data[8190]=0x87
            initial=bytes(data)
            expected,state,_=run(reference,initial,None)
            for delay in (0,30,60,None):
                a,old,old_prepared=run(reference,initial,delay,expected)
                b,new,new_prepared=run(candidate,initial,delay,expected,True)
                assert old==new==state,(fixture,reduced,delay,"raster/marker cache mismatch")
                assert old_prepared==new_prepared,(fixture,reduced,delay,"different scheduler path")
                assert b<=a+1,(fixture,reduced,delay,a,b)
                if delay==0:
                    assert not old_prepared
                    cold.append((a,b))
                elif old_prepared:warm.append((a,b))
                else:partial.append((a,b))
                print(f"COLD_PAIR {fixture} reduced={reduced} delay={delay} {a}->{b}f",flush=True)
    for label,pairs in (("immediate",cold),("partial",partial),("prepared",warm)):
        assert pairs,label
        a=statistics.mean(x for x,y in pairs);b=statistics.mean(y for x,y in pairs)
        print(f"COLD_MEAN {label} n={len(pairs)} {a:.2f}->{b:.2f}f "
              f"({1000*a/FPS:.1f}->{1000*b/FPS:.1f}ms)",flush=True)
    assert statistics.mean(a-b for a,b in cold)>=2,("insufficient immediate benefit",cold)
    print("PASS: immediate-entry improvement, exact full native/cache/SRAM parity, guarded DMA and unchanged prepared path",flush=True)


if __name__=="__main__":
    main()
