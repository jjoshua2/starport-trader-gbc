#!/usr/bin/env python3
"""Compare entire fresh-career SRAM records and latency for equivalent ROMs."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import sys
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
    candidate=Path(sys.argv[1])
    if len(sys.argv)==3 and sys.argv[2]=="--sweep":
        delays=tuple(range(0,32*17,17))
        samples=[]
        for delay in delays:
            frames,_=run(candidate,delay)
            samples.append(frames/FPS)
            print(f"STARTUP sweep delay {delay}: {frames} frames ({frames/FPS:.3f}s)")
        print(f"STARTUP sweep: n={len(samples)} mean={statistics.mean(samples):.3f}s "
              f"median={statistics.median(samples):.3f}s max={max(samples):.3f}s "
              f"under_2s={sum(s<2 for s in samples)}/{len(samples)}")
        return
    reference=Path(sys.argv[2])
    current,old=[],[]
    for delay in (0,17,59,103):
        a,snapshot=run(candidate,delay)
        b,expected=run(reference,delay)
        assert snapshot==expected, ("Fresh career differs",delay,
            next((i for i,(x,y) in enumerate(zip(snapshot,expected)) if x!=y),None),
            len(snapshot),len(expected))
        current.append(a);old.append(b)
        print(f"PASS: seed-delay {delay} entire {len(snapshot)}-byte save identical; optimized {a/FPS:.3f}s, reference {b/FPS:.3f}s")
    print(f"Mean optimized startup {sum(current)/len(current)/FPS:.3f}s vs reference {sum(old)/len(old)/FPS:.3f}s")

if __name__=="__main__":
    main()
