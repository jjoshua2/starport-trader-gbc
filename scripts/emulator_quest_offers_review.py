#!/usr/bin/env python3
"""Same-font actual-ROM review driven by the shared quest catalog."""
import argparse
from pathlib import Path
import os
import subprocess
import sys
from tempfile import TemporaryDirectory
from PIL import Image, ImageDraw
from emulator_campaign_test import fixture, open_event, observed_scenes
from emulator_defeat_test import boot, press, screen_lines, check_quest_offer, QUEST_SCENES
from emulator_interrupted_save import cartridge

ROOT=Path(__file__).resolve().parents[1]

def configure(batch,wide):
    os.environ.update(STORY_FONT_REVIEW="1",STORY_WIDE_REVIEW="1",STORY_JAREK_REVIEW="1",
                      STORY_EXPERIMENT_REVIEW="1",
                      STORY_QUEST_OFFERS_REVIEW="1" if wide or batch==2 else "0",
                      STORY_QUEST_BATCH2_REVIEW="1" if batch==2 and wide else "0")

def preview(rom,planner,wide,out,cases,batch):
    configure(batch,wide)
    observed_scenes.clear()
    Path("build/smoke").mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory() as tmp:
        for scene in cases:
            name=scene["fixture"]
            title=scene["rows"][0][1]
            os.environ["QUEST_OFFER_LATE_CAPTURE"]=str(out/(name+"-late.png"))
            p=boot(fixture(rom,planner,tmp,name))
            try:
                press(p,"a",settle=1200)
                before=cartridge(p)
                open_event(p,title)
                for _,detail in scene["rows"]:assert detail in screen_lines(p),screen_lines(p)
                p.screen.image.save(out/(name+".png"))
                pixels=p.screen.image.convert("RGB").tobytes()
                press(p,"b");assert cartridge(p)==before
                press(p,"a");assert p.screen.image.convert("RGB").tobytes()==pixels
                if scene.get("objective"):
                    press(p,"a",settle=1200)
                    assert "Event completed" in screen_lines(p)
                    press(p,"b");press(p,"right")
                    assert scene["objective"] in screen_lines(p),screen_lines(p)
            finally:
                p.stop(save=False)
            if not scene.get("refusalFixture"):continue
            p=boot(fixture(rom,planner,tmp,scene["refusalFixture"]))
            try:
                press(p,"a",settle=1200)
                before=cartridge(p)
                open_event(p,title)
                press(p,"a",settle=1200)
                rows=screen_lines(p)
                assert rows[16 if wide else 13]==scene["refusal"],rows
                for _,detail in scene["rows"]:assert detail in rows,rows
                if wide:check_quest_offer(p,title,scene["refusal"])
                p.screen.image.save(out/(name+"-refusal.png"))
                press(p,"b");assert cartridge(p)==before
                press(p,"a")
                assert scene["refusal"] not in screen_lines(p)
                if wide:check_quest_offer(p,title)
            finally:
                p.stop(save=False)

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("old",type=Path);ap.add_argument("new",type=Path)
    ap.add_argument("planner",type=Path);ap.add_argument("--batch",type=int,choices=(1,2),default=1)
    args=ap.parse_args()
    old,new,planner=[p.resolve() for p in (args.old,args.new,args.planner)]
    batch=args.batch
    review="STORY_QUEST_BATCH2_REVIEW" if batch==2 else "STORY_QUEST_OFFERS_REVIEW"
    cases=[scene for scene in QUEST_SCENES.values() if scene["review"]==review]
    out=ROOT/"build"/("quest-batch2-review" if batch==2 else "quest-offers-review")
    for label,rom,wide in (("old",old,False),("new",new,True)):
        dest=out/label
        dest.mkdir(parents=True,exist_ok=True)
        preview(rom,planner,wide,dest,cases,batch)
    for scene in cases:
        names=[scene["fixture"]]
        if scene.get("refusalFixture"):names.append(scene["fixture"]+"-refusal")
        for name in names:
            sheet=Image.new("RGB",(652,316),(16,20,30))
            draw=ImageDraw.Draw(sheet)
            for x,label,title in ((0,"old","Small illustration"),(332,"new","Art-first scene")):
                im=Image.open(out/label/(name+".png")).convert("RGB")
                assert im.size==(160,144)
                draw.text((x,3),title,fill="white")
                sheet.paste(im.resize((320,288),Image.Resampling.NEAREST),(x,25))
            sheet.save(out/(name+"-comparison.png"))
    configure(batch,True)
    with TemporaryDirectory() as tmp:
        subprocess.run([sys.executable,ROOT/"scripts/emulator_campaign_test.py",new,planner],cwd=tmp,env=dict(os.environ),check=True)
    print(f"PASS: {len(cases)} catalog-driven native quest scenes, refusals, cancellation, objectives and complete campaign replay")

if __name__=="__main__":
    main()
