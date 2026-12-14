#!/usr/bin/env python3
"""Native same-font moon offer before/after, including cancellation and refusal."""
from pathlib import Path
import os
import subprocess
import sys
from tempfile import TemporaryDirectory
from PIL import Image, ImageDraw

from emulator_campaign_test import fixture, open_event
from emulator_defeat_test import boot, press, screen_lines, check_wide_moon
from emulator_interrupted_save import cartridge

ROOT=Path(__file__).resolve().parents[1]

def preview(rom,planner,wide,out):
    os.environ["STORY_FONT_REVIEW"]="1"
    os.environ["STORY_WIDE_REVIEW"]="1" if wide else "0"
    os.environ["MOON_LATE_CAPTURE"]=str(out/"late-diagnostic.png")
    with TemporaryDirectory() as tmp:
        for case in ("moon","moon-poor"):
            p=boot(fixture(rom,planner,tmp,case))
            try:
                press(p,"a",settle=1200)
                before=cartridge(p)
                warning="Not enough credits" if case=="moon-poor" else None
                open_event(p,"MOON FOR SALE",warning=warning,accept=not warning)
                assert "Buy a private moon" in screen_lines(p)
                assert "near Utopia." in screen_lines(p)
                assert "Price: 500000 cr" in screen_lines(p)
                if case=="moon":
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
                    assert "Claim moon at Utopia" in screen_lines(p)
                else:
                    press(p,"a",settle=1200)
                    rows=screen_lines(p)
                    warning=16 if wide else 13
                    assert rows[warning]=="Not enough credits",rows
                    assert "Price: 500000 cr" in rows
                    assert bytes(p.memory[1,0x9800+32*warning:0x9800+32*warning+20])==bytes([5])*20
                    if wide: check_wide_moon(p,warning="Not enough credits",accept=False)
                    p.screen.image.save(out/"refusal.png")
                    press(p,"b")
                    assert cartridge(p)==before
            finally:
                p.stop(save=False)

def main(old,new,planner):
    old,new,planner=map(lambda p:Path(p).resolve(),(old,new,planner))
    out=ROOT/"build/moon-offer-review"
    out.mkdir(parents=True,exist_ok=True)
    for label,rom,wide in (("old",old,False),("new",new,True)):
        dest=out/label
        dest.mkdir(exist_ok=True)
        preview(rom,planner,wide,dest)
        with TemporaryDirectory() as tmp:
            env=dict(os.environ,STORY_FONT_REVIEW="1",STORY_WIDE_REVIEW="1" if wide else "0")
            subprocess.run([sys.executable,ROOT/"scripts/emulator_campaign_test.py",rom,planner],cwd=tmp,env=env,check=True)
    for name in ("offer","refusal"):
        sheet=Image.new("RGB",(652,316),(16,20,30))
        draw=ImageDraw.Draw(sheet)
        for x,label,title in ((0,"old","Small illustration"),(332,"new","Art-first moon offer")):
            im=Image.open(out/label/(name+".png")).convert("RGB")
            assert im.size==(160,144)
            draw.text((x,3),title,fill="white")
            sheet.paste(im.resize((320,288),Image.Resampling.BILINEAR),(x,25))
        sheet.save(out/(name+"-comparison.png"))
    print("PASS: native moon purchase/refusal before/after and full campaign controller replay")

if __name__=="__main__":
    main(*sys.argv[1:])
