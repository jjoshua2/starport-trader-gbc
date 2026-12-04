#!/usr/bin/env python3
"""A/B startup where only quest/crew seeds intentionally differ."""
from pathlib import Path
import math
import statistics
import sys
from emulator_startup_parity import run, FPS

# GBC save codec: header 14, 120 worlds x 18 bytes, seven high-stock
# overflow rows x 11, then six wormhole IDs and four RNG state bytes.
# Raw tail begins with cargo[10], buy_price[10], sell_price[10], credits.
# Header CRC differs legitimately; lengths, version, sequence must match.
CORE_END=14+120*18+7*11+6+4+3*20+4

def main():
    candidate,reference=map(Path,sys.argv[1:3])
    current,old=[],[]
    changed=0
    for delay in (0,17,59,103)+tuple(113+i*29 for i in range(28)):
        a,snapshot=run(candidate,delay)
        b,expected=run(reference,delay)
        assert len(snapshot)==len(expected) and len(snapshot)>CORE_END
        assert snapshot[:12]==expected[:12], ("header",delay)
        assert snapshot[14:CORE_END]==expected[14:CORE_END], ("galaxy, RNG, quotes or initial credits changed",delay)
        changed+=snapshot!=expected
        current.append(a);old.append(b)
        print(f"PASS: seed-delay {delay}: core galaxy/market/RNG identical, optimized {a/FPS:.3f}s vs {b/FPS:.3f}s")
    assert changed==32, ("expected independently different quest/crew placement",changed)
    for name,times in (("optimized",current),("reference",old)):
        print(f"QUEST_SEED_SWEEP {name}: n={len(times)} mean={statistics.mean(times)/FPS:.3f}s median={statistics.median(times)/FPS:.3f}s p95={sorted(times)[math.ceil(.95*len(times))-1]/FPS:.3f}s max={max(times)/FPS:.3f}s")
    assert sum(current)<sum(old), ("no mean speedup",current,old)
    assert sorted(current)[30]<=sorted(old)[30], ("p95 regressed",current,old)

if __name__=="__main__":
    main()
