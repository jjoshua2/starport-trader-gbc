#!/usr/bin/env python3
"""Independent name lists, cancellation, duplicate guard and cold resume."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_clock_policy import assert_speed
from emulator_defeat_test import open_title_menu
from emulator_defeat_test import boot, press, screen_lines, open_hub_option, save_and_exit_port


def options(p):
    rows = screen_lines(p)
    assert rows[0] == "CHOOSE CAPTAIN", rows
    parts = [row.replace(">", "").replace("*", "").split() for row in rows[7:12]]
    assert all(len(row) == 2 for row in parts), rows
    first, last = map(list, zip(*parts))
    assert len(set(first)) == len(set(last)) == 5, rows
    return first, last


def tiles(p, bank):
    return tuple(bytes(p.memory[bank,0x9800+32*y:0x9800+32*y+20]) for y in range(18))

def screen(p):
    p.tick(1)
    return (tiles(p,0),tiles(p,1),p.screen.image.convert("RGB").tobytes())

def registry_pixels(p):
    assert b"".join(tiles(p,0)[1:5]) == bytes(range(80))
    assert tiles(p,1)[1:5] == (bytes([11]*5+[12]*2+[14]*6+[12]*2+[11]*5),)*4
    vista = p.screen.image.convert("RGB").crop((0,8,160,40))
    assert len(vista.getcolors()) >= 8
    return vista.tobytes()


def assert_focus(p, first, last, active):
    attrs=tiles(p,1)
    assert attrs[0]==attrs[6]==bytes([1])*20
    assert attrs[5]==bytes([2])*20 and attrs[17]==bytes([7])*20
    for row in range(5):
        assert attrs[7+row][:10]==bytes([1 if active==0 else 2] if row==first else [0])*10
        assert attrs[7+row][10:]==bytes([1 if active==1 else 2] if row==last else [0])*10
    assert attrs[16]==bytes([5])*20

def measure(p,key,expected):
    p.button_press(key)
    for frame in range(1,25):
        p.tick(1,render=False)
        if frame==2:p.button_release(key)
        assert_speed(p)
        if tiles(p,0)==expected[0] and tiles(p,1)==expected[1]:
            p.button_release(key)
            p.tick(4)
            assert screen(p)==expected,"partial update differs from settled pixels"
            return frame
    p.button_release(key)
    raise AssertionError((key,screen_lines(p)))

def main(build_rom):
    with TemporaryDirectory(prefix="starport-captain-picker-") as temp:
        rom = Path(temp) / "picker.gbc"
        shutil.copyfile(build_rom, rom)
        p = boot(rom)
        open_title_menu(p)
        press(p, "select")
        assert "AUTO NAME" in screen_lines(p)
        press(p, "select")
        f, l = options(p)
        chosen_sky=registry_pixels(p)
        assert_focus(p,0,0,0)
        initial=screen(p)
        press(p,"down")
        assert_focus(p,1,0,0)
        moved=screen(p)
        press(p,"up")
        assert screen(p)==initial
        frames=measure(p,"down",moved)
        assert frames<=8,frames
        press(p, "right")
        assert_focus(p,1,0,1)
        press(p, "down")
        assert_focus(p,1,1,1)
        assert screen_lines(p)[5] == f"{f[1]} {l[1]}"
        press(p, "start")
        assert_focus(p,1,0,1)
        f2, l2 = options(p)
        assert f2 == f and l2 != l
        assert screen_lines(p)[5] == f"{f[1]} {l2[0]}"
        press(p, "left")
        press(p, "start")
        f3, l3 = options(p)
        assert f3 != f2 and l3 == l2
        press(p, "b")
        assert "AUTO NAME" in screen_lines(p)
        # Custom names remain possible, and known names are rejected.
        press(p, "select")
        press(p, "select")
        assert screen_lines(p)[0]=="COMMANDER NAME"
        panorama = registry_pixels(p)
        assert panorama==chosen_sky
        assert tiles(p,1)[7]==bytes([1])+bytes([2])*19
        initial=screen(p)
        press(p,"right")
        assert tiles(p,1)[7]==bytes([2,1])+bytes([2])*18
        moved=screen(p)
        press(p,"left")
        assert screen(p)==initial
        caret_frames=measure(p,"right",moved)
        assert caret_frames<=6,caret_frames
        press(p,"left")
        press(p,"down")
        assert screen_lines(p)[7].startswith("BOMMANDER")
        press(p,"up")
        assert screen(p)==initial
        print(f"CAPTAIN_EDITOR name cursor {frames}f, custom caret {caret_frames}f",flush=True)
        press(p, "a")
        assert "COMMANDER" in screen_lines(p)
        press(p, "a", settle=6000)
        assert "Credits: 1000" in screen_lines(p)
        save_and_exit_port(p)
        p.stop()
        ram = rom.with_suffix(".gbc.ram")
        before = ram.read_bytes()
        p = boot(rom)
        open_title_menu(p)
        press(p, "select")
        press(p, "select")
        press(p, "select")
        press(p, "a", settle=1200)
        assert "NAME ALREADY USED" in screen_lines(p), screen_lines(p)
        assert tiles(p,1)[14]==bytes([5])*20
        press(p,"right")
        assert "NAME ALREADY USED" not in screen_lines(p)
        press(p,"left")
        press(p,"a",settle=1200)
        assert "NAME ALREADY USED" in screen_lines(p)
        press(p, "b")
        press(p, "b")
        press(p, "b")
        p.stop()
        assert ram.read_bytes() == before, "Cancelled picker changed saved state"
        p = boot(rom)
        open_title_menu(p)
        press(p, "select")
        press(p, "select")
        options(p)
        chosen = screen_lines(p)[5]
        press(p, "a", settle=1200)
        assert chosen in screen_lines(p)
        press(p, "a")
        assert "START A NEW CAREER" in screen_lines(p)
        assert registry_pixels(p) == panorama
        assert screen_lines(p)[17] == "A: Confirm B: Cancel", screen_lines(p)
        assert tiles(p, 0)[17][0] == 95 and tiles(p, 0)[17][12] == 96
        assert tiles(p, 1)[17] == bytes([7]) * 20
        press(p, "a", settle=6000)
        assert "Credits: 1000" in screen_lines(p)
        open_hub_option(p, "CAREER")
        assert chosen in screen_lines(p)
        press(p, "b")
        save_and_exit_port(p)
        p.stop()
        p = boot(rom)
        press(p, "a", settle=1200)
        open_hub_option(p, "CAREER")
        assert chosen in screen_lines(p)
        p.stop()
    print("PASS: five first and surname choices, independent refresh, custom collision, cancel, persisted captain")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
