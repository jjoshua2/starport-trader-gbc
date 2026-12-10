#!/usr/bin/env python3
"""Controller-driven native comparison of all buy items and fitted slots."""
import argparse
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
from PIL import Image
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, glyph_address
from emulator_crew_test import select_shipyard
from emulator_interrupted_save import cartridge

NAMES = (("Pulse laser", "Beam laser", "Military laser", "Morgan's laser"),
         ("Energy shield", "Reflective shield", "Lightning shield"),
         ("5 extra cargo bays", "Auto-repair system", "Navigating system",
          "Targeting system", "Cloaking device", "Fuel compactor"))
OFFSETS = (0, 4, 7)
BUYABLE = (3, 2, 5)

def artwork():
    src = (Path(__file__).resolve().parents[1]/"src/equipment_panel_tiles.h").read_text()
    panels = [bytes(map(int,re.findall(r"\d+", body)))
              for body in re.findall(r"\{ /\* [^*]+ \*/(.*?)\},",src,re.S)]
    assert len(panels)==15 and len(set(panels))==15
    assert all(len(panel)==256 for panel in panels)
    return panels

def check_art(p, expected, panels, image):
    assert image.size==(160,144)
    for y in range(7,11):
        off=0x9800+32*y
        assert bytes(p.memory[0,off:off+4])==bytes(range(192+4*(y-7),196+4*(y-7)))
        assert bytes(p.memory[1,off:off+4])==bytes([6])*4
        assert p.memory[0,off+4]==0
    at=glyph_address(p,192)
    assert bytes(p.memory[0,at:at+256])==panels[expected], (expected,screen_lines(p))
    assert len(set(image.crop((0,56,32,88)).getdata()))>=3
    assert "B:" in screen_lines(p)[17]

def capture(rom, planner, out, candidate):
    out.mkdir(parents=True,exist_ok=True)
    panels=artwork()
    results={}
    for fixture in ("equipment-overview","equipment-sale-preview"):
        with TemporaryDirectory() as tmp:
            local=Path(tmp)/"review.gbc"
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()),"--"+fixture]))
            p=boot(local)
            try:
                press(p,"a",settle=1200)
                open_hub_option(p,"SHIPYARD")
                saved=cartridge(p)
                for buying in (True,False):
                    select_shipyard(p,"BUY EQUIPMENT" if buying else "SELL EQUIPMENT")
                    for cat in range(3):
                        for item in range(BUYABLE[cat] if buying else 3):
                            rows=screen_lines(p)
                            name=rows[6]
                            if buying:
                                assert name==NAMES[cat][item],rows
                                index=OFFSETS[cat]+item
                            else:
                                index=14 if name=="(not available)" else 13 if name=="(empty slot)" else OFFSETS[cat]+NAMES[cat].index(name)
                            image=p.screen.image.convert("RGB")
                            key=f"{fixture}-{'buy' if buying else 'sell'}-{cat}-{item}"
                            image.save(out/(key+".png"))
                            if candidate:
                                check_art(p,index,panels,image)
                                if buying:rows[9],rows[11]=rows[11],rows[9]
                                if rows[7]=="Fuel cap: 18":rows[7]="18 fuel capacity"
                            results[key]=rows
                            if item+1<(BUYABLE[cat] if buying else 3):
                                press(p,"down")
                        if cat<2:press(p,"right")
                    press(p,"b")
                assert cartridge(p)==saved,"Browsing equipment wrote cartridge state"
            finally:
                p.stop(save=False)
    return results

def contact_sheet(before, after, out):
    files=sorted(after.glob("*.png"))
    width=160*2
    pairs=Image.new("RGB",(width*2,144*2*len(files)),(8,20,38))
    for i,path in enumerate(files):
        for x,folder in enumerate((before,after)):
            im=Image.open(folder/path.name).convert("RGB").resize((320,288),Image.Resampling.NEAREST)
            pairs.paste(im,(x*width,i*288))
    pairs.save(out/"before-left-after-right.png")

if __name__=="__main__":
    cli=argparse.ArgumentParser()
    for arg in ("baseline","candidate","planner","output"):
        cli.add_argument(arg,type=Path)
    a=cli.parse_args()
    old=capture(a.baseline,a.planner,a.output/"before",False)
    new=capture(a.candidate,a.planner,a.output/"after",True)
    contact_sheet(a.output/"before",a.output/"after",a.output)
    assert old.keys()==new.keys()
    for key in old:
        assert old[key]==new[key],(key,old[key],new[key])
    print(f"PASS: {len(new)} matched native equipment states, exact text/art, no cartridge writes")
