#!/usr/bin/env python3
"""Same-font native before/after review for three major quest offers."""
from pathlib import Path
import os
import subprocess
import sys
from tempfile import TemporaryDirectory
from PIL import Image, ImageDraw
from emulator_campaign_test import fixture, open_event, observed_scenes
from emulator_defeat_test import boot, press, screen_lines, check_quest_offer
from emulator_interrupted_save import cartridge

ROOT=Path(__file__).resolve().parents[1]
CASES=(
    ("sealed-cargo","SEALED CARGO",("Three sealed crates.","Contents unknown.","Price: 1000 cr"),None),
    ("invasion-offer","ALIEN INVASION",("Warn Gemulon before","the invasion begins.","Deadline: 6 warps"),"Warn Gemulon"),
    ("monster-offer","SPACE MONSTER",("Defend Acamar from","the space monster.","Reward: 15000 cr"),"Monster at Acamar"),
)

def preview(rom,planner,wide,out):
    os.environ.update(STORY_FONT_REVIEW="1",STORY_WIDE_REVIEW="1",STORY_JAREK_REVIEW="1",
                      STORY_EXPERIMENT_REVIEW="1",STORY_QUEST_OFFERS_REVIEW="1" if wide else "0")
    observed_scenes.clear()
    Path("build/smoke").mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory() as tmp:
        for name,title,details,objective in CASES:
            os.environ["QUEST_OFFER_LATE_CAPTURE"]=str(out/(name+"-late.png"))
            p=boot(fixture(rom,planner,tmp,name))
            try:
                press(p,"a",settle=1200)
                before=cartridge(p)
                open_event(p,title)
                for detail in details:assert detail in screen_lines(p),screen_lines(p)
                p.screen.image.save(out/(name+".png"))
                pixels=p.screen.image.convert("RGB").tobytes()
                press(p,"b");assert cartridge(p)==before
                press(p,"a");assert p.screen.image.convert("RGB").tobytes()==pixels
                if objective:
                    press(p,"a",settle=1200)
                    assert "Event completed" in screen_lines(p)
                    press(p,"b");press(p,"right")
                    assert objective in screen_lines(p),screen_lines(p)
            finally:
                p.stop(save=False)
        p=boot(fixture(rom,planner,tmp,"sealed-cargo-poor"))
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            open_event(p,"SEALED CARGO")
            press(p,"a",settle=1200)
            rows=screen_lines(p)
            assert rows[16 if wide else 13]=="Not enough credits",rows
            assert "Price: 1000 cr" in rows
            if wide:check_quest_offer(p,"SEALED CARGO","Not enough credits")
            p.screen.image.save(out/"sealed-cargo-refusal.png")
            press(p,"b");assert cartridge(p)==before
            press(p,"a")
            assert "Not enough credits" not in screen_lines(p)
            if wide:check_quest_offer(p,"SEALED CARGO")
        finally:
            p.stop(save=False)

def main(old,new,planner):
    old,new,planner=map(lambda p:Path(p).resolve(),(old,new,planner))
    out=ROOT/"build/quest-offers-review"
    for label,rom,wide in (("old",old,False),("new",new,True)):
        dest=out/label
        dest.mkdir(parents=True,exist_ok=True)
        preview(rom,planner,wide,dest)
    for name in [x[0] for x in CASES]+["sealed-cargo-refusal"]:
        sheet=Image.new("RGB",(652,316),(16,20,30))
        draw=ImageDraw.Draw(sheet)
        for x,label,title in ((0,"old","Small illustration"),(332,"new","Art-first scene")):
            im=Image.open(out/label/(name+".png")).convert("RGB")
            assert im.size==(160,144)
            draw.text((x,3),title,fill="white")
            sheet.paste(im.resize((320,288),Image.Resampling.NEAREST),(x,25))
        sheet.save(out/(name+"-comparison.png"))
    with TemporaryDirectory() as tmp:
        env=dict(os.environ,STORY_FONT_REVIEW="1",STORY_WIDE_REVIEW="1",STORY_JAREK_REVIEW="1",
                 STORY_EXPERIMENT_REVIEW="1",STORY_QUEST_OFFERS_REVIEW="1")
        subprocess.run([sys.executable,ROOT/"scripts/emulator_campaign_test.py",new,planner],cwd=tmp,env=env,check=True)
    print("PASS: three native quest scenes, refusal, cancellation, objectives and complete campaign replay")

if __name__=="__main__":
    main(*sys.argv[1:])
