#!/usr/bin/env python3
"""Every title prompt, direct action, family selection and refusal on actual ROM."""
# SPDX-License-Identifier: GPL-2.0-or-later
from binascii import crc_hqx
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import sys

from emulator_clock_policy import speed_matches
from emulator_defeat_test import boot, press, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import BANK, cartridge
from emulator_title_art_review import arrays, verify_art, ROOT


def selector(slot):
    return 0xa0 | slot | ((slot ^ 3) << 2)


def fixture(planner, name):
    raw=subprocess.check_output([str(planner),name])
    assert len(raw)==4*BANK
    return raw[:BANK]


def unreadable(bank):
    # Genuine production-encoded career, then corrupt only its commander
    # field while preserving the header/payload CRC. The first title
    # status probe cannot mistake it for an empty slot.
    raw=bytearray(bank)
    size=14+int.from_bytes(raw[6:8],"little")
    changed=0
    for offset in (0,size):
        if raw[offset:offset+4]!=b"STG1":continue
        end=offset+size
        pos=raw.find(b"COMMANDER\0",offset+14,end)
        assert pos>=0, "missing fixture commander"
        raw[pos]=1
        raw[offset+12:offset+14]=crc_hqx(raw[offset+4:offset+12]+raw[offset+14:end],0xffff).to_bytes(2,"little")
        changed+=1
    assert changed
    return raw


def menu(p, slot):
    press(p,"select")
    rows=screen_lines(p)
    assert "CAREER MENU" in rows and f"Active slot: {slot+1}" in rows,rows


def select_slot(p,current,target):
    menu(p,current)
    press(p,"up")
    assert "SELECT CAREER SLOT" in screen_lines(p)
    for _ in range((target-current)%4):
        press(p,"down")
    press(p,"a")
    rows=screen_lines(p)
    assert "CAREER MENU" in rows and f"Active slot: {target+1}" in rows,rows
    press(p,"left")


def direct_resume(p,key):
    p.button_press(key)
    try:
        for frame in range(1,13):
            p.tick(1,render=False)
            if frame==2:p.button_release(key)
            rows=screen_lines(p)
            if rows[17] in HUB_FOOTERS and "> MARKET" in rows and speed_matches(p):
                return frame
        raise AssertionError((key,"direct resume exceeded 12 frames",rows))
    finally:p.button_release(key)


def main(rom,planner,out):
    rom,planner,out=(Path(p).resolve() for p in (rom,planner,out))
    out.mkdir(parents=True,exist_ok=True)
    expected=arrays(ROOT/"src/title_art_tiles.h",True)
    active=fixture(planner,"--dock-tech-7")
    complete=fixture(planner,"--preview-charter")
    corrupt=unreadable(active)
    initial=bytearray(active+bytes(BANK)+complete+corrupt)
    initial[BANK-1]=selector(0)
    with TemporaryDirectory(prefix="starport-title-family-") as tmp:
        local=Path(tmp)/"slots.gbc"
        shutil.copyfile(rom,local)
        ram=local.with_suffix(".gbc.ram")
        ram.write_bytes(initial)
        p=boot(local)
        try:
            verify_art(p,expected,1)
            assert cartridge(p)==bytes(initial)
            # Select all four slots through the actual menu. No writes
            # except the explicitly selected cartridge metadata byte.
            for current,target,prompt in ((0,1,0),(1,2,2),(2,3,1),(3,0,1)):
                select_slot(p,current,target)
                initial[BANK-1]=selector(target)
                verify_art(p,expected,prompt)
                assert cartridge(p)==bytes(initial),(current,target,"slot navigation mutated career")
                p.tick(1,render=True)
                p.screen.image.save(out/f"slot-{target+1}-prompt.png")
                if target==3:
                    press(p,"start")
                    verify_art(p,expected,3)
                    assert cartridge(p)==bytes(initial),"failed resume wrote SRAM"
                    p.tick(1,render=True)
                    p.screen.image.save(out/"unreadable-prompt.png")
                    # START from the unreadable splash opens the menu,
                    # but only a subsequent explicit new game can request
                    # replacement, and cancellation preserves both records.
                    press(p,"start")
                    rows=screen_lines(p)
                    assert "CAREER MENU" in rows and "SAVE UNREADABLE" in rows,rows
                    press(p,"start")
                    assert "career in slot 4?" in screen_lines(p)
                    press(p,"b")
                    assert cartridge(p)==bytes(initial)
                    press(p,"left")
                    verify_art(p,expected,3)
        finally:p.stop(save=False)

        # Cold boots of both direct resume actions. Observe the full hub
        # and normal speed, never a guessed title screenshot or RAM patch.
        for key in ("a","start"):
            ram.write_bytes(initial)
            p=boot(local)
            try:
                verify_art(p,expected,1)
                frames=direct_resume(p,key)
                assert cartridge(p)==bytes(initial)
                print(f"TITLE_DIRECT_RESUME {key}: {frames}f",flush=True)
            finally:p.stop(save=False)

        # Persist selector explicitly; cold boot completed result with A
        # and START, then return without new scoring or replacement.
        initial[BANK-1]=selector(2)
        for key in ("a","start"):
            ram.write_bytes(initial)
            p=boot(local)
            try:
                verify_art(p,expected,2)
                press(p,key,settle=900)
                rows=screen_lines(p)
                assert "SETTLEMENT FOUNDED" in rows and "Credits: 1234" in rows,rows
                assert cartridge(p)==bytes(initial),"result viewing changed SRAM"
                press(p,"b")
                verify_art(p,expected,2)
            finally:p.stop(save=False)

        # Starting from an empty selected slot must create only that
        # slot, with the other three records and selector byte intact.
        initial[BANK-1]=selector(1)
        ram.write_bytes(initial)
        p=boot(local)
        try:
            verify_art(p,expected,0)
            press(p,"a",settle=1200)
            rows=screen_lines(p)
            assert rows[17] in HUB_FOOTERS and "Credits: 1000" in rows,rows
            after=cartridge(p)
            assert after[:BANK]==initial[:BANK] and after[2*BANK:]==initial[2*BANK:]
            assert after[BANK:BANK+4]==b"STG1" and after[BANK:2*BANK]!=initial[BANK:2*BANK]
        finally:p.stop(save=False)
    print("PASS: all four title prompts, direct A/START resume and completed result, isolated slot selection, corrupt save refusal/cancel and empty-slot start")


if __name__=="__main__":
    main(*sys.argv[1:])
