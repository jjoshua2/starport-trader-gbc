#!/usr/bin/env python3
"""Three matched native loadout captures, no changes to cartridge state."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
from PIL import Image
from emulator_defeat_test import boot, open_hub_option, press, screen_lines
from emulator_crew_test import assert_loadout_diagrams
from emulator_interrupted_save import cartridge

def capture(rom, planner, out, candidate):
    out.mkdir(parents=True,exist_ok=True)
    states={}
    for fixture in ("starting","equipment-overview","equipment-sale-preview"):
        with TemporaryDirectory() as tmp:
            local=Path(tmp)/"loadout.gbc"
            shutil.copyfile(rom,local)
            if fixture!="starting":
                local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                    [str(planner.resolve()),"--"+fixture]))
            p=boot(local)
            try:
                press(p,"start" if fixture=="starting" else "a",
                      settle=6000 if fixture=="starting" else 1200)
                open_hub_option(p,"SHIPYARD")
                saved=cartridge(p)
                press(p,"select")
                rows=screen_lines(p)
                assert rows[0 if candidate else 2]=="INSTALLED EQUIPMENT",rows
                if candidate:
                    assert_loadout_diagrams(p,rows)
                    assert rows[17]=="B: Back",rows
                states[fixture]=rows[3:17]
                im=p.screen.image.convert("RGB")
                assert im.size==(160,144)
                im.save(out/(fixture+".png"))
                press(p,"a")
                assert screen_lines(p)==rows
                press(p,"b");press(p,"select")
                assert screen_lines(p)==rows
                assert p.screen.image.convert("RGB").tobytes()==im.tobytes()
                assert cartridge(p)==saved
            finally:
                p.stop(save=False)
    return states

if __name__=="__main__":
    cli=argparse.ArgumentParser()
    for arg in ("baseline","candidate","planner","output"):
        cli.add_argument(arg,type=Path)
    a=cli.parse_args()
    old=capture(a.baseline,a.planner,a.output/"before",False)
    new=capture(a.candidate,a.planner,a.output/"after",True)
    sheet=Image.new("RGB",(640,288*len(old)),(8,20,38))
    for i,key in enumerate(old):
        for x,side in enumerate(("before","after")):
            im=Image.open(a.output/side/(key+".png")).convert("RGB").resize((320,288),Image.Resampling.NEAREST)
            sheet.paste(im,(320*x,288*i))
    sheet.save(a.output/"loadout-before-left-after-right.png")
    assert old==new,(old,new)
    print("PASS: three native loadout states, all exact slot/condition text unchanged, graphics/roundtrip/no-write assertions")
