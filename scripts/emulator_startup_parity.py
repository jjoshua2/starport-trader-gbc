#!/usr/bin/env python3
"""Compare entire fresh-career SRAM records and latency for equivalent ROMs."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
import math
import statistics
from emulator_defeat_test import boot, screen_lines
from emulator_latency_test import wait_hub, check_record, FPS

def run(rom, delay):
    with TemporaryDirectory(prefix="starport-startup-parity-") as directory:
        local=Path(directory)/"parity.gbc"
        shutil.copyfile(rom,local)
        p=boot(local)
        try:
            assert "START: NEW GAME" in screen_lines(p)
            p.tick(delay,render=False)
            frames,_=wait_hub(p,"start",3600,expect_turbo=True)
            stride=check_record(p,0xa000)
            return frames,bytes(p.memory[0,0xa000:0xa000+stride])
        finally:
            p.stop(save=False)

def main():
    candidate,reference=map(Path,sys.argv[1:3])
    current,old=[],[]
    count=int(sys.argv[3]) if len(sys.argv)>3 else 4
    assert 4<=count<=128
    delays=(0,17,59,103)+tuple(113+i*29 for i in range(count-4))
    for delay in delays:
        a,snapshot=run(candidate,delay)
        b,expected=run(reference,delay)
        assert snapshot==expected, ("Fresh career differs",delay,
            next((i for i,(x,y) in enumerate(zip(snapshot,expected)) if x!=y),None),
            len(snapshot),len(expected))
        current.append(a);old.append(b)
        print(f"PASS: seed-delay {delay} entire {len(snapshot)}-byte save identical; optimized {a/FPS:.3f}s, reference {b/FPS:.3f}s")
    print(f"Mean optimized startup {sum(current)/len(current)/FPS:.3f}s vs reference {sum(old)/len(old)/FPS:.3f}s")
    for label,timings in (("optimized",current),("reference",old)):
        ordered=sorted(timings)
        p95=ordered[math.ceil(.95*len(ordered))-1]
        under=sum(t/FPS<2.0 for t in timings)
        print(f"STARTUP_SWEEP {label}: n={len(ordered)} min={ordered[0]/FPS:.3f}s median={statistics.median(ordered)/FPS:.3f}s p95={p95/FPS:.3f}s max={ordered[-1]/FPS:.3f}s sub2={under}/{len(ordered)}")
    # A genuine end-to-end speedup is required; do not hide slower seeds.
    if count>=32:
        assert sum(current)<sum(old),("No mean improvement",current,old)
        assert sorted(current)[math.ceil(.95*count)-1]<=sorted(old)[math.ceil(.95*count)-1],("p95 regressed",current,old)

if __name__=="__main__":
    main()
