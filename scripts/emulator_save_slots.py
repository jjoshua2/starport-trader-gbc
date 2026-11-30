#!/usr/bin/env python3
"""Use the real controller to exercise three independent MBC5 save banks."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_defeat_test import boot, press, screen_lines, open_hub_option

BANK=8192
SETTLE=1100

def select_slot(p, current, target):
    press(p,"up",settle=SETTLE)
    assert "SELECT CAREER SLOT" in screen_lines(p),screen_lines(p)
    for _ in range((target-current)%3):
        press(p,"down",settle=SETTLE)
    press(p,"a",settle=SETTLE)
    assert f"UP:SLOTS {target+1} R:HELP" in screen_lines(p),screen_lines(p)

def verify_credits(p, credits):
    assert f"Credits: {credits}" in screen_lines(p),screen_lines(p)

def save_to_title(p):
    press(p,"b",settle=SETTLE)
    assert "A: CONTINUE" in screen_lines(p),screen_lines(p)

def main(build_rom):
    with TemporaryDirectory(prefix="starport-slots-") as temp:
        rom=Path(temp)/"slots.gbc"
        shutil.copyfile(build_rom,rom)
        ram=rom.with_suffix(".gbc.ram")
        # A nonzero sentinel makes even accidental clearing of the reserved
        # fourth bank detectable. Do not write any live career bytes.
        reserved=bytes((i*17+3)%256 for i in range(BANK))
        ram.write_bytes(bytes(3*BANK)+reserved)
        p=boot(rom)
        for slot in range(3):
            if slot:select_slot(p,slot-1,slot)
            assert "A: CONTINUE" not in screen_lines(p)
            if slot:
                press(p,"select")
                press(p,"select")
                for _ in range(slot):press(p,"down")
                press(p,"a")
                assert ("BOMMANDER" if slot==1 else "AOMMANDER") in screen_lines(p),screen_lines(p)
                press(p,"a",settle=6000)
            else:press(p,"start",settle=6000)
            verify_credits(p,1000)
            if slot:
                open_hub_option(p,"BANK")
                for _ in range(slot):press(p,"a",settle=SETTLE)
                press(p,"b",settle=SETTLE)
            verify_credits(p,1000+500*slot)
            save_to_title(p)
        p.stop()
        raw=ram.read_bytes()
        assert len(raw)==4*BANK,len(raw)
        assert raw[3*BANK:]==reserved,"Reserved bank changed during initial saves"
        for slot in range(3):
            base=slot*BANK
            assert raw[base:base+4]==b"STG1"
        p=boot(rom)
        press(p,"up",settle=SETTLE)
        assert all(name in screen_lines(p) for name in ("COMMANDER","BOMMANDER","AOMMANDER")),screen_lines(p)
        press(p,"b",settle=SETTLE)
        for slot in range(3):
            if slot:select_slot(p,slot-1,slot)
            press(p,"a",settle=SETTLE)
            verify_credits(p,1000+500*slot)
            save_to_title(p)
        p.stop()
        # Corrupt only the newest copy of career 2. Both copies contain the
        # last balance (B at the hub saved it again); other banks must survive.
        raw=bytearray(ram.read_bytes())
        base=BANK
        stride=14+int.from_bytes(raw[base+6:base+8],"little")
        other=base+stride
        assert raw[other:other+4]==b"STG1"
        newest=max((base,other),key=lambda x:int.from_bytes(raw[x+8:x+12],"little"))
        raw[newest+14+100]^=0x80
        ram.write_bytes(raw)
        p=boot(rom)
        press(p,"a",settle=SETTLE);verify_credits(p,1000)
        save_to_title(p)
        select_slot(p,0,1)
        press(p,"a",settle=SETTLE);verify_credits(p,1500)
        save_to_title(p)
        # Cancel replacement of career 2; then replace it only.
        press(p,"start",settle=SETTLE)
        assert "career in slot 2?" in screen_lines(p)
        press(p,"b",settle=SETTLE)
        press(p,"a",settle=SETTLE);verify_credits(p,1500)
        save_to_title(p)
        press(p,"start",settle=SETTLE)
        press(p,"a",settle=6000);verify_credits(p,1000)
        save_to_title(p)
        select_slot(p,1,2)
        press(p,"a",settle=SETTLE);verify_credits(p,2000)
        save_to_title(p)
        p.stop()
        final=ram.read_bytes()
        assert final[3*BANK:]==reserved,"Reserved bank was modified"
        # Select and retire two separate careers; rankings are a shared view,
        # and revisiting them must not insert duplicate entries.
        p=boot(rom)
        for slot in range(2):
            if slot:select_slot(p,0,1)
            press(p,"a",settle=SETTLE)
            open_hub_option(p,"CAREER")
            press(p,"a",settle=SETTLE)
            press(p,"a",settle=SETTLE)
            assert "CAREER COMPLETE" in screen_lines(p),screen_lines(p)
            press(p,"b",settle=SETTLE)
        press(p,"down",settle=SETTLE)
        rows=screen_lines(p)
        assert "1. RETIRED" in rows and "2. RETIRED" in rows and "3. EMPTY" in rows,rows
        press(p,"b",settle=SETTLE)
        press(p,"down",settle=SETTLE)
        assert screen_lines(p)==rows
        p.stop()
    print("PASS: three independent MBC5 careers, cold boot, rollback, replacement, shared rankings and reserved bank")

if __name__=="__main__":
    main(Path(sys.argv[1]))
