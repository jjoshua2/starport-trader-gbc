#!/usr/bin/env python3
"""Same-clock A/B for bounded extra idle chart slices (not a host-time benchmark)."""
from pathlib import Path
from tempfile import TemporaryDirectory
import statistics
import subprocess
import sys
import shutil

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


def trial(rom, initial, delay, expected=None, candidate=False):
    with TemporaryDirectory(prefix="starport-multislice-") as tmp:
        path=Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,path)
        path.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(path)
        try:
            assert_speed(p)
            # PyBoy versions may count CPU clocks or base-speed clocks.
            # Calibrate against eight actual CGB display frames.
            begin=p._cycles()
            p.tick(8)
            observed=(p._cycles()-begin)/8
            period=min((70224,140448),key=lambda n:abs(n-observed))
            assert abs(observed-period)<3000,(observed,period)
            names=symbols(rom.with_suffix(".noi"))
            active=[];seals=[];transfers=[];costs=[];gaps=[];counts=[]
            last_audio=None
            units=0
            auditing=True
            errors=[]
            def live_bank():
                assert (p.memory[0xff70]&7)<=1,("spare bank escaped worker",p.memory[0xff70])
            def hook(name,fn):
                bank,addr=names[name]
                # PyBoy Cython callbacks may swallow raised exceptions.
                def checked(context):
                    if errors:return
                    try:fn(context)
                    except Exception as error:errors.append(error)
                p.hook_register(bank,addr,checked,None)
            def audio(_):
                nonlocal last_audio,units
                live_bank()
                assert not active,"audio tick inside private worker"
                now=p._cycles()
                if auditing and units:
                    gap=now-last_audio
                    gaps.append(gap);counts.append(units)
                    assert units<=(3 if candidate else 1),("too many work units per tick",units)
                    assert gap<=period+period*2048//70224,("missed input/audio tick",gap,period)
                last_audio=now;units=0
            def start(_):
                nonlocal units
                live_bank()
                assert not active and last_audio is not None
                assert_speed(p)
                active.append(p._cycles())
                units+=1
            def end(_):
                live_bank()
                assert len(active)==1
                elapsed=p._cycles()-active.pop()
                # Normalize to actual native double-speed CPU clocks.
                cpu=elapsed*140448//period
                costs.append(cpu)
                assert cpu<60000,("single unit exceeds CPU budget",cpu)
            def seal(_):
                if active:seals.append(p._cycles())
            def dma(_):
                transfers.append(p.memory[0xff44])
            hook("st_audio_tick",audio)
            hook("st_local_precache_work",start)
            hook("st_local_precache_slice_end",end)
            hook("st_local_cache_seal",seal)
            hook("st_local_cache_dma_write",dma)
            p.button_press("a")
            ready=None
            for frame in range(1,721):
                p.tick(1)
                if errors:raise RuntimeError('native worker hook failed') from errors[0]
                if frame==2:p.button_release("a")
                if seals and ready is None:ready=frame
                if frame>=22 and (delay is None and ready is not None or
                                  delay is not None and frame>=22+delay):
                    break
            else:raise AssertionError("local preparation did not finish")
            if delay is None:
                # Let the last worker and its next audio boundary finish.
                p.tick(2)
                if errors:raise RuntimeError('native worker hook failed') from errors[0]
                assert not active and gaps and seals
            page(p,"hub",allow_traffic=initial[8190]!=0x87)
            before=cartridge(p);wram=protected(p)
            was_ready=bool(seals);prior=len(transfers)
            auditing=False  # Ordinary synchronous chart rendering may take several frames.
            result=transition(p,"b","local-direct",expected)
            if errors:raise RuntimeError('native worker hook failed') from errors[0]
            if delay is None:
                assert was_ready and len(transfers)>prior,"prepared cache must use DMA"
                assert all(144<=ly<=148 for ly in transfers[prior:]),transfers[prior:]
            assert cartridge(p)==before and protected(p)==wram
            assert not active
            live_bank()
            assert costs and gaps and counts
            print(f"IDLE candidate={candidate} delay={delay} ready={ready} "
                  f"hit={was_ready} units/tick max={max(counts)} "
                  f"max unit={max(costs)} CPU clocks, "
                  f"max tick gap={max(gaps)/period:.4f} frames",flush=True)
            return result,ready,max(counts)
        finally:
            p.stop(save=False)


def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    assert "--clock-pair" in sys.argv,"compare exact native tile patterns"
    readiness=[];early=[];used_extra=False
    for name in ("--local-trade-chart","--local-edge-quest","--local-low-fuel-quest"):
        for reduced in (False,True):
            initial=bytearray(subprocess.check_output([planner.resolve(),name]))
            if reduced:initial[8190]=0x87
            initial=bytes(initial)
            expected,_,_=trial(reference,initial,None)
            old,old_ready,_=trial(reference,initial,None,expected)
            new,new_ready,max_units=trial(candidate,initial,None,expected,True)
            used_extra|=max_units>1
            readiness.append((old_ready,new_ready))
            print(f"MULTISLICE {name} reduced={reduced} ready {old_ready} -> {new_ready}f; "
                  f"prepared entry {old} -> {new}f",flush=True)
            assert new<=old+1,(name,"prepared entry regression",old,new)
            assert new_ready<=0.80*old_ready,(name,"insufficient readiness gain",old_ready,new_ready)
            for delay in (0,30,60,120):
                a,_,_=trial(reference,initial,delay,expected)
                b,_,n=trial(candidate,initial,delay,expected,True)
                used_extra|=n>1
                print(f"MULTISLICE {name} reduced={reduced} delay={delay}: {a} -> {b}f",flush=True)
                assert b<=a+1,(name,delay,"early entry regression",a,b)
                if delay==60:early.append((a,b))
    assert used_extra,"no observed multi-slice tick"
    assert statistics.mean(a-b for a,b in early)>=2,("no meaningful early entry gain",early)
    print(f"MULTISLICE readiness mean {statistics.mean(a for a,b in readiness)/FPS:.3f}s -> "
          f"{statistics.mean(b for a,b in readiness)/FPS:.3f}s; "
          f"one-second idle entry mean {statistics.mean(a for a,b in early):.2f} -> "
          f"{statistics.mean(b for a,b in early):.2f}f",flush=True)
    # Existing dense-fixture harness independently checks actual DMA chunks
    # and exact patterns/OAM/SRAM, including a tracked long quest name.
    from emulator_local_dense_limits import CASES,run
    for name,target,chunks in CASES:
        initial=subprocess.check_output([planner.resolve(),name])
        expected,_=run(reference,initial,name,target,chunks,packed=True)
        _,old=run(reference,initial,name,target,chunks,expected,True)
        _,new=run(candidate,initial,name,target,chunks,expected,True)
        assert len(old)==len(new) and all(b<=a+1 for a,b in zip(old,new)),(name,old,new)
    print("PASS: meaningful same-clock readiness/early-opening gain, exact native output, "
          "bounded per-unit and full-loop work, untouched SRAM and reserved WRAM",flush=True)


if __name__=="__main__":
    main()
