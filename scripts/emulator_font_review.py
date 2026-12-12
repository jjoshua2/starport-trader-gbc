#!/usr/bin/env python3
"""Capture paired genuine GBC screens using identical packed-SRAM fixtures.
Not release acceptance, and no font choice/save preference is introduced.
"""
from argparse import ArgumentParser
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, json, re, shutil, subprocess
from PIL import Image, ImageDraw
from emulator_defeat_test import boot, press, open_hub_option, screen_lines, terminal_hud, font_preview_data, glyph_address, EMPHASIS_BASE, EMPHASIS_CHARS, terminal_data, terminal_label
from emulator_interrupted_save import cartridge
from emulator_service_test import ui_font_bytes, check_ui_font, complete_map


def expected_font():
    source=(Path(__file__).resolve().parents[1]/"src/ui_font_tiles.h").read_text()
    return bytes(map(int,re.search(r"ui_font_tiles\[1520u\]=\{(.*?)\};",source,re.S).group(1).replace(","," ").split()))

def run(rom, planner, out, expected, candidate):
    out.mkdir(parents=True,exist_ok=True)
    maps={}
    failures=[]
    def capture(p,name,*labels):
        rows=screen_lines(p)
        assert all(label in rows for label in labels),(name,rows)
        p.tick(1,render=True)
        assert p.screen.image.size==(160,144)
        p.screen.image.save(out/(name+".png"))
        # Preserve all content/attributes. Normalize only the explicitly
        # planned medium-weight spans after exact glyph-byte validation.
        if name!="title":assert "STARPORT TRADER" not in rows,(name,rows)
        planes=list(complete_map(p))
        # Weight is a structural role, not a selection or per-button effect.
        spans={
            "spaceport": ((0,0,10),(17,1,17)),
            "spaceport-map-focus": ((0,0,10),(17,1,17)),
            "max-hud": ((0,0,10),(17,1,17)),
            "market": ((0,0,6),(1,0,10)),
            "port-report": ((0,0,11),(1,3,10),(3,0,10),(8,1,6),(8,11,7)),
            "service": ((0,2,15),),
            "career": ((3,2,16),),
            "combat": ((0,2,15),),
        }.get(name,())
        if name=="port-report":
            assert rows[0]=="PORT REPORT" and rows[3]=="L: Crew  Up: Options",rows
            # The orbital inset occupies the last five cells of both rows.
            assert planes[18]==bytes([1])*15+bytes([7])*5
            assert planes[19][15:]==bytes([7])*5
            assert all(210<=tile<220 for row in planes[:2] for tile in row[15:])
        if name in ("spaceport","spaceport-map-focus","max-hud"):
            states=[terminal_label(p,i) for i in range(8)]
            assert None not in states and states.count(True)==1,states
        if name=="title":
            # All six menu lines use ordinary bank-0 ASCII tiles.
            assert all(tile<95 for row in planes[12:18] for tile in row)
        if candidate and name=="news":
            # A newspaper intentionally uses medium masthead and headline
            # glyphs, not the bank-1 editorial cut. Normalize only verified
            # medium glyph bytes, retaining actual article/ornament cells.
            heading=font_preview_data()[1]
            for y in (3,4,7,8,9,10,11):
                tiles=bytearray(planes[y])
                for x,t in enumerate(tiles):
                    if not planes[18+y][x]&8 and EMPHASIS_BASE<=t<EMPHASIS_BASE+len(EMPHASIS_CHARS):
                        addr=glyph_address(p,t)
                        k=t-EMPHASIS_BASE
                        assert bytes(p.memory[0,addr:addr+16])==heading[k*16:(k+1)*16]
                        tiles[x]=ord(EMPHASIS_CHARS[k])-32
                planes[y]=bytes(tiles)
        if candidate and spans:
            heading=font_preview_data()[1]
            address=glyph_address(p,EMPHASIS_BASE)
            required=heading[:26*16] if name in ("service","career","combat") else heading
            assert bytes(p.memory[0,address:address+len(required)])==required,"Wrong medium glyphs"
            converted=0
            for y,x,w in spans:
                tiles=bytearray(planes[y])
                for at in range(x,x+w):
                    t=tiles[at]
                    if EMPHASIS_BASE<=t<EMPHASIS_BASE+len(EMPHASIS_CHARS):
                        assert not planes[18+y][at]&8,(name,y,at)
                        tiles[at]=ord(EMPHASIS_CHARS[t-EMPHASIS_BASE])-32
                        converted+=1
                    else:
                        assert chr(t+32) not in EMPHASIS_CHARS,(name,y,at,t)
                planes[y]=bytes(tiles)
            assert converted>0,name
        maps[name]=[row.hex() for row in planes]
        if ui_font_bytes(p)!=expected:failures.append(name)
    with TemporaryDirectory(prefix="font-review-") as tmp:
        for fixture in ("dock-tech-7","ui-layout-extremes","continuous-shield-only"):
            local=Path(tmp)/(fixture+".gbc")
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([str(planner.resolve()),"--"+fixture]))
            p=boot(local)
            try:
                if not candidate and expected is None:
                    expected=ui_font_bytes(p)
                    assert expected!=expected_font(),"Default unexpectedly uses candidate font"
                if fixture=="dock-tech-7":
                    capture(p,"title","A: CONTINUE")
                before=cartridge(p)
                press(p,"a",1200)
                if fixture=="continuous-shield-only":
                    capture(p,"combat","Battle round: 0")
                    assert cartridge(p)==before
                    continue
                assert terminal_hud(p),screen_lines(p)
                if fixture=="ui-layout-extremes":
                    capture(p,"max-hud","Credits: 99999999","Day 65535","Termite 70/70 bays")
                    open_hub_option(p,"BANK")
                    capture(p,"max-bank",f"Credits:{99999999:>10}",f"Debt:{99999999:>13}",f"Loan:{0:>13}")
                    press(p,"b")
                    press(p,"select")
                    press(p,"select") # paid fixture; opening news doesn't spend
                    capture(p,"news")
                    press(p,"b");press(p,"b")
                else:
                    capture(p,"spaceport","SELECT: PORT INFO","> MARKET")
                    press(p,"down")
                    capture(p,"spaceport-map-focus","> NAVIGATOR")
                    press(p,"up")
                    for label,name in (("MARKET","market"),("GALAXY MAP","map"),("SHIPYARD","shipyard"),
                                       ("SERVICE SHIP","service"),("BANK","bank"),("CAREER","career")):
                        open_hub_option(p,label)
                        capture(p,name)
                        press(p,"b")
                        assert terminal_hud(p),screen_lines(p)
                    press(p,"select")
                    capture(p,"port-report","PORT REPORT")
                    press(p,"b")
                assert cartridge(p)==before,"Read-only font review changed SRAM"
            finally:p.stop(save=False)
    return maps,failures,expected

def main(baseline,preview,planner,out):
    expected=expected_font()
    original,old_failures,_=run(baseline,planner,out/"original",None,False)
    updated,new_failures,_=run(preview,planner,out/"candidate",expected,True)
    assert original.keys()==updated.keys()
    names=list(original)
    for scale in (1,2,3):
        w,h=160*scale,144*scale
        sheet=Image.new("RGB",(2*w+16, (h+25)*len(names)+24),"#171b25")
        draw=ImageDraw.Draw(sheet)
        draw.text((4,5),"Existing console",fill="white")
        draw.text((w+12,5),"Candidate",fill="white")
        for row,name in enumerate(names):
            y=24+row*(h+25)
            draw.text((4,y),name,fill="white")
            for col,kind in enumerate(("original","candidate")):
                with Image.open(out/kind/(name+".png")) as img:
                    sheet.paste(img.resize((w,h),Image.Resampling.NEAREST),(4+col*(w+8),y+18))
        sheet.save(out/f"font-review-{scale}x.png")
    differing=[name for name in names if original[name]!=updated[name]]
    manifest={"baseline_sha256":hashlib.sha256(baseline.read_bytes()).hexdigest(),
              "candidate_sha256":hashlib.sha256(preview.read_bytes()).hexdigest(),
              "screens":names,"original_font_overwritten":old_failures,"candidate_font_overwritten":new_failures,
              "intentional_tile_difference":"Page headings, Port Report sections/location and spaceport footer; normalized after exact glyph verification; title menu and all scene signs retain thin weight",
              "map_differences":differing}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    assert not (old_failures or new_failures or differing),manifest
    print("PASS: actual default/candidate font bytes and identical visible maps (apart from verified emphasis tiles) for",len(names),"paired native captures")

if __name__=="__main__":
    p=ArgumentParser()
    for name in ("baseline","preview","planner"):p.add_argument(name,type=Path)
    p.add_argument("--output",required=True,type=Path)
    a=p.parse_args();main(a.baseline,a.preview,a.planner,a.output)
