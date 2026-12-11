#!/usr/bin/env python3
"""Same-font actual-ROM experiment scene review and no-write cancellation."""
from pathlib import Path
import os
import subprocess
import sys
from tempfile import TemporaryDirectory
from PIL import Image, ImageDraw
from emulator_campaign_test import fixture, open_event, observed_scenes
from emulator_defeat_test import boot, press, screen_lines, check_wide_experiment
from emulator_interrupted_save import cartridge

ROOT=Path(__file__).resolve().parents[1]

def preview(rom,planner,wide,out):
    os.environ.update(STORY_FONT_REVIEW="1",STORY_WIDE_REVIEW="1",STORY_JAREK_REVIEW="1",
                      STORY_EXPERIMENT_REVIEW="1" if wide else "0",
                      EXPERIMENT_LATE_CAPTURE=str(out/"late-diagnostic.png"))
    observed_scenes.clear()
    Path("build/smoke").mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory() as tmp:
        p=boot(fixture(rom,planner,tmp,"experiment"))
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            open_event(p,"DANGEROUS EXPERIMENT")
            for detail in ("Stop Dr. Fehler's","experiment at Daled.","Deadline: 10 warps"):
                assert detail in screen_lines(p),screen_lines(p)
            if wide: check_wide_experiment(p)
            p.screen.image.save(out/"offer.png")
            pixels=p.screen.image.convert("RGB").tobytes()
            press(p,"b")
            assert cartridge(p)==before
            press(p,"a")
            assert p.screen.image.convert("RGB").tobytes()==pixels
            press(p,"a",settle=1200)
            assert "Event completed" in screen_lines(p)
            press(p,"b")
            press(p,"right")
            rows=screen_lines(p)
            assert "Experiment at Daled" in rows and "10 warps left" in rows,rows
        finally:
            p.stop(save=False)

def main(old,new,planner):
    old,new,planner=map(lambda p:Path(p).resolve(),(old,new,planner))
    out=ROOT/"build/experiment-offer-review"
    for label,rom,wide in (("old",old,False),("new",new,True)):
        dest=out/label
        dest.mkdir(parents=True,exist_ok=True)
        preview(rom,planner,wide,dest)
    sheet=Image.new("RGB",(652,316),(16,20,30))
    draw=ImageDraw.Draw(sheet)
    for x,label,title in ((0,"old","Small illustration"),(332,"new","Art-first research chamber")):
        im=Image.open(out/label/"offer.png").convert("RGB")
        assert im.size==(160,144)
        draw.text((x,3),title,fill="white")
        sheet.paste(im.resize((320,288),Image.Resampling.NEAREST),(x,25))
    sheet.save(out/"offer-comparison.png")
    with TemporaryDirectory() as tmp:
        env=dict(os.environ,STORY_FONT_REVIEW="1",STORY_JAREK_REVIEW="1",STORY_WIDE_REVIEW="1",STORY_EXPERIMENT_REVIEW="1")
        subprocess.run([sys.executable,ROOT/"scripts/emulator_campaign_test.py",new,planner],cwd=tmp,env=env,check=True)
    print("PASS: experimental art, no-write cancellation, exact deadline and full campaign replay")

if __name__=="__main__":
    main(*sys.argv[1:])
