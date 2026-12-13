#!/usr/bin/env python3
"""Native contrast acceptance for #384 and #385 on the integrated game ROM.

Use the same real controller states on the already-tested trade base and
the integrated newspaper ROM. Preserve exact visible pixels on these
unaffected screens; do not infer contrast from source RGB constants.
With no baseline argument, independently enforce the same eight native
states plus the six hub signs, Classic warnings and mixed rankings.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
from math import dist
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image, ImageChops
from emulator_defeat_test import boot, press, screen_lines, open_hub_option, graphical_footer
from emulator_defeat_test import open_title_menu, terminal_scene_data, terminal_label
from emulator_trade_panel_review import luminance


def text_contrast(image,box,minimum,label):
    colors=image.crop(box).getcolors()
    assert colors is not None and len(colors)==2,(label,box,colors)
    lo,hi=sorted(luminance(rgb) for _,rgb in colors)
    ratio=(hi+.05)/(lo+.05)
    assert ratio>=minimum,(label,box,ratio,minimum)
    return ratio


def check_separation(a, b):
    """Regression floors in linear RGB, including simulated deuteranopia."""
    def linear(rgb):
        return tuple(v/12.92 if v <= .04045 else ((v+.055)/1.055)**2.4
                     for v in (c/255 for c in rgb))

    def simulate(rgb):
        # Machado, Oliveira & Fernandes (2009), deuteranomaly severity 1.
        matrix = ((.367322,.860646,-.227968), (.280085,.672501,.047413),
                  (-.011820,.042940,.968881))
        return tuple(max(0, min(1, sum(c*k for c,k in zip(rgb,row)))) for row in matrix)

    first, second = linear(a), linear(b)
    normal = dist(first, second)
    simulated = dist(simulate(first), simulate(second))
    assert min(normal, simulated) >= .10, (a, b, normal, simulated)
    return {"linear_distance": normal, "simulated_distance": simulated}


def hub_signs(p, out, records):
    # Scenery shares the middle inks. Read the actual arrow tip and its
    # one-pixel outline instead of treating a whole sign as flat text.
    signs = terminal_scene_data(p)[2][:6]
    labels = ("market", "navigator", "shipyard", "service", "bank", "career")
    assert len(signs) == len(labels)
    first = None
    for i, (x, y, width) in enumerate(signs):
        assert [terminal_label(p,j) for j in range(6)] == [i==j for j in range(6)]
        image = p.screen.image.convert("RGB")
        box = (x*8, (y+3)*8, (x+width)*8, (y+4)*8)
        sign = image.crop(box)
        ink, outline = sign.getpixel((3,4)), sign.getpixel((4,4))
        assert sum(n for n, rgb in sign.crop((6,0,width*8,8)).getcolors() if rgb == ink) >= 30
        ratio = (luminance(ink)+.05)/(luminance(outline)+.05)
        assert ratio >= 7, (labels[i], ratio)
        if first is None:
            first, first_box = image, box
        else:
            diff = ImageChops.difference(first, image)
            for rect in (first_box, box):
                diff.paste((0,0,0), rect)
            assert not diff.getbbox(), (labels[i], diff.getbbox())
        name = "hub-" + labels[i]
        image.save(out/(name+".png"))
        records[name] = {"contrast": ratio, "minimum": 7, "box": box}
        press(p,"down")
    assert first.tobytes() == p.screen.image.convert("RGB").tobytes()


def outcome_colors(p, out, records):
    open_title_menu(p)
    press(p,"down",settle=1200)
    rows = screen_lines(p)
    assert rows[2:13:5] == ["1. MOON VICTORY", "2. RETIRED", "3. SHIP LOST"], rows
    assert rows[15] == "Worth: -12500", rows
    image = p.screen.image.convert("RGB")
    inks, ratios = {}, {}
    for y, role in ((2,4), (7,2), (12,5), (15,5)):
        addr = 0x9800 + y*32
        assert bytes(p.memory[1,addr:addr+20]) == bytes([role])*20
        box = (0,8*y,160,8*(y+1))
        ratios[rows[y]] = text_contrast(image,box,7,rows[y])
        inks[y] = max((rgb for _,rgb in image.crop(box).getcolors()),key=luminance)
    assert inks[12] == inks[15] and len(set(inks.values())) == 3
    records["ranking-outcomes"] = {**check_separation(inks[2], inks[12]), "contrast_by_row":ratios}
    image.save(out/"ranking-outcomes.png")


def warning(p, out, records, name, row, role, label):
    assert screen_lines(p)[row] == label, screen_lines(p)
    addr = 0x9800 + row*32
    assert bytes(p.memory[1,addr:addr+20]) == bytes([role])*20
    image = p.screen.image.convert("RGB")
    box = (0,8*row,160,8*(row+1))
    records[name] = {"contrast":text_contrast(image,box,7,label), "minimum":7, "box":box}
    image.save(out/(name+".png"))
    return min((rgb for _,rgb in image.crop(box).getcolors()),key=luminance)


def run(rom,planner,out,*,production=False):
    out.mkdir(parents=True,exist_ok=True)
    records={}
    def save(p,name,box,minimum,expected_attrs,ink_box=None):
        p.tick(1,render=True)
        image=p.screen.image.convert("RGB")
        assert image.size==(160,144)
        x,y,w,h=box
        assert h-y==8
        attrs=bytes(p.memory[1,0x9800+32*(y//8)+x//8:0x9800+32*(y//8)+w//8])
        assert attrs==bytes([expected_attrs])*((w-x)//8),(name,attrs)
        ratio=text_contrast(image,ink_box or box,minimum,name)
        label=graphical_footer(p)
        assert label is not None,(name,screen_lines(p))
        # Service reuses the dark dock body palette. All three controls
        # now meet the same high-contrast footer requirement.
        footer_slot=0 if name.startswith("service-") else 4 if name.startswith("tip-") else 3
        footer_minimum=12.0
        if name.startswith("service-"):assert label=="A: Confirm B: Back",label
        assert bytes(p.memory[1,0x9800+32*17:0x9800+32*17+20])==bytes([footer_slot])*20,(name,footer_slot)
        footer_ratio=text_contrast(image,(0,136,160,144),footer_minimum,name+" footer")
        image.save(out/(name+".png"))
        records[name]={"contrast":ratio,"footer_contrast":footer_ratio,
                       "minimum":minimum,"footer_minimum":footer_minimum,"footer_slot":footer_slot,
                       "box":ink_box or box,"footer":label}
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
            if production:
                hub_signs(p, out, records)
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
            # All three tiles use BG1. Measure the actual ON letters on
            # their inset backing, excluding the LED and rounded corners.
            save(p,"options-auto-fuel-on",(136,32,160,40),6.5,14,(139,33,150,38))
            press(p,"a",settle=1200)
            assert screen_lines(p)[4].endswith("OFF")
            p.tick(1,render=True)
            assert bytes(p.memory[1,0x9891:0x9894])==bytes([15])*3
            text_contrast(p.screen.image.convert("RGB"),(139,33,156,38),6.5,"OFF")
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
        if production:
            p = boot(fixture(root,"ranking-colors"))
            try:
                outcome_colors(p, out, records)
                press(p,"b")
                open_title_menu(p)
                press(p,"select")
                press(p,"left")
                caution = warning(p,out,records,"classic-caution",13,4,"Spend 1 more point")
            finally:
                p.stop(save=False)
            p = boot(fixture(root,"news-refusal"))
            try:
                press(p,"a",settle=1200)
                press(p,"select")
                press(p,"select")
                press(p,"a")
                danger = warning(p,out,records,"classic-danger",13,5,"Not enough credits")
                records["classic-danger"].update(check_separation(caution,danger))
            finally:
                p.stop(save=False)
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
        records=run(args.candidate,args.planner,args.output,production=True)
        assert len(records)==17,records
        print("PASS: 14 focus states, Classic warning colors and all three ranking outcomes")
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
