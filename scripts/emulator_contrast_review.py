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
                          "sha256":hashlib.sha256((out/filename).read_bytes()).hexdigest()}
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
        mask=Image.new("L",x.size)
        d=ImageDraw.Draw(mask)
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
        assert bool(diff.getbbox())==bool(new["boxes"]),name
        report[name]={"before":old["ratios"],"after":new["ratios"],"outside_unchanged":True}
        # Exact nearest-neighbor diagnostic image, original PNGs retained.
        sheet=Image.new("RGB",(976,466),"#111923")
        draw=ImageDraw.Draw(sheet)
        draw.text((8,6),name+" | BEFORE (left) / AFTER (right)",fill="white")
        for i,im in enumerate((x,y)):
            sheet.paste(im.resize((480,432),Image.Resampling.NEAREST),(8+480*i,26))
        sheet.save(out/(name+".png"))
    (out/"comparison.json").write_text(json.dumps(report,indent=2)+"\n")
    print(f"PASS: {len(report)} matched native screens; no pixels outside intended cells changed")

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
