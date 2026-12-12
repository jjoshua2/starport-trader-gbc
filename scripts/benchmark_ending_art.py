#!/usr/bin/env python3
"""Same-source raw/packed ending art A/B on identical completed careers."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import shutil
import subprocess

from emulator_defeat_test import boot, press, screen_lines, title_state, open_title_menu
from emulator_ending_art_test import check_ending_art
from emulator_interrupted_save import cartridge
from report_rom_banks import bank_budget, BANK_SIZE

FIXTURES=(
    ("--preview-charter","moon","SETTLEMENT FOUNDED"),
    ("--ending-defeated","defeat","SHIP DESTROYED"),
    ("--ending-retired","retire","CAREER COMPLETE"),
)


def interactive_clock(rom):
    # Historical comparison ROMs only boost during loads. Shipping builds
    # stay in double speed. Check KEY1 against the actual compiler policy.
    flags = rom.with_suffix(".gbc.build-config").read_text().splitlines()
    return "-DST_ALWAYS_DOUBLE_SPEED" in flags


def complete(p,key,title,limit,redraw,fast):
    p.button_press(key)
    try:
        for frame in range(1,limit+1):
            p.tick(1,render=False)
            if frame==2:
                p.button_release(key)
            turbo=bool(p.memory[0xFF4D]&0x80)
            if redraw:
                assert turbo==fast, "Ending redraw changed clock mode"
            rows=screen_lines(p)
            if turbo==fast and rows[8]==title and rows[16:18]==["Start: New game","A: Rankings B: Title"]:
                p.button_release(key)
                p.tick(2,render=True)
                return frame
        raise AssertionError((title,key,limit,rows))
    finally:
        p.button_release(key)


def measure(rom,raw,kind,title,delay):
    with TemporaryDirectory(prefix="starport-ending-ab-") as temp:
        local=Path(temp)/"result.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(raw)
        p=boot(local)
        try:
            assert title_state(p)=="result"
            p.tick(delay,render=False)
            fast=interactive_clock(rom)
            cold=complete(p,"a",title,120,False,fast)
            art=check_ending_art(p,kind)
            pixels=p.screen.image.convert("RGB").tobytes()
            rows=screen_lines(p)
            # Cancel replacement: isolates interactive drawing,
            # without flash writes, scoring, RNG or the cold-load path.
            press(p,"start")
            assert "START A NEW CAREER" in screen_lines(p)
            redraw=complete(p,"b",title,30,True,fast)
            assert check_ending_art(p,kind)==art
            assert p.screen.image.convert("RGB").tobytes()==pixels
            assert cartridge(p)==raw,"Viewing an ending changed SRAM"
            return cold,redraw,pixels,rows[:2]+rows[8:]
        finally:
            p.stop(save=False)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packed",type=Path)
    parser.add_argument("raw",type=Path)
    parser.add_argument("planner",type=Path)
    args=parser.parse_args()
    assert interactive_clock(args.packed)==interactive_clock(args.raw), "Mismatched clock policies"
    packed_bank=bank_budget(args.packed.with_suffix(".map").read_text(), args.packed.stat().st_size//BANK_SIZE)[4]["code_bytes"]
    raw_bank=bank_budget(args.raw.with_suffix(".map").read_text(), args.raw.stat().st_size//BANK_SIZE)[4]["code_bytes"]
    saving=raw_bank-packed_bank
    print(f"Ending bank 4 raw {raw_bank} B, packed {packed_bank} B, net saving {saving} B",flush=True)
    failed=[]
    for fixture,kind,title in FIXTURES:
        snapshot=subprocess.check_output([args.planner.resolve(),fixture])
        for delay in (0,7,19,31):
            ref=measure(args.raw,snapshot,kind,title,delay)
            got=measure(args.packed,snapshot,kind,title,delay)
            assert got[2:]==ref[2:],(kind,delay,"Rendered image or text differs")
            print(f"{kind} phase={delay:2d}: cold raw/packed {ref[0]}/{got[0]}f; "
                  f"redraw raw/packed {ref[1]}/{got[1]}f",flush=True)
            # Rare scenes can tolerate at most two extra frames, while
            # ordinary UI stays within 12 frames and cold load stays quick.
            if got[1]>12 or got[1]>ref[1]+2 or got[0]>ref[0]+2:
                failed.append((kind,delay,ref[:2],got[:2]))
    assert saving>=512,"Not enough linked space saved to justify a decoder"
    assert not failed,("Compression latency budget exceeded",failed)
    print("PASS: all 12 matched scenes, full pixels, SRAM, linked savings and latency")


if __name__=="__main__":
    main()
