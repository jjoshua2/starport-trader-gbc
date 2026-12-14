#!/usr/bin/env python3
"""Capture the same real newspaper edition on the trade base and integrated ROM."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image, ImageDraw
from emulator_defeat_test import boot, press, screen_lines, graphical_footer
from emulator_focus_contrast import text_contrast

FIXTURES=("news-browse","news-refusal","news-auto","news-paid-long",
          "news-cover-a","news-cover-b")
COVER="A: Buy B: Cancel"
NEXT="A: Next B: Back"
CLOSE="A: Close B: Back"


def credits(p):
    return int(next(s.split()[1] for s in screen_lines(p) if s.startswith("Credits: ")))


def footer(p, label):
    assert graphical_footer(p)==label
    off=0x9800+32*17
    tiles=bytes(p.memory[0,off:off+20])
    attrs=bytes(p.memory[1,off:off+20])
    right=18-len(label.rsplit("B: ",1)[1])
    if label.startswith("A: "):assert tiles[0:2]==bytes([95,0])
    else:assert 95 not in tiles
    assert tiles[right:right+2]==bytes([96,0])
    assert attrs==bytes([7])*20
    img=p.screen.image.convert("RGB")
    return text_contrast(img,(0,136,160,144),12.0,label)


def newspaper_text_contrast(image,rows):
    """Measure real pixels in each decoded text row, not decorative art.

    The decoder masks only known bank-1 photo tiles and exact rules.
    Text rows here contain no photos or ornaments and use two colors.
    """
    result={}
    for y,row in enumerate(rows):
        if not row:continue
        minimum=7.0 if row=="Not enough credits" else 12.0
        result[str(y)]=text_contrast(image,(0,y*8,160,(y+1)*8),minimum,row)
    return result


def run(rom, planner, out, old):
    out.mkdir(parents=True,exist_ok=True)
    records={}
    for case in FIXTURES:
        with TemporaryDirectory(prefix="starport-combined-news-") as temp:
            local=Path(temp)/"review.gbc"
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()),"--"+case]))
            p=boot(local)
            try:
                press(p,"a",settle=1200)
                initial=credits(p)
                press(p,"select");press(p,"select")
                paid=case in ("news-auto","news-paid-long")
                def capture(name, expected=None):
                    p.tick(1,render=True)
                    rows=screen_lines(p)
                    image=p.screen.image.convert("RGB")
                    assert image.size==(160,144)
                    ratio=None
                    text_rows={}
                    if not old:
                        ratio=footer(p,expected)
                        assert rows[0]=="LOCAL EDITION"
                        text_rows=newspaper_text_contrast(image,rows)
                    file=case+"-"+name+".png"
                    image.save(out/file)
                    records[case+"-"+name]={"file":file,"rows":rows,"contrast":ratio,"text_contrast":text_rows}
                    return rows
                if case not in ("news-auto","news-paid-long"):
                    cover="B: Cancel" if case=="news-refusal" else COVER
                    rows=capture("cover",cover)
                    assert (rows[15]=="A: BUY" if old else rows[17]==cover),rows
                    press(p,"a",settle=1200)
                    if case=="news-refusal":
                        assert "Not enough credits" in screen_lines(p)
                        capture("refused",cover)
                    else:paid=True
                if paid:
                    count=1
                    while True:
                        rows=screen_lines(p)
                        assert rows[5]==f"HEADLINE {count}",rows
                        more=(rows[15]=="DOWN: NEXT") if old else (rows[17]==NEXT)
                        capture(f"story-{count:03d}",NEXT if more else CLOSE)
                        if not more:break
                        press(p,"down");count+=1
                        assert count<=128
                press(p,"b");assert screen_lines(p)[0]=="PORT REPORT"
                press(p,"b")
                final=credits(p)
                assert final==initial-(3 if paid and case!="news-paid-long" else 0),(case,initial,final)
                # Reread and leave: the same fee must not be charged again.
                press(p,"select");press(p,"select");press(p,"b");press(p,"b")
                assert credits(p)==final,(case,"repeat fee")
            finally:p.stop(save=False)
    manifest={"rom_sha256":hashlib.sha256(rom.read_bytes()).hexdigest(),"records":records}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    return records


def compare(before, after, out, a, b):
    assert a.keys()==b.keys(),(a.keys(),b.keys())
    out.mkdir(parents=True,exist_ok=True)
    for name,record in a.items():
        x,y=record["rows"],b[name]["rows"]
        if "-story-" in name:
            assert x[3:5]==y[3:5],(name,x,y)
            assert x[5]==y[5] and x[7]==y[6],(name,x,y)
            assert x[9:14]==y[7:12],(name,x,y)
            assert (x[15]=="DOWN: NEXT")== (y[17]==NEXT),name
        else:
            assert x[8]==y[7] and x[10:12]==y[11:13],(name,x,y)
            assert x[13]==y[13],(name,x,y)
        sheet=Image.new("RGB",(976,466),"#111923")
        draw=ImageDraw.Draw(sheet)
        draw.text((8,5),name+" | BEFORE / AFTER",fill="white")
        for i,(folder,item) in enumerate(((before,record),(after,b[name]))):
            with Image.open(folder/item["file"]) as img:
                sheet.paste(img.resize((480,432),Image.Resampling.NEAREST),(8+480*i,26))
        sheet.save(out/(name+".png"))
    ratios=[ratio for record in b.values() for ratio in record["text_contrast"].values()]
    assert ratios
    print(f"PASS: {len(a)} matched native newspaper screens, original text/order/cost, shared keycaps and one payment")
    print(f"PASS: {len(ratios)} native newspaper text rows, minimum {min(ratios):.2f}:1")


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    for name in ("candidate","baseline","planner","output"):cli.add_argument(name,type=Path)
    p=cli.parse_args()
    old=run(p.baseline,p.planner,p.output/"before",True)
    new=run(p.candidate,p.planner,p.output/"after",False)
    compare(p.output/"before",p.output/"after",p.output/"paired",old,new)
