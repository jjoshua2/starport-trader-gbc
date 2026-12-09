#!/usr/bin/env python3
"""Actual native ROM captures of focus/state controls, with exact A/B masks."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from PIL import Image, ImageChops, ImageDraw
from audit_text_contrast import contrast
from emulator_defeat_test import (boot, press, screen_lines, open_hub_option,
                                   terminal_label, terminal_hud)
from emulator_autosave_test import raw

HUB_LABELS = ("MARKET", "GALAXY MAP", "SHIPYARD", "SERVICE", "BANK", "CAREER")
HUB_ROWS = (7, 9, 11, 12, 13, 15)
SERVICE_LABELS = ("REFUEL", "REPAIR HULL", "FUEL + REPAIR")

def row_box(row, width=20, x=0):
    return (x*8, row*8, (x+width)*8, (row+1)*8)

def run(rom, planner, out, baseline, legacy):
    out.mkdir(parents=True, exist_ok=True)
    captures = {}
    def capture(p, name, boxes=()):
        p.tick(1, render=True)
        screen = p.screen.image.convert("RGB")
        assert screen.size == (160, 144)
        ratios = []
        for box in boxes:
            colors = screen.crop(box).getcolors()
            assert colors and len(colors) == 2, (name, box, colors)
            ratio = contrast(colors[0][1], colors[1][1], 255)
            if not baseline:
                assert ratio >= 6.3, (name, box, ratio)
            ratios.append(ratio)
        filename = name+".png"
        screen.save(out/filename)
        captures[name] = {"file":filename, "boxes":boxes, "ratios":ratios,
                          "sha256":hashlib.sha256((out/filename).read_bytes()).hexdigest(),
                          "rows":screen_lines(p)}
    def fixture(root, name):
        local = root/(name+".gbc")
        shutil.copyfile(rom, local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()), "--"+name]))
        return boot(local)
    with TemporaryDirectory(prefix="starport-contrast-") as tmp:
        root = Path(tmp)
        for tech in range(1 if legacy else 8):
            p = fixture(root, f"dock-tech-{tech}")
            try:
                press(p, "a", settle=1200)
                before = raw(p)
                for i, label in enumerate(HUB_LABELS):
                    rows = screen_lines(p)
                    assert "> "+label in rows, (tech, i, rows)
                    if legacy:
                        assert terminal_hud(p) is None
                        pos=0x9800+32*HUB_ROWS[i]
                        assert bytes(p.memory[1,pos:pos+12]) == bytes([6])*12
                        boxes=[row_box(HUB_ROWS[i], 12)]
                    else:
                        assert terminal_hud(p) is not None and terminal_label(p, i) is True
                        boxes=[]
                    capture(p, f"{'legacy' if legacy else 'hub'}-t{tech}-{i}-{label.lower().replace(' ','-')}", boxes)
                    press(p, "down", settle=80)
                assert "> MARKET" in screen_lines(p) and raw(p)==before
            finally:
                p.stop(save=False)
        if not legacy:
            p = fixture(root, "quick-service")
            try:
                press(p, "a", settle=1200)
                open_hub_option(p, "SERVICE SHIP")
                before = raw(p)
                for i in (2, 1, 0):
                    rows=screen_lines(p)
                    assert rows[8+i] == "> "+SERVICE_LABELS[i], rows
                    pos=0x9800+32*(8+i)
                    assert bytes(p.memory[1,pos:pos+15])==bytes([6])*15
                    capture(p, f"service-{i}-{SERVICE_LABELS[i].lower().replace(' ','-')}", [row_box(8+i,15)])
                    if i:
                        press(p,"up")
                press(p,"b")
                assert raw(p)==before
                press(p,"select"); press(p,"up")
                assert "FLIGHT OPTIONS" in screen_lines(p)
                for _ in range(2):
                    rows=screen_lines(p)
                    boxes=[row_box(y,3,17) for y in range(4,15) if rows[y].endswith("ON")]
                    capture(p,"options-auto-fuel-"+("on" if rows[4].endswith("ON") else "off"),boxes)
                    press(p,"a",settle=1200)
            finally:
                p.stop(save=False)
            p = fixture(root, "service-tips")
            try:
                press(p,"a",settle=1200)
                open_hub_option(p,"SERVICE SHIP")
                p.button_press("a");p.tick(120,render=False);p.button_release("a")
                p.tick(30,render=False)
                for tip, label in (("fuel","3 manual fills"), ("repair","3 hull repairs")):
                    rows=screen_lines(p)
                    assert rows[3]=="FLIGHT TIP" and label in rows[5] and rows[11]=="> YES",rows
                    capture(p,f"tip-{tip}-yes",[row_box(11)])
                    if not baseline:
                        assert p.screen.image.convert("RGB").getpixel((159,63))==(8,32,72), "Tip must use Navigator dark background"
                    press(p,"down")
                    assert screen_lines(p)[12]=="> NO"
                    capture(p,f"tip-{tip}-no",[row_box(12)])
                    press(p,"up")
                    assert screen_lines(p)[11]=="> YES"
                    if tip=="fuel":
                        # Reproduce the existing pending-offer reboot route.
                        p.tick(520,render=False);p.stop()
                        p=boot(root/"service-tips.gbc");press(p,"a",settle=1200)
                        assert label in screen_lines(p)[5]
                        press(p,"b")
            finally:
                p.stop(save=False)
        if not legacy:
            # Deterministic newspaper fixtures cover purchase, refusal, auto-buy,
            # long personalized headlines, and navigation across every article.
            for case in ("news-browse","news-refusal","news-auto","news-paid-long"):
                p=fixture(root,case)
                try:
                    press(p,"a",settle=1200)
                    press(p,"select");press(p,"select")
                    rows=screen_lines(p)
                    if (rows[15]=="A: BUY" if baseline else rows[17]=="A: Buy     B: Cancel"):
                        capture(p,case+"-purchase")
                        press(p,"a")
                        rows=screen_lines(p)
                    if case=="news-refusal":
                        assert rows[13]=="Not enough credits",rows
                        capture(p,case+"-refused")
                    else:
                        count=1
                        while True:
                            assert rows[5]==f"HEADLINE {count}",rows
                            capture(p,case+f"-{count:03d}")
                            if not (rows[15]=="DOWN: NEXT" if baseline else rows[17]=="A: Next      B: Back"):break
                            press(p,"down");rows=screen_lines(p);count+=1
                            assert count<=128
                    press(p,"b")
                    assert screen_lines(p)[0]=="PORT REPORT"
                finally:p.stop(save=False)
    (out/"manifest.json").write_text(json.dumps({
        "rom_sha256":hashlib.sha256(rom.read_bytes()).hexdigest(),
        "baseline":baseline,"legacy":legacy,"captures":captures},indent=2)+"\n")
    print(f"PASS: {len(captures)} native captures at {out}",flush=True)

def compare(before, after, out):
    a=json.loads((before/"manifest.json").read_text())
    b=json.loads((after/"manifest.json").read_text())
    assert a["baseline"] and not b["baseline"] and a["legacy"]==b["legacy"]
    assert a["captures"].keys()==b["captures"].keys()
    out.mkdir(parents=True,exist_ok=True)
    report={}
    for name, old in a["captures"].items():
        new=b["captures"][name]
        assert old["boxes"]==new["boxes"],name
        x=Image.open(before/old["file"]).convert("RGB")
        y=Image.open(after/new["file"]).convert("RGB")
        is_tip=name.startswith("tip-")
        is_news=name.startswith("news-")
        mask=Image.new("L",x.size)
        d=ImageDraw.Draw(mask)
        if is_tip:
            # Palette 0 is shared by the world, body and unselected answer;
            # the icon has its own ramp. Match exact native pixel changes.
            replacements={(248,240,200):(8,32,72), (16,48,104):(216,248,224),
                          (224,240,216):(8,32,72), (24,56,96):(216,248,224),
                          (72,160,136):(32,88,80)}
            expected=x.copy()
            expected.putdata([replacements.get(v,v) for v in x.getdata()])
            assert expected.crop((0,0,160,128)).tobytes()==y.crop((0,0,160,128)).tobytes(),(name,"tip palette-only body change")
            assert old["rows"][:16]==new["rows"][:16],name
            assert new["rows"][16:18]==["D-pad: Select","A: Confirm     B: No"],new["rows"]
            colors=y.crop((0,136,160,144)).getcolors()
            assert len(colors)==2 and contrast(colors[0][1],colors[1][1],255)>=12.0,name
            mask.paste(255,(0,0,160,144))
        elif is_news:
            # Printed edition is deliberately redesigned; compare exact
            # original paid article words and ordering, not palette bytes.
            old_rows,new_rows=old["rows"],new["rows"]
            assert new_rows[0]=="LOCAL EDITION" and "Day " in new_rows[1],name
            if old_rows[15]=="A: BUY":
                assert new_rows[17]=="A: Buy     B: Cancel",name
                assert new_rows[6]=="THE GALAXY IN PRINT" and old_rows[8]==new_rows[7],name
                assert old_rows[10:12]==new_rows[11:13],name
                assert old_rows[13]==new_rows[13],name
            else:
                assert old_rows[3:5]==new_rows[3:5],(name,old_rows,new_rows)
                assert old_rows[5]==new_rows[5] and old_rows[7]==new_rows[6],name
                assert old_rows[9:14]==new_rows[7:12],(name,old_rows,new_rows)
                assert (old_rows[15]=="DOWN: NEXT")== (new_rows[17]=="A: Next      B: Back"),name
                assert new_rows[17] in ("A: Next      B: Back","A: Close     B: Back"),name
            mask.paste(255,(0,0,160,144))
        # The approved label normalization changes only the Options
        # command footer on these focus captures. Verify the exact new
        # string and keep every other unaffected pixel under comparison.
        if name.startswith("options-"):
            assert old["rows"][17]=="A TOGGLE  B BACK",old["rows"]
            assert new["rows"][17]=="A: Toggle    B: Back",new["rows"]
            colors=y.crop((0,136,160,144)).getcolors()
            assert len(colors)==2 and contrast(colors[0][1],colors[1][1],255)>=12.0,name
            d.rectangle((0,136,159,143),fill=255)
        if name.startswith("service-"):
            assert new["rows"][17]=="B: Back",new["rows"]
            assert new["rows"][16]==old["rows"][16].replace("A: CONFIRM SERVICE","A: Confirm service"),name
            d.rectangle((0,128,159,143),fill=255)
        for box in new["boxes"]:
            d.rectangle((box[0],box[1],box[2]-1,box[3]-1),fill=255)
            # The two foreground/background colors and glyph shapes are
            # unchanged except the single intended background entry.
            oc=x.crop(box).getcolors();nc=y.crop(box).getcolors()
            common={v for _,v in oc}&{v for _,v in nc}
            assert len(common)==1,(name,box,oc,nc)
            fg=next(iter(common))
            assert [v==fg for v in x.crop(box).getdata()]==[v==fg for v in y.crop(box).getdata()],(name,box)
        diff=ImageChops.difference(x,y)
        outside=Image.composite(diff,Image.new("RGB",x.size),ImageChops.invert(mask))
        assert outside.getbbox() is None, (name, "unexpected changed pixels",outside.getbbox())
        assert bool(diff.getbbox())==bool(new["boxes"] or is_news or is_tip or name.startswith("options-")),name
        report[name]={"before":old["ratios"],"after":new["ratios"],"outside_unchanged":True}
        # Exact nearest-neighbor diagnostic image, original PNGs retained.
        sheet=Image.new("RGB",(976,466),"#111923")
        draw=ImageDraw.Draw(sheet)
        draw.text((8,6),name+" | BEFORE (left) / AFTER (right)",fill="white")
        for i,im in enumerate((x,y)):
            sheet.paste(im.resize((480,432),Image.Resampling.NEAREST),(8+480*i,26))
        sheet.save(out/(name+".png"))
    (out/"comparison.json").write_text(json.dumps(report,indent=2)+"\n")
    print(f"PASS: {len(report)} matched native screens; exact tip recolor, newspaper story semantics, no changes outside allowed regions")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    sub=parser.add_subparsers(dest="command",required=True)
    cap=sub.add_parser("capture")
    for name in ("rom","planner","out"): cap.add_argument(name,type=Path)
    cap.add_argument("--baseline",action="store_true")
    cap.add_argument("--legacy",action="store_true")
    comp=sub.add_parser("compare")
    for name in ("before","after","out"):comp.add_argument(name,type=Path)
    args=parser.parse_args()
    if args.command=="capture":
        run(args.rom.resolve(),args.planner.resolve(),args.out,args.baseline,args.legacy)
    else:
        compare(args.before,args.after,args.out)

if __name__=="__main__":
    main()
