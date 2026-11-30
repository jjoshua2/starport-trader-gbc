#!/usr/bin/env python3
"""Round-trip full 16-bit world stocks through a real cartridge purchase."""
from pathlib import Path
from tempfile import TemporaryDirectory
from binascii import crc_hqx
import re
import shutil
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, open_hub_option

BANK=8192
SCHEMA=int(re.search(r'^#define ST_SAVE_VERSION\s+(\d+)u',
    (Path(__file__).resolve().parents[1]/'src/save_codec.h').read_text(),re.M).group(1))

def snapshot(planner, raw):
    rows=subprocess.check_output([planner.resolve(),"--stock-snapshot"],input=raw[:BANK]).decode().splitlines()
    assert len(rows)==121,rows
    return int(rows[0]),[list(map(int,row.split())) for row in rows[1:]]

def checked_record(raw, offset):
    header=raw[offset:offset+14]
    assert header[:4]==b"STG1" and int.from_bytes(header[4:6],"little")==SCHEMA,header
    size=int.from_bytes(header[6:8],"little")
    assert crc_hqx(header[4:12]+raw[offset+14:offset+14+size],0xffff)==int.from_bytes(header[12:14],"little")
    return size+14

def main(rom, planner):
    with TemporaryDirectory(prefix="starport-compact-stock-") as tmp:
        local=Path(tmp)/"stock.gbc"
        shutil.copyfile(rom,local)
        ram=local.with_suffix(".gbc.ram")
        initial=subprocess.check_output([planner.resolve(),"--compact-stock"])
        ram.write_bytes(initial)
        current,expected=snapshot(planner,initial)
        assert expected[current][0]==512
        assert expected[(current+1)%120][0]==1025 and expected[(current-1)%120][1]==300
        stride=checked_record(initial,0)
        assert stride<3100,stride
        p=boot(local)
        press(p,"a",settle=1200)
        open_hub_option(p,"MARKET")
        assert int(screen_lines(p)[4].split()[-1])==512,screen_lines(p)
        press(p,"a")
        press(p,"a",settle=1200)
        assert int(screen_lines(p)[4].split()[-1])==511,screen_lines(p)
        p.stop()
        saved=ram.read_bytes()
        assert checked_record(saved,0)==stride and checked_record(saved,stride)==stride
        expected[current][0]-=1
        assert snapshot(planner,saved)==(current,expected),"GBC save changed other stocks or lost high bytes"
        assert saved[BANK:]==initial[BANK:],"Save modified another player's bank"
        p=boot(local)
        press(p,"a",settle=1200)
        open_hub_option(p,"MARKET")
        assert int(screen_lines(p)[4].split()[-1])==511,screen_lines(p)
        p.stop(save=False)
    print(f"PASS: full 16-bit stock snapshot, purchase and cold reload; record {stride} bytes, {BANK-2*stride} bytes free per player")

if __name__=="__main__":
    main(Path(sys.argv[1]),Path(sys.argv[2]))
