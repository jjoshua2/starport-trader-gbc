#!/usr/bin/env python3
"""Real emulator TIMA timing including staging, VBlank wait and DMA."""
import re
import sys
from pyboy import PyBoy

p=PyBoy(sys.argv[1],window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
try:
    for _ in range(3500):
        p.tick(1,render=False)
        rows=["".join(chr(v+32) for v in p.memory[0x9800+y*32:0x9800+y*32+20]).strip() for y in range(18)]
        if "NORMAL CPU" in rows:break
    else:raise AssertionError(("probe did not finish",rows))
    assert "ALL PAIRS: PASS" in rows,rows
    assert not p.memory[0xff4d]&0x80
    samples=[tuple(map(int,row.split())) for row in rows if re.fullmatch(r"\d+(?: \d+){4}",row)]
    assert [s[0] for s in samples]==list(range(10)),rows
    scale=1024/4194304*1000
    print("PAIR     CPU upload  raw+DMA  byte-mask+DMA  tile-mask+DMA (ms; worst of 4 phases)")
    for n,*vals in samples:print(f"{n:>4} "+" ".join(f"{v*scale:>12.3f}" for v in vals))
    stage=list(map(int,next(row for row in rows if row.startswith("STAGE ")).split()[1:]))
    print("Worst two-hull staging ms (raw, byte-mask, tile-mask):", [round(v*scale,3) for v in stage])
    for i,name in enumerate(("CPU upload","raw+DMA","byte-mask+DMA","tile-mask+DMA"),1):
        print(f"{name}: worst {max(s[i] for s in samples)*scale:.3f} ms, mean of phase maxima {sum(s[i] for s in samples)/10*scale:.3f} ms")
    assert stage[2]<stage[0],"tile-mask staging did not beat raw copy"
    assert max(s[4] for s in samples)<max(s[1] for s in samples),"tile-mask DMA did not beat ordinary CPU upload"
    print("PASS: exact two-hull VRAM for all modes/phases; whole-tile mask staging faster than raw copy")
finally:p.stop(save=False)
