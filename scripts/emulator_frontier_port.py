#!/usr/bin/env python3
"""Native T0–T7 port preview, actual damage/repair and latency."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, json, re, shutil, subprocess, sys
from emulator_clock_policy import speed_matches
from emulator_defeat_test import (boot, press, screen_lines, open_title_menu, open_hub_option,
                                  terminal_data, terminal_scene_data, terminal_hud,
                                  preview_font_active, font_preview_data,
                                  glyph_address, EMPHASIS_BASE)
from emulator_service_test import (complete_map, dock_art, check_native_berth,
                                   check_ui_font, ui_font_bytes, check_fire,
                                   dock_fire_state)
from emulator_interrupted_save import cartridge
from emulator_latency_test import market_ready


def fixture(rom, planner, path, name):
    local=path/(name+".gbc")
    shutil.copyfile(rom, local)
    local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [str(planner.resolve()), "--"+name]))
    return local


def measure(p, button, expected, budget):
    p.button_press(button)
    for elapsed in range(1,budget+1):
        p.tick(1,render=False)
        if elapsed==2:p.button_release(button)
        if complete_map(p)==expected and speed_matches(p):
            break
    else:raise AssertionError((button,budget,screen_lines(p)))
    p.button_release(button)
    p.tick(3,render=True)
    assert complete_map(p)==expected
    return elapsed


def check_heading(p):
    if preview_font_active(p):
        _, expected=font_preview_data()
        address=glyph_address(p,EMPHASIS_BASE)
        assert bytes(p.memory[0,address:address+len(expected)])==expected, "Stale medium heading patterns"


def activity(rom,planner,path,tech,out,reduced=False):
    """Check actual LCD pixels, including both edges of the idle interval."""
    from PIL import ImageChops
    local=fixture(rom,planner,path,f"dock-tech-{tech}")
    p=boot(local)
    try:
        if reduced:
            open_title_menu(p)
            for key in ("right","a","b"):press(p,key)
        press(p,"a",settle=100)
        assert terminal_scene_data(p)==terminal_data(tech=tech)
        still=p.screen.image.convert("RGB")
        saved=cartridge(p)
        assert not p.memory[0xff40]&2
        # Include all sign cells, even the gaps between letters. The
        # notice may contain arbitrary arrival, service or bounty text.
        protected=[(0,0,160,24),(0,48,160,56),(0,88,160,144)]
        protected.extend((8*x,24+8*y,8*(x+w),32+8*y)
                         for x,y,w in terminal_data(tech=tech)[2])
        variants=set()
        active=False
        passes=0
        spans=[]
        for frame in range(850 if not reduced else 480):
            p.tick(1,render=True)
            image=p.screen.image.convert("RGB")
            diff=ImageChops.difference(still,image)
            moving=bool(p.memory[0xff40]&2)
            if reduced:
                assert not moving and diff.getbbox() is None,(tech,frame)
                continue
            if moving and not active:
                passes+=1
                start=frame
            if active and not moving:
                spans.append(frame-start)
                if passes==2:local_end=frame
            active=moving
            if diff.getbbox():
                for rect in protected:
                    assert not diff.crop(rect).getbbox(),(tech,frame,rect)
            if moving:
                assert not any(p.memory[0xfe00+i*4] for i in range(2,40))
                if passes==2:
                    if diff.getbbox():variants.add(image.tobytes())
                    if frame==start+56:image.save(out/f"tech-{tech}-active.png")
                if passes==4 and frame==start+56:
                    press(p,"down",settle=3)
                    assert "> NAVIGATOR" in screen_lines(p) and not p.memory[0xff40]&2
                    break
            elif passes==2 and frame==local_end+4:
                assert diff.getbbox() is None,tech
        if not reduced:
            assert passes==4 and len(variants)>=3,(tech,passes,len(variants))
            expected=(88,88 if tech==6 else 128,88)
            assert len(spans)==3 and all(abs(a-b)<=2 for a,b in zip(spans,expected)),(tech,spans)
        assert cartridge(p)==saved
        print(f"PASS: T{tech} idle, reduced={reduced}, {len(variants)} local frames",flush=True)
    finally:p.stop(save=False)


def native_port(rom,planner,path,tech,out):
    local=fixture(rom,planner,path,f"dock-tech-{tech}")
    p=boot(local)
    try:
        font=ui_font_bytes(p)
        press(p,"a",settle=1200)
        before=cartridge(p)
        assert terminal_scene_data(p)==terminal_data(tech=tech)
        assert terminal_hud(p)[1:]==("0","1000","0/15","Gnat")
        check_native_berth(p,1)
        check_heading(p)
        art=dock_art(p,7); first=complete_map(p)
        p.tick(1,render=True)
        p.screen.image.save(out/f"tech-{tech}.png")
        press(p,"down")
        second=complete_map(p)
        assert "> NAVIGATOR" in screen_lines(p)
        press(p,"up")
        assert complete_map(p)==first
        cursor=measure(p,"down",second,4)
        press(p,"up")
        assert complete_map(p)==first
        for label in ("MARKET","NAVIGATOR","SHIPYARD","SERVICE SHIP","BANK","CAREER"):
            open_hub_option(p,label)
            check_ui_font(p,font)
            press(p,"b")
            assert dock_art(p,7)==art
            check_native_berth(p,1)
            check_heading(p)
        press(p,"down")
        assert complete_map(p)==first
        press(p,"left")
        rows=screen_lines(p)
        assert market_ready(rows),rows
        press(p,"b")
        press(p,"right");assert screen_lines(p)[2]=="GALAXY MAP SEL: View"
        press(p,"b");assert dock_art(p,7)==art
        press(p,"up");assert complete_map(p)==first
        assert screen_lines(p)[8]=="B:LOCAL MAP" and screen_lines(p)[16]=="HOLD START:TITLE"
        press(p,"b")
        tiles=p.memory[0,0x9800:0x9814]
        assert "".join(chr(t-191+65) if 191<=t<217 else chr(t-96+32) if 96<=t<191 else chr(t+32) for t in tiles).startswith("NAV / LOCAL"),screen_lines(p)
        press(p,"b")
        assert complete_map(p)==first and dock_art(p,7)==art
        assert cartridge(p)==before
        check_heading(p)
        press(p,"select")
        assert screen_lines(p)[6].startswith(f"Tech {tech}:")
        returned=measure(p,"b",first,12)
        check_heading(p)
        assert dock_art(p,7)==art
        assert cartridge(p)==before
        p.stop(save=False)
        p=boot(local)
        check_heading(p) # saved-career title owns the preloaded medium glyphs
        resumed=measure(p,"a",first,12)
        check_heading(p)
        assert dock_art(p,7)==art
        check_native_berth(p,1)
        check_ui_font(p,font)
        assert cartridge(p)==before
        print(f"PASS: T{tech} complete cursor {cursor}f, report return {returned}f, cold resume {resumed}f",flush=True)
        return {"cursor_frames":cursor,"report_return_frames":returned,
                "cold_resume_frames":resumed}
    finally:p.stop(save=False)


# Independent public-government expectations, in original table order.
# The production renderer's grouping is deliberately not imported:
# a changed runtime dispatch must not silently change the reference.
GOVERNMENTS=(
    ("Anarchy",0,5,0), ("Capitalist State",4,7,1),
    ("Communist State",1,5,0), ("Confederacy",1,6,0),
    ("Corporate State",4,7,1), ("Cybernetic State",6,7,4),
    ("Democracy",3,7,0), ("Dictatorship",0,7,3),
    ("Fascist State",4,7,3), ("Feudal State",0,3,2),
    ("Military State",2,7,3), ("Monarchy",0,5,2),
    ("Pacifist State",0,3,0), ("Socialist State",0,5,0),
    ("State of Satori",0,1,0), ("Technocracy",4,7,4),
    ("Theocracy",0,4,2),
)


def government_samples():
    """One legal world for every reachable tier/motif, plus every name."""
    result=[]
    seen=set()
    reachable=set()
    for tech in range(8):
        for motif in range(5):
            eligible=[i for i,(_,lo,hi,accent) in enumerate(GOVERNMENTS)
                      if lo<=tech<=hi and accent==motif]
            if not eligible:continue
            reachable.add((tech,motif))
            government=next((i for i in eligible if i not in seen),eligible[0])
            result.append((tech,government))
            seen.add(government)
    for government,(_,lo,_,_) in enumerate(GOVERNMENTS):
        if government not in seen:result.append((lo,government))
    assert {g for _,g in result}==set(range(17))
    assert {(t,GOVERNMENTS[g][3]) for t,g in result}==reachable
    return result


def expected_plaques(tech):
    if tech==0:filename,prefix="frontier_port_tiles.h","frontier_"
    elif tech==7:filename,prefix="hub_landscape_tiles.h","terminal_"
    else:filename,prefix=f"port_{tech}_tiles.h",f"port_{tech}_"
    header=(Path(__file__).resolve().parents[1]/"src"/filename).read_text()
    match=re.search(r"(?:static )?const uint8_t "+prefix+r"plaques\[.*?\]=\{(.*?)\};",header,re.S)
    assert match,(tech,filename)
    data=bytes(map(int,re.findall(r"\d+",match.group(1))))
    assert len(data)==80 and len({data[i:i+16] for i in range(0,80,16)})==5
    return data


def check_plaque(p,tech,motif):
    # The exact visible tile is excluded from dock_art's generic pattern
    # check because it is dynamic, so verify both ownership and its bytes.
    off=0x9800+10*32+19
    assert p.memory[0,off]==255
    assert p.memory[1,off]==terminal_data(tech=tech)[1][7*20+19]
    addr=glyph_address(p,255)
    assert bytes(p.memory[1,addr:addr+16])==expected_plaques(tech)[16*motif:16*(motif+1)],(tech,motif,"wrong government plaque")


def governments(rom,planner,path,out):
    from emulator_port_test import assert_port_instruments
    results=[]
    reviewed=set()
    report_reviewed=set()
    for tech,government in government_samples():
        name,_,_,motif=GOVERNMENTS[government]
        local=fixture(rom,planner,path,f"dock-politics-{tech}-{government:02}")
        p=boot(local)
        try:
            press(p,"a",settle=120)
            before=cartridge(p)
            assert terminal_scene_data(p)==terminal_data(tech=tech)
            check_plaque(p,tech,motif)
            first=complete_map(p)
            art=dock_art(p,7)
            # Exercise the retained-scene path, including the real public
            # report, rather than merely verifying the boot-time upload.
            press(p,"select",settle=60)
            rows=screen_lines(p)
            assert rows[2]==name and rows[6].startswith(f"Tech {tech}:"),rows
            assert_port_instruments(p,name)
            if government not in report_reviewed:
                p.screen.image.save(out/f"port-report-government-{government:02}.png")
                report_reviewed.add(government)
            returned=measure(p,"b",first,12)
            check_plaque(p,tech,motif)
            assert dock_art(p,7)==art
            # One per motif also exercises a full return from a distinct
            # screen and cold restoration. Keep capture/CI growth bounded.
            if motif not in reviewed:
                p.tick(1,render=True)
                p.screen.image.save(out/f"government-motif-{motif}-tech-{tech}.png")
                press(p,"left",settle=60)
                rows=screen_lines(p)
                assert market_ready(rows),rows
                press(p,"b",settle=60)
                assert dock_art(p,7)==art
                check_plaque(p,tech,motif)
                assert cartridge(p)==before
                p.stop(save=False);p=boot(local)
                measure(p,"a",first,12)
                check_plaque(p,tech,motif)
                assert dock_art(p,7)==art
                reviewed.add(motif)
            assert cartridge(p)==before,"Read-only government review changed SRAM"
            results.append({"tech":tech,"government":name,"motif":motif,
                            "report_return_frames":returned})
        finally:p.stop(save=False)
    assert reviewed==set(range(5)) and report_reviewed==set(range(17))
    print(f"PASS: {len(results)} legal port/government samples, all 17 governments and every reachable tier/motif; exact plaque on return",flush=True)
    return results


def damage(rom,planner,path,out):
    local=fixture(rom,planner,path,"dock-frontier-damage")
    p=boot(local)
    try:
        press(p,"a",settle=1200)
        before=cartridge(p)
        assert terminal_scene_data(p)==terminal_data(True)
        art=dock_art(p,7)
        check_native_berth(p,1,3)
        check_fire(p,3)
        check_native_berth(p,1,3)
        assert dock_art(p,7)==art and cartridge(p)==before
        p.tick(1,render=True)
        p.screen.image.save(out/"tech-0-critical.png")
        press(p,"select")
        assert not p.memory[0xff40]&2 and not any(s[0] for s in dock_fire_state(p))
        press(p,"b")
        check_fire(p,3)
        assert dock_art(p,7)==art and cartridge(p)==before
        open_hub_option(p,"SERVICE SHIP")
        assert not p.memory[0xff40]&2
        assert screen_lines(p)[6]=="Hull: 25/100",screen_lines(p)
        press(p,"a")
        assert screen_lines(p)[6]=="Hull: 100/100",screen_lines(p)
        press(p,"b")
        check_native_berth(p,1)
        check_fire(p,0)
        p.tick(1,render=True)
        p.screen.image.save(out/"tech-0-repaired.png")
    finally:p.stop(save=False)


def main(rom,planner,out):
    out.mkdir(parents=True,exist_ok=True)
    Path("build/smoke").mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory(prefix="frontier-port-") as d:
        path=Path(d)
        for tech in range(8):
            activity(rom,planner,path,tech,out)
            activity(rom,planner,path,tech,out,reduced=True)
        if "--activity-only" in sys.argv:return
        results={str(tech):native_port(rom,planner,path,tech,out) for tech in range(8)}
        damage(rom,planner,path,out)
        government_results=governments(rom,planner,path,out)
    from PIL import Image
    atlas=Image.new("RGB",(4*160,2*144))
    for tech in range(8):
        with Image.open(out/f"tech-{tech}.png") as im:atlas.paste(im.convert("RGB"),((tech%4)*160,(tech//4)*144))
    atlas.save(out/"all-eight-native.png")
    atlas.resize((atlas.width*3,atlas.height*3),Image.Resampling.NEAREST).save(out/"all-eight-3x.png")
    for file in Path("build/smoke").glob("dock-fire-3*"):
        shutil.copyfile(file,out/file.name)
    manifest={"rom_sha256":hashlib.sha256(rom.read_bytes()).hexdigest(),
              "timing":results,"art":"exact native tile/attribute checks",
              "damage":"critical fire and actual repair","saved_state":"read-only browsing unchanged",
              "government_samples":government_results}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    print("PASS: all eight native technology ports, identical control/latency gates, actual hull fire/repair",manifest)


if __name__=="__main__":
    main(*(Path(x) for x in sys.argv[1:4]))
