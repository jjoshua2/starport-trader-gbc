#!/usr/bin/env python3
"""Verify and time the actual SM83 mask decoder, not host execution."""
from pathlib import Path
import re
import sys
from pyboy import PyBoy

rom=Path(sys.argv[1])
p=PyBoy(str(rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
try:
    for _ in range(1500):
        p.tick(1,render=False)
        rows=["".join(chr(v+32) for v in p.memory[0x9800+y*32:0x9800+y*32+20]).strip() for y in range(18)]
        if "NORMAL CPU" in rows:
            break
    else:
        raise AssertionError(("probe did not finish",rows))
    assert "ALL HULLS: PASS" in rows,rows
    assert not p.memory[0xff4d]&0x80,"not normal-speed CGB"
    samples=[tuple(map(int,row.split())) for row in rows if re.fullmatch(r"\d+(?: \d+){5}",row)]
    assert len(samples)==10 and [s[0] for s in samples]==list(range(10)),rows
    tick_ms=1024/4194304*1000
    print("HULL    C decode  ASM decode  raw upload  C+upload  ASM+upload (ms)")
    for n,*values in samples:
        print(f"{n:>4} "+" ".join(f"{v*tick_ms:>10.3f}" for v in values))
    extra=int(next(row.split(": ")[1] for row in rows if row.startswith("MAX EXTRA: ")))
    worst_decode=max(s[2] for s in samples)
    # A tick of quantization on each timed operation: conservative margin
    # for two hulls, over the sampled PPU phases (not exhaustive hardware).
    bound=2*(extra+2)*tick_ms
    print(f"Mean decode speedup: {sum(s[1] for s in samples)/sum(s[2] for s in samples):.2f}x")
    print(f"Max measured two-hull decode estimate: {2*(worst_decode+1)*tick_ms:.3f} ms")
    print(f"Two-hull extra upload estimate incl quantization margin: {bound:.3f} ms")
    assert sum(s[2] for s in samples)<sum(s[1] for s in samples),"ASM decoder not faster"
    assert bound<70224/4194304*1000,"Added upload cost exceeded one frame in sampled phases"
    print("PASS: all 10 exact payloads and active-LCD uploads, normal speed; assembly adds less than one frame over sampled raw uploads")
finally:
    p.stop(save=False)
