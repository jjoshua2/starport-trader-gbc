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
    for y in range(5,9):
        off=0x9800+32*y
        assert bytes(p.memory[0,off:off+4])==bytes(range(192+4*(y-5),196+4*(y-5)))
        assert bytes(p.memory[1,off:off+4])==bytes([6])*4
        assert p.memory[0,off+4]==0
    at=glyph_address(p,192)
    assert bytes(p.memory[0,at:at+256])==panels[expected], (expected,screen_lines(p))
    assert len(set(image.crop((0,40,32,72)).getdata()))>=3
    assert "B:" in screen_lines(p)[17]

def compare_fields(rows,buying,candidate):
    """Compare actually decoded gameplay fields, not their old row positions."""
    if candidate:
        common=(rows[0].rsplit(" ",2)[0],rows[4],
                "18 fuel capacity" if rows[5]=="Fuel cap: 18" else rows[5],rows[17])
        if buying:
            return common+(rows[3].split()[-1],rows[6],rows[7],
                           rows[8].replace("Local tech:","Tech level:"),rows[10],rows[11],rows[12],rows[15])
        return common+(rows[3].split()[-1].split("/")[0],rows[10],rows[11],rows[12],
                       rows[6] if rows[6].startswith("Charge:") else rows[15] if rows[15].startswith("Fuel cap becomes") else "",
                       rows[15] if rows[15]=="CARGO TOO FULL" else "")
    common=(rows[1],rows[6],rows[7],rows[17])
    if buying:
        return common+(rows[4].split()[-1],rows[8],rows[12],rows[11],rows[9],rows[10],rows[13],rows[15])
    return common+(rows[4].split()[-1],rows[8].replace("Cr:","Credits:"),rows[9],rows[10],rows[11],rows[15])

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
                            name=rows[4] if candidate else rows[6]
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
                                off=0x9800+32*2
                                attrs=bytes(p.memory[1,off:off+20])
                                assert attrs==bytes(2 if cat*7<=x<cat*7+6 else 0 for x in range(20)),(key,attrs)
                                assert rows[3]==f"{'Catalog' if buying else 'Slot'} {item+1}/{BUYABLE[cat] if buying else 3}",rows
                                # Financial and item numeric fields end in column 19.
                                for y in ((3,6,7,8,10,11) if buying else
                                          (3,10,11,12) if rows[11].startswith("Refund:") else (3,10)):
                                    tile=p.memory[0,0x9800+32*y+19]
                                    assert 16<=tile<=25,(key,y,tile,rows)
                                if not buying and rows[6].startswith("Charge:"):
                                    value,cap=map(int,rows[6].split()[-1].split("/"))
                                    fill=min(40,value*40//cap)
                                    expected=bytes(212+max(0,min(8,fill-8*i)) for i in range(5))
                                    off=0x9800+32*8+5
                                    assert bytes(p.memory[0,off:off+5])==expected,(key,rows)
                                    role=5 if value<=cap//4 else 3 if value>=cap-cap//4 else 4
                                    assert bytes(p.memory[1,off:off+5])==bytes([role])*5
                                    assert rows[8]==f"{value*100//cap}%",rows
                                if buying:
                                    free,cap=map(int,rows[11].split()[-1].split("/"))
                                    cells=bytes(p.memory[0,0x9800+32*11+12:0x9800+32*11+15])
                                    assert cells.count(210)==free and cells.count(211)==cap-free,cells
                            results[key]=compare_fields(rows,buying,candidate)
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
