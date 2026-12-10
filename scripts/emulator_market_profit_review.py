#!/usr/bin/env python3
"""Native optional Sell profit view, exact glyphs, margins, icons and input."""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import shutil
import subprocess
from PIL import Image
from emulator_defeat_test import boot, press, open_hub_option, screen_lines, read_console_span, glyph_address, font_preview_data
from emulator_interrupted_save import cartridge

NAMES=("Water","Furs","Food","Ore","Games","Blasters","Medicine","Machines","Crystals","Robots")
PALETTES=(2,3,3,3,2,4,5,4,6,4)
MILD="0123456789+-<"
MARGINS=("+10","-25","+<1","-<1","+100","0","+40","-20","---","---")
ROLES=(1,7,1,7,1,0,1,7,0,0)
WEAK=(True,False,True,True,False,False,False,True,False,False)

def hold(p):
    p.button_press("select")
    try:p.tick(32)
    finally:p.button_release("select")
    p.tick(80)

def glyph(p,tile):
    address=glyph_address(p,tile)
    return bytes(p.memory[0,address:address+16])

def expect_name(p,index,selected):
    off=0x9800+32*(4+index)+1
    tiles=bytes(p.memory[0,off:off+8])
    label=NAMES[index].ljust(8)
    if selected:
        assert tiles==bytes(range(205,213)),(index,tiles)
        font,_=font_preview_data()
        for i,ch in enumerate(label):
            a=(ord(ch)-32)*16
            raw=font[a:a+16]
            inverted=bytes(0 if j%2==0 else 255-v for j,v in enumerate(raw))
            assert glyph(p,205+i)==inverted,(index,i,ch)
    else:assert tiles==bytes(ord(c)-32 for c in label),(index,tiles)

def expect_values(p,selected,icons):
    font,_=font_preview_data()
    assert read_console_span(p,1,13,7)=="VS PAID"
    assert read_console_span(p,0,15,5)=="13/15"
    assert read_console_span(p,2,12,8).strip()=="50000"
    assert screen_lines(p)[17]==("B: Back" if selected>=8 else "A: Sell B: Back")
    image=p.screen.image.convert("RGB")
    for i in range(10):
        y=4+i;off=0x9800+32*y
        assert p.memory[0,off]==226+i
        assert p.memory[1,off]==PALETTES[i]
        assert glyph(p,226+i)==icons[i][0]
        assert image.crop((0,8*y,8,8*y+8)).tobytes()==icons[i][1]
        expect_name(p,i,i==selected)
        assert read_console_span(p,y,9,5).strip()==("---" if i==9 else "100")
        raw=bytes(p.memory[0,off+14:off+20])
        attrs=bytes(p.memory[1,off+14:off+20])
        assert attrs==bytes([ROLES[i]])*6,(i,attrs)
        decoded=""
        for tile in raw:
            if 192<=tile<=204:
                ch=MILD[tile-192]
                at=(ord(ch)-32)*16
                expected=bytes(0 if j%2==0 else v for j,v in enumerate(font[at:at+16]))
                assert glyph(p,tile)==expected
                assert WEAK[i],(i,tile)
                decoded+=ch
            else:
                if tile:assert not WEAK[i],(i,tile)
                decoded+=chr(tile+32)
        assert decoded.strip()==MARGINS[i],(i,decoded)
    return image

def check(rom,planner,out):
    out.mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory() as tmp:
        local=Path(tmp)/"profit.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([planner.resolve(),"--market-profit-terminal"]))
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            open_hub_option(p,"MARKET")
            press(p,"right")
            ordinary=p.screen.image.convert("RGB")
            assert screen_lines(p)[2].startswith("SELL"),screen_lines(p)
            assert screen_lines(p)[15]=="SEL:Dump Hold:Profit",screen_lines(p)
            saved=cartridge(p)
            icons=[(glyph(p,226+i),ordinary.crop((8,(4+i)*8,16,(5+i)*8)).tobytes()) for i in range(10)]
            ordinary.save(out/"normal-sell.png")
            hold(p)
            image=expect_values(p,0,icons)
            assert " ".join(screen_lines(p)[14].split())=="Paid: 90 Held: 2"
            assert " ".join(screen_lines(p)[15].split())=="Base warp: 10"
            image.save(out/"profit-water.png")
            # Every cursor state retains exact quotes, icon pixels and
            # shade patterns. The empty and unquoted rows hide A.
            for i in range(1,10):
                press(p,"down",settle=20)
                image=expect_values(p,i,icons)
                if i in (1,2,3,8,9):image.save(out/(f"profit-{i}.png"))
            assert screen_lines(p)[15]=="No local quote"
            press(p,"down")
            assert expect_values(p,0,icons).tobytes()==Image.open(out/"profit-water.png").convert("RGB").tobytes()
            # A and a short SELECT still enter the existing Sell and
            # Dump dialogs. Cancel returns to the identical profit view.
            press(p,"a");assert screen_lines(p)[3]=="Sell: Water",screen_lines(p)
            press(p,"b");assert expect_values(p,0,icons).tobytes()==Image.open(out/"profit-water.png").convert("RGB").tobytes()
            press(p,"select");assert screen_lines(p)[3]=="Dump: Water",screen_lines(p)
            press(p,"b");expect_values(p,0,icons)
            hold(p)
            assert p.screen.image.convert("RGB").tobytes()==ordinary.tobytes()
            hold(p);expect_values(p,0,icons)
            press(p,"b")
            assert p.screen.image.convert("RGB").tobytes()==ordinary.tobytes()
            assert cartridge(p)==saved,"Read-only comparison/Cancel wrote cartridge"
        finally:p.stop(save=False)
    print("PASS: full-color 10-commodity profit view, exact signed shades, expenses, gesture/cancel and no cartridge writes")

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    for name in ("rom","planner","output"):parser.add_argument(name,type=Path)
    a=parser.parse_args();check(a.rom,a.planner,a.output)
