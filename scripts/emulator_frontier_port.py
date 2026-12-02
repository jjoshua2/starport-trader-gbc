#!/usr/bin/env python3
"""Native T0–T7 port preview, actual damage/repair and latency."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, json, shutil, subprocess, sys
from emulator_defeat_test import (boot, press, screen_lines, open_hub_option,
                                  terminal_data, terminal_scene_data, terminal_hud,
                                  preview_font_active, font_preview_data,
                                  glyph_address, EMPHASIS_BASE)
from emulator_service_test import (complete_map, dock_art, check_native_berth,
                                   check_ui_font, ui_font_bytes, check_fire,
                                   dock_fire_state)
from emulator_interrupted_save import cartridge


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
        if complete_map(p)==expected and not p.memory[0xff4d]&0x80:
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
        assert "> GALAXY MAP" in screen_lines(p)
        press(p,"up")
        assert complete_map(p)==first
        cursor=measure(p,"down",second,4)
        press(p,"up")
        assert complete_map(p)==first
        for label in ("MARKET","GALAXY MAP","SHIPYARD","SERVICE SHIP","BANK","CAREER"):
            open_hub_option(p,label)
            check_ui_font(p,font)
            press(p,"b")
            assert dock_art(p,7)==art
            check_native_berth(p,1)
            check_heading(p)
        press(p,"down")
        assert complete_map(p)==first
        press(p,"left");assert screen_lines(p)[17]=="B: Back"
        press(p,"b")
        press(p,"right");assert screen_lines(p)[2]=="GALAXY MAP SEL:VIEW"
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
        results={str(tech):native_port(rom,planner,path,tech,out) for tech in range(8)}
        damage(rom,planner,path,out)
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
              "damage":"critical fire and actual repair","saved_state":"read-only browsing unchanged"}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    print("PASS: all eight native technology ports, identical control/latency gates, actual hull fire/repair",manifest)


if __name__=="__main__":
    main(*(Path(x) for x in sys.argv[1:4]))
