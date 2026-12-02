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
from emulator_defeat_test import (boot, press, screen_lines, check_quest_offer,
                                  QUEST_SCENES, quest_scene_details, quest_art_rows)
from emulator_interrupted_save import cartridge

ROOT=Path(__file__).resolve().parents[1]
REVIEWS={1:"STORY_QUEST_OFFERS_REVIEW",2:"STORY_QUEST_BATCH2_REVIEW",
         3:"STORY_QUEST_BATCH3_REVIEW"}

def configure(batch,wide):
    os.environ.update(STORY_FONT_REVIEW="1",STORY_WIDE_REVIEW="1",STORY_JAREK_REVIEW="1",
                      STORY_EXPERIMENT_REVIEW="1")
    for n,key in REVIEWS.items():
        os.environ[key]="1" if n<batch or (n==batch and wide) else "0"

def fixture_cases(scene):
    """Each additional case overrides only the disclosed state and expectations."""
    first={"fixture":scene["fixture"],"dynamic":scene.get("dynamic",{}),
           "objective":scene.get("objective"),"refusal":None}
    yield first
    if scene.get("refusalFixture"):
        yield dict(first,fixture=scene["refusalFixture"],refusal=scene["refusal"],
                   objective=None)
    for variant in scene.get("variants",[]):
        yield dict(first,**variant)

def screenshot_name(scene,case):
    if case["fixture"]==scene.get("refusalFixture"):
        return scene["fixture"]+"-refusal"  # maintain earlier artifact names
    return case["fixture"]+("-refusal" if case["refusal"] else "")

def assert_dialogue(p,scene,dynamic,wide):
    details=quest_scene_details(scene,dynamic)
    rows=screen_lines(p)
    positions=range(quest_art_rows(scene),16) if wide else [row[0] for row in scene["rows"]]
    for y,detail in zip(positions,details):
        assert rows[y]==detail,(scene["id"],y,detail,rows)

def preview(rom,planner,wide,out,cases,batch):
    configure(batch,wide)
    observed_scenes.clear()
    Path("build/smoke").mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory() as tmp:
        for scene in cases:
            title=scene["rows"][0][1]
            for case in fixture_cases(scene):
                name=case["fixture"]
                dynamic=case["dynamic"]
                os.environ["QUEST_OFFER_LATE_CAPTURE"]=str(out/(name+"-late.png"))
                p=boot(fixture(rom,planner,tmp,name))
                try:
                    press(p,"a",settle=1200)
                    before=cartridge(p)
                    open_event(p,title,dynamic=dynamic)
                    assert_dialogue(p,scene,dynamic,wide)
                    if wide:check_quest_offer(p,title,dynamic=dynamic)
                    if not case["refusal"]:
                        p.screen.image.save(out/(screenshot_name(scene,case)+".png"))
                    pixels=p.screen.image.convert("RGB").tobytes()
                    press(p,"b")
                    assert cartridge(p)==before,"Cancel changed SRAM"
                    press(p,"a")
                    assert p.screen.image.convert("RGB").tobytes()==pixels
                    if case["refusal"]:
                        press(p,"a",settle=1200)
                        rows=screen_lines(p)
                        assert rows[16 if wide else 13]==case["refusal"],rows
                        assert_dialogue(p,scene,dynamic,wide)
                        if wide:check_quest_offer(p,title,case["refusal"],dynamic)
                        p.screen.image.save(out/(screenshot_name(scene,case)+".png"))
                        press(p,"b")
                        assert cartridge(p)==before,"Refusal changed SRAM"
                        press(p,"a")
                        assert p.screen.image.convert("RGB").tobytes()==pixels
                        if wide:check_quest_offer(p,title,dynamic=dynamic)
                    elif case["objective"]:
                        press(p,"a",settle=1200)
                        assert "Event completed" in screen_lines(p)
                        press(p,"b");press(p,"right")
                        rows=screen_lines(p)
                        assert case["objective"] in rows,rows
                        if dynamic.get("wild_leaves"):
                            assert "Wild to Kravat" not in rows,rows
                finally:
                    p.stop(save=False)

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("old",type=Path);ap.add_argument("new",type=Path)
    ap.add_argument("planner",type=Path);ap.add_argument("--batch",type=int,choices=tuple(REVIEWS),default=1)
    args=ap.parse_args()
    old,new,planner=[p.resolve() for p in (args.old,args.new,args.planner)]
    batch=args.batch
    cases=[scene for scene in QUEST_SCENES.values() if scene["review"]==REVIEWS[batch]]
    out=ROOT/"build"/("quest-offers-review" if batch==1 else f"quest-batch{batch}-review")
    for label,rom,wide in (("old",old,False),("new",new,True)):
        dest=out/label
        dest.mkdir(parents=True,exist_ok=True)
        preview(rom,planner,wide,dest,cases,batch)
    for scene in cases:
        for case in fixture_cases(scene):
            name=screenshot_name(scene,case)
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
    print(f"PASS: {len(cases)} catalog-driven native quest scenes, dynamic states, refusals, cancellation, objectives and complete campaign replay")

if __name__=="__main__":
    main()
