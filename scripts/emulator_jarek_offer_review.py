#!/usr/bin/env python3
"""Actual native portrait scene: exact text, berth refusal and no-write cancel."""
from pathlib import Path
import os
import subprocess
import sys
from tempfile import TemporaryDirectory
from PIL import Image, ImageDraw
from emulator_campaign_test import fixture, open_event
from emulator_defeat_test import boot, press, screen_lines, check_wide_jarek
from emulator_interrupted_save import cartridge

ROOT=Path(__file__).resolve().parents[1]

def preview(rom,planner,wide,out):
    os.environ.update(STORY_FONT_REVIEW="1",STORY_JAREK_REVIEW="1" if wide else "0",
                      STORY_WIDE_REVIEW="1" if wide else "0",
                      JAREK_LATE_CAPTURE=str(out/"late-diagnostic.png"))
    # open_event emits distinct-scene evidence in this working directory.
    Path("build/smoke").mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory() as tmp:
        for case in ("jarek","jarek-no-berth"):
            p=boot(fixture(rom,planner,tmp,case))
            try:
                press(p,"a",settle=1200)
                before=cartridge(p)
                available=case=="jarek"
                open_event(p,"AMBASSADOR JAREK",warning=None if available else "No free berth",accept=available)
                if wide: assert screen_lines(p)[0]=="Montor",screen_lines(p)
                for detail in ("Escort him safely","to Devidia.","Needs one free berth"):
                    assert detail in screen_lines(p),screen_lines(p)
                if case=="jarek":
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
                    assert "Jarek to Devidia" in screen_lines(p)
                else:
                    press(p,"a",settle=1200)
                    rows=screen_lines(p)
                    warning=16 if wide else 13
                    assert rows[warning]=="No free berth",rows
                    assert "Needs one free berth" in rows
                    assert bytes(p.memory[1,0x9800+32*warning:0x9800+32*warning+20])==bytes([5])*20
                    if wide: check_wide_jarek(p,accept=False)
                    p.screen.image.save(out/"refusal.png")
                    press(p,"b")
                    assert cartridge(p)==before
            finally:
                p.stop(save=False)

def main(old,new,planner):
    old,new,planner=map(lambda p:Path(p).resolve(),(old,new,planner))
    out=ROOT/"build/jarek-offer-review"
    out.mkdir(parents=True,exist_ok=True)
    for label,rom,wide in (("old",old,False),("new",new,True)):
        dest=out/label
        dest.mkdir(exist_ok=True)
        # Each variant has its own process-local observed-scene registry.
        from emulator_campaign_test import observed_scenes
        observed_scenes.clear()
        preview(rom,planner,wide,dest)
    # Capture the important pair before the longer campaign replay.
    for name in ("offer","refusal"):
        sheet=Image.new("RGB",(652,316),(16,20,30))
        draw=ImageDraw.Draw(sheet)
        for x,label,title in ((0,"old","Small illustration"),(332,"new","Art-first Jarek offer")):
            im=Image.open(out/label/(name+".png")).convert("RGB")
            assert im.size==(160,144)
            draw.text((x,3),title,fill="white")
            sheet.paste(im.resize((320,288),Image.Resampling.BILINEAR),(x,25))
        sheet.save(out/(name+"-comparison.png"))
    with TemporaryDirectory() as tmp:
        env=dict(os.environ,STORY_FONT_REVIEW="1",STORY_JAREK_REVIEW="1",STORY_WIDE_REVIEW="1")
        subprocess.run([sys.executable,ROOT/"scripts/emulator_campaign_test.py",new,planner],cwd=tmp,env=env,check=True)
    print("PASS: Jarek native portrait, cancellation/refusal, full campaign replay")

if __name__=="__main__":
    main(*sys.argv[1:])
