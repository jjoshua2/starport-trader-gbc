#!/usr/bin/env python3
"""Three real ROMs, identical packed careers; no simulated glyph overlays."""
from argparse import ArgumentParser
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, json, re, shutil, subprocess
from PIL import Image, ImageDraw
from emulator_encounter_actions import boot, press, open_hub_option, screen_lines
from emulator_interrupted_save import cartridge
from emulator_service_test import complete_map

def glyphs(name,size):
    source=(Path(__file__).resolve().parents[1]/"src/ui_font_tiles.h").read_text()
    data=re.search(rf"{name}\[{size}u\]=\{{(.*?)\}};",source,re.S).group(1)
    return bytes(map(int,data.replace(","," ").split()))

def font_addr(p):
    return 0x8000 if p.memory[0xff40]&0x10 else 0x9000

def font(p):
    a=font_addr(p)
    return bytes(p.memory[0,a:a+1520])

def medium_cells(text):
    return bytes(122 if c==" " else 96+ord(c)-ord("A") for c in text.upper())

def compare_maps(original,thin,medium,headings):
    assert original==thin,"Thin font unexpectedly changed tile or attribute maps"
    expected=list(thin)
    for row,label in headings.items():
        n=len(label)
        assert expected[row][:n]==bytes(ord(c)-32 for c in label)
        assert expected[18+row][:n]==bytes([1])*n
        expected[row]=medium_cells(label)+expected[row][n:]
        expected[18+row]=bytes([9])*n+expected[18+row][n:]
    assert tuple(expected)==medium,"Medium font touched cells beyond intended headings"

def run(rom,planner,out,kind):
    out.mkdir(parents=True,exist_ok=True)
    body=glyphs("ui_font_tiles",1520)
    heads=glyphs("ui_heading_tiles",848)[:26*16]
    maps,measurements={},{}
    with TemporaryDirectory(prefix="bank-font-") as tmp:
        for world in ("Frolix","Tarchannen"):
            local=Path(tmp)/(world+".gbc")
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()),"--bank-"+world.lower()]))
            p=boot(local)
            try:
                press(p,"a",1200)
                assert screen_lines(p)[1]==world,screen_lines(p)
                before=cartridge(p)
                hub_font=font(p)
                assert (hub_font==body)==(kind!="current"),"Wrong body font at hub"
                def capture(page):
                    p.tick(2,render=True)
                    name=world.lower()+"-"+page
                    assert font(p)==hub_font,"Bank overwrote body font"
                    if kind=="medium":
                        a=font_addr(p)+96*16
                        assert bytes(p.memory[1,a:a+416])==heads
                        assert bytes(p.memory[1,a+416:a+432])==bytes(16)
                    maps[name]=complete_map(p)
                    assert p.screen.image.size==(160,144)
                    p.screen.image.save(out/(name+".png"))
                open_hub_option(p,"BANK")
                capture("hall")
                assert screen_lines(p)[8:11]==[f"Credits:{1000:>10}",f"Debt:{0:>13}",f"Loan:{1000:>13}"],screen_lines(p)
                assert screen_lines(p)[12]=="",screen_lines(p)
                press(p,"up")
                capture("loan")
                assert screen_lines(p)[10]=="Amount: 500"
                press(p,"right")
                assert screen_lines(p)[12]=="Step: 1000"
                press(p,"b")
                assert complete_map(p)==maps[world.lower()+"-hall"]
                press(p,"right")
                capture("coverage")
                assert screen_lines(p)[4]=="No pod: death final"
                press(p,"b")
                assert complete_map(p)==maps[world.lower()+"-hall"]
                press(p,"b")
                assert screen_lines(p)[1]==world and font(p)==hub_font
                assert cartridge(p)==before,"Read-only finance review modified SRAM"
                # Same footer/color threshold as the existing bank UI
                # test, then check the final map after settling.
                assert "> BANK" in screen_lines(p),screen_lines(p)
                p.button_press("a")
                for frame in range(1,31):
                    p.tick(1,render=False)
                    if frame==2:p.button_release("a")
                    assert not p.memory[0xff4d]&0x80
                    if (screen_lines(p)[16]=="B: Back Start: Save" and
                        complete_map(p)[34][1:19]==bytes([2])*18):
                        p.button_release("a")
                        break
                else:raise AssertionError("Bank entry did not finish in 30 frames")
                measurements[world]=frame
                p.tick(3,render=False)
                assert complete_map(p)==maps[world.lower()+"-hall"]
                assert cartridge(p)==before
            finally:p.stop(save=False)
    return maps,measurements

def main(roms,planner,out):
    kinds=("current","thin","medium")
    results=[run(rom,planner,out/k, k) for rom,k in zip(roms,kinds)]
    names=list(results[0][0])
    assert all(list(r[0])==names for r in results)
    for name in names:
        world,page=name.split("-")
        labels={0:world.title()+" Bank"}
        if page!="hall":labels[3]={"loan":"BORROW CREDITS","coverage":"SHIP COVERAGE"}[page]
        compare_maps(*(r[0][name] for r in results),labels)
        # A/B/C captures are actual native framebuffer pixels. The vault,
        # side rails and credit badge must remain byte-for-byte identical.
        pictures=[Image.open(out/k/(name+".png")).convert("RGB") for k in kinds]
        regions=[(0,8,160,64),(0,64,8,144),(152,64,160,144)] if page=="hall" else [(136,0,160,8)]
        for region in regions:
            assert len({im.crop(region).tobytes() for im in pictures})==1,(name,region)
        for row in range(18):
            if row not in labels:
                assert pictures[1].crop((0,row*8,160,row*8+8)).tobytes()==pictures[2].crop((0,row*8,160,row*8+8)).tobytes(),(name,row)
    for scale in (1,2):
        w,h=160*scale,144*scale
        sheet=Image.new("RGB",(3*w+32,24+(h+24)*len(names)),"#141923")
        draw=ImageDraw.Draw(sheet)
        for i,label in enumerate(("Current ROM","Thin font","Thin + medium headings")):
            draw.text((4+i*(w+8),5),label,fill="white")
        for i,name in enumerate(names):
            y=24+i*(h+24)
            draw.text((4,y),name,fill="white")
            for j,k in enumerate(kinds):
                with Image.open(out/k/(name+".png")) as im:
                    sheet.paste(im.resize((w,h),Image.Resampling.NEAREST),(4+j*(w+8),y+16))
        sheet.save(out/f"bank-font-review-{scale}x.png")
    manifest={"roms":{k:hashlib.sha256(r.read_bytes()).hexdigest() for k,r in zip(kinds,roms)},
              "screens":names,"entry_frames":{k:r[1] for k,r in zip(kinds,results)},
              "heading_tiles":"VRAM bank 1, 96..122; hall art 0..95",
              "sram":"all four banks unchanged", "art_pixels":"identical"}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    assert all(n<=12 for r in results for n in r[1].values()),manifest
    print("PASS: real native bank typography, exact maps/VRAM, art, SRAM and entry latency",manifest)

if __name__=="__main__":
    p=ArgumentParser()
    for arg in ("current","thin","medium","planner"):p.add_argument(arg,type=Path)
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    main((a.current,a.thin,a.medium),a.planner,a.output)
