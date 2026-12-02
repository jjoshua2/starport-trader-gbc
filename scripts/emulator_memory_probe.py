#!/usr/bin/env python3
"""Verify the separate 512 KiB diagnostic, never a production ROM."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from pyboy import PyBoy

rom=Path(sys.argv[1])
data=rom.read_bytes()
assert len(data)==32*16384
assert data[0x143] in (0x80,0xc0) and data[0x147:0x14a]==bytes((0x1b,4,3))
assert any(data[16*16384:17*16384]) and any(data[31*16384:32*16384])
with TemporaryDirectory(prefix="starport-memory-probe-") as tmp:
    local=Path(tmp)/"probe.gbc"
    shutil.copyfile(rom,local)
    ram=local.with_suffix(".gbc.ram")
    # A disposable distinctive image detects unintended cartridge writes.
    initial=bytes((i*37+(i>>8))&255 for i in range(32768))
    ram.write_bytes(initial)
    p=PyBoy(str(local),window="null",sound_emulated=False,fast_mode=True)
    p.set_emulation_speed(0)
    try:
        p.tick(600,render=False)
        rows=["".join(chr(v+32) for v in p.memory[0x9800+y*32:0x9800+y*32+20]).strip()
              for y in range(18)]
        assert "WRAM 2-7: PASS" in rows,rows
        assert "COPY 2-7: PASS" in rows,rows
        assert "CHUNKS 1-128: PASS" in rows,rows
        # Check every byte, including the untouched address-dependent
        # guards and bank-end writes, independently of the ROM's readback.
        for bank in range(2,8):
            expected=bytearray(((0xd000+i)>>8 ^ (i&255) ^ bank)&255 for i in range(4096))
            fixed=bytes((bank*29+i*7+0x31)&255 for i in range(128))
            stack=bytes((bank*47+i*11+0x62)&255 for i in range(128))
            expected[0]=fixed[0]
            expected[0x100:0x180]=fixed
            expected[0xf80:]=stack
            if bank==4:
                expected[0x201:0x281]=bytes((128+3*i)&255 for i in range(1,129))
            observed=bytes(p.memory[bank,0xd000:0xdfff])+bytes([p.memory[bank,0xdfff]])
            assert observed==expected, f"Shared WRAM kernel bank {bank} data/guard mismatch"
        assert "ROM 16,31: PASS" in rows,rows
        assert "NO SRAM WRITES" in rows,rows
        assert (p.memory[0xff70]&7)<=1
        assert bytes(p.memory[0xd200:0xd210])==bytes(range(0xa0,0xb0))
        assert not p.memory[0xff4d]&0x80
        # Compare every cartridge SRAM byte, including all four banks.
        for bank in range(4):
            # PyBoy 2.9 rejects a slice whose exclusive end is the
            # next address region. Read the final SRAM byte separately.
            observed=bytes(p.memory[bank,0xa000:0xbfff])+bytes([p.memory[bank,0xbfff]])
            assert observed==initial[bank*8192:(bank+1)*8192],bank
    finally:
        p.stop()
    assert ram.read_bytes()==initial
print("PASS: all six spare WRAM banks and shared copy kernels, exact full-bank guards, restored live stack bank, MBC5 upper ROM banks 16/31, four untouched SRAM banks")
