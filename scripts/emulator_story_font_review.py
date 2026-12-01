#!/usr/bin/env python3
"""Compare native story screenshots from two actual ROMs, same fixtures."""
from pathlib import Path
import os
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[1]

def main(old,new,planner):
    old,new,planner=map(lambda p: Path(p).resolve(),(old,new,planner))
    out=ROOT/"build/story-font-review"
    out.mkdir(parents=True,exist_ok=True)
    for label,rom in (("old",old),("new",new)):
        with TemporaryDirectory(prefix="story-font-") as tmp:
            env=dict(os.environ,STORY_FONT_REVIEW="1" if label=="new" else "0")
            for script,args in (("emulator_flight_practice.py",[rom]),
                                ("emulator_campaign_test.py",[rom,planner])):
                subprocess.run([sys.executable,ROOT/"scripts"/script,*args],
                               cwd=tmp,env=env,check=True)
            source=Path(tmp)/"build/smoke"
            dest=out/label
            dest.mkdir(exist_ok=True)
            for path in source.glob("*.png"):
                shutil.copyfile(path,dest/path.name)
    old_names={p.name for p in (out/"old").glob("*.png")}
    new_names={p.name for p in (out/"new").glob("*.png")}
    assert old_names==new_names and old_names
    pairs=out/"pairs"
    pairs.mkdir(exist_ok=True)
    for name in sorted(old_names):
        a=Image.open(out/"old"/name).convert("RGB")
        b=Image.open(out/"new"/name).convert("RGB")
        assert a.size==b.size==(160,144),name
        sheet=Image.new("RGB",(652,316),(16,20,30))
        draw=ImageDraw.Draw(sheet)
        draw.text((0,3),"Old font",fill="white")
        draw.text((332,3),"Shared thin + medium narrative titles",fill="white")
        sheet.paste(a.resize((320,288),Image.Resampling.BILINEAR),(0,25))
        sheet.paste(b.resize((320,288),Image.Resampling.BILINEAR),(332,25))
        sheet.save(pairs/name)
    print(f"PASS: {len(old_names)} paired actual native screenshots")

if __name__=="__main__":
    main(*sys.argv[1:])
