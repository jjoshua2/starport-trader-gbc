#!/usr/bin/env python3
"""Native contrast acceptance for issue #385 on the integrated game ROM.

Use the same real controller states on the already-tested trade base and
the integrated newspaper ROM. Preserve exact visible pixels on these
unaffected screens; do not infer contrast from source RGB constants.
With no baseline argument, independently enforce the same eight native
state and contrast checks on the ordinary production ROM.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image
from emulator_defeat_test import boot, press, screen_lines, open_hub_option, graphical_footer
from emulator_trade_panel_review import luminance


def text_contrast(image,box,minimum,label):
    colors=image.crop(box).getcolors()
    assert colors is not None and len(colors)==2,(label,box,colors)
    lo,hi=sorted(luminance(rgb) for _,rgb in colors)
    ratio=(hi+.05)/(lo+.05)
    assert ratio>=minimum,(label,box,ratio,minimum)
    return ratio


def run(rom,planner,out):
    out.mkdir(parents=True,exist_ok=True)
    records={}
    def save(p,name,box,minimum,expected_attrs):
        p.tick(1,render=True)
        image=p.screen.image.convert("RGB")
        assert image.size==(160,144)
        x,y,w,h=box
        assert h-y==8
        attrs=bytes(p.memory[1,0x9800+32*(y//8)+x//8:0x9800+32*(y//8)+w//8])
        assert attrs==bytes([expected_attrs])*((w-x)//8),(name,attrs)
        ratio=text_contrast(image,box,minimum,name)
        label=graphical_footer(p)
        assert label is not None,(name,screen_lines(p))
        # The pre-existing service footer reuses the dock heading
        # palette 1 (all eight palette slots are allocated). On the exact
        # accepted trade parent it measures 6.796:1. It is not a neutral
        # footer; require its own measured floor and exact A/B pixels
        # below. Tips and Options DO use the 12:1 neutral-footer standard.
        footer_slot=1 if name.startswith("service-") else 4 if name.startswith("tip-") else 3
        footer_minimum=6.79 if footer_slot==1 else 12.0
        assert bytes(p.memory[1,0x9800+32*17:0x9800+32*17+20])==bytes([footer_slot])*20,(name,footer_slot)
        footer_ratio=text_contrast(image,(0,136,160,144),footer_minimum,name+" footer")
        image.save(out/(name+".png"))
        records[name]={"contrast":ratio,"footer_contrast":footer_ratio,
                       "minimum":minimum,"footer_minimum":footer_minimum,"footer_slot":footer_slot,
                       "box":box,"footer":label}
        print(f"FOCUS {name}: {ratio:.2f}:1; footer {footer_ratio:.2f}:1")
    def fixture(root,name):
        local=root/(name+".gbc")
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--"+name]))
        return local
    with TemporaryDirectory(prefix="starport-focus-") as tmp:
        root=Path(tmp)
        local=fixture(root,"quick-service")
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            open_hub_option(p,"SERVICE SHIP")
            for i,label in ((2,"FUEL + REPAIR"),(1,"REPAIR HULL"),(0,"REFUEL")):
                rows=screen_lines(p)
                assert rows[8+i]=="> "+label,rows
                save(p,"service-"+str(i),(0,(8+i)*8,120,(9+i)*8),7.0,6)
                if i:press(p,"up")
            press(p,"b")
            press(p,"select");press(p,"up")
            assert screen_lines(p)[3]=="FLIGHT OPTIONS"
            if screen_lines(p)[4].endswith("OFF"):press(p,"a",settle=1200)
            assert screen_lines(p)[4].endswith("ON")
            save(p,"options-auto-fuel-on",(136,32,160,40),6.5,6)
        finally:p.stop(save=False)
        local=fixture(root,"service-tips")
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            open_hub_option(p,"SERVICE SHIP")
            p.button_press("a");p.tick(120,render=False);p.button_release("a")
            p.tick(30,render=False)
            for tip,words in (("fuel","3 manual fills"),("repair","3 hull repairs")):
                rows=screen_lines(p)
                assert rows[3]=="FLIGHT TIP" and words in rows[5] and rows[11]=="> YES",rows
                # Sample body ink on the regular Navigator background,
                # not the illustration. It must remain dark.
                p.tick(1,render=True)
                image=p.screen.image.convert("RGB")
                bg=image.getpixel((159,63))
                assert luminance(bg)<.1,(tip,bg)
                text_contrast(image,(0,56,160,64),7.0,tip+" body")
                save(p,"tip-"+tip+"-yes",(0,88,160,96),7.0,7)
                press(p,"down")
                assert screen_lines(p)[12]=="> NO"
                save(p,"tip-"+tip+"-no",(0,96,160,104),7.0,7)
                press(p,"up")
                if tip=="fuel":
                    # Existing tested pending-offer save/reboot route.
                    p.tick(520,render=False);p.stop()
                    p=boot(local);press(p,"a",settle=1200)
                    assert words in screen_lines(p)[5]
                    press(p,"b")
        finally:p.stop(save=False)
    (out/"manifest.json").write_text(json.dumps({
        "rom_sha256":hashlib.sha256(rom.read_bytes()).hexdigest(),
        "records":records},indent=2)+"\n")
    return records


def main(argv=None):
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate",type=Path)
    parser.add_argument("baseline",type=Path,nargs="?",
                        help="optional reference ROM for exact before/after comparison")
    parser.add_argument("planner",type=Path)
    parser.add_argument("output",type=Path)
    args=parser.parse_args(argv)
    if args.baseline is None:
        records=run(args.candidate,args.planner,args.output)
        assert len(records)==8,records
        print("PASS: all eight native focus states meet contrast and control requirements")
        return
    a=run(args.baseline,args.planner,args.output/"trade-base")
    b=run(args.candidate,args.planner,args.output/"combined")
    assert a.keys()==b.keys() and len(b)==8
    for name in b:
        old=Image.open(args.output/"trade-base"/(name+".png")).convert("RGB")
        new=Image.open(args.output/"combined"/(name+".png")).convert("RGB")
        assert old.tobytes()==new.tobytes(),name
    assert a==b
    print("PASS: all eight original focus states pixel-identical after newspaper integration")


if __name__=="__main__":
    main()
