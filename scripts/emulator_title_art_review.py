#!/usr/bin/env python3
"""Title artwork is presentation only: actual native maps, motion and controls."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, json, re, shutil, subprocess, sys
from PIL import Image
from emulator_defeat_test import boot, press, screen_lines, glyph_address, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from emulator_startup_parity import run_matched_title
from emulator_latency_test import FPS

ROOT=Path(__file__).resolve().parents[1]
def arrays(path):
    s=path.read_text()
    def get(n):
        m=re.search(r"static const uint8_t "+n+r"\[\d+\] = \{(.*?)\};",s,re.S)
        return bytes(int(v,16) for v in re.findall(r"0x[0-9a-f]+",m.group(1)))
    return get("title_patterns"),get("title_tiles"),get("title_attrs")

def verify_art(p,expected):
    patterns,tiles,attrs=expected
    for row in range(12):
        addr=0x9800+32*row
        assert bytes(p.memory[0,addr:addr+20])==tiles[20*row:20*(row+1)]
        assert bytes(p.memory[1,addr:addr+20])==attrs[20*row:20*(row+1)]
    for tile in set(tiles):
        addr=glyph_address(p,tile)
        assert bytes(p.memory[1,addr:addr+16])==patterns[tile*16:(tile+1)*16]
    assert not p.memory[0xff4d]&0x80

def capture(rom,planner,out,label,expected):
    with TemporaryDirectory(prefix="title-review-") as d:
        local=Path(d)/"title.gbc"
        shutil.copyfile(rom,local)
        p=boot(local)
        try:
            verify_art(p,expected)
            assert "START: NEW GAME" in screen_lines(p)
            initial=cartridge(p)
            rows=screen_lines(p)[12:]
            frames=[]
            for i in range(8):
                p.tick(16,render=True)
                verify_art(p,expected)
                assert screen_lines(p)[12:]==rows
                frames.append(p.screen.image.convert("RGB"))
            assert len({im.tobytes() for im in frames})>2,"Title shuttle no longer animates"
            frames[0].save(out/(label+"-native.png"))
            frames[0].resize((480,432),Image.Resampling.NEAREST).save(out/(label+"-3x.png"))
            frames[0].save(out/(label+"-motion.gif"),save_all=True,append_images=frames[1:],duration=268,loop=0)
            press(p,"select");assert "AUTO NAME" in screen_lines(p),screen_lines(p)
            press(p,"b");verify_art(p,expected);assert screen_lines(p)[12:]==rows
            press(p,"up");assert any("SLOT" in row for row in screen_lines(p)),screen_lines(p)
            press(p,"b");verify_art(p,expected)
            press(p,"down");assert any("RANK" in row.upper() or "HIGH SCORE" in row.upper() for row in screen_lines(p)),screen_lines(p)
            press(p,"b");verify_art(p,expected)
            assert cartridge(p)==initial,"Read-only title controls changed career SRAM"
            # Existing settings route, not a test-only memory mutation.
            press(p,"right");assert "FLIGHT CONTROLS" in screen_lines(p)
            press(p,"a");assert "Reduced motion: ON" in screen_lines(p)
            press(p,"b");verify_art(p,expected)
            p.tick(1,render=True)
            still=p.screen.image.convert("RGB")
            p.tick(128,render=True)
            assert p.screen.image.convert("RGB").tobytes()==still.tobytes(),"Reduced-motion title animates"
            still.save(out/(label+"-reduced-motion.png"))
            changed=cartridge(p)
            assert changed[:8190]==initial[:8190] and changed[8191:]==initial[8191:], "Motion setting changed career or selector"
        finally:p.stop(save=False)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([str(planner.resolve()),"--dock-tech-7"]))
        p=boot(local)
        try:
            verify_art(p,expected)
            assert "A: CONTINUE" in screen_lines(p)
            initial=cartridge(p)
            press(p,"a",settle=100)
            assert screen_lines(p)[17] in HUB_FOOTERS
            assert cartridge(p)==initial
        finally:p.stop(save=False)

def main(before,after,planner,out):
    out.mkdir(parents=True,exist_ok=True)
    capture(before,planner,out,"before",arrays(ROOT/"src/cinematic_tiles.h"))
    capture(after,planner,out,"after",arrays(ROOT/"src/title_art_tiles.h"))
    with Image.open(out/"before-native.png") as before_img, Image.open(out/"after-native.png") as after_img:
        comparison=Image.new("RGB",(320,144))
        comparison.paste(before_img.convert("RGB"),(0,0))
        comparison.paste(after_img.convert("RGB"),(160,0))
        comparison.resize((960,432),Image.Resampling.NEAREST).save(out/"comparison-3x.png")
    starts=[]
    for delay in (0,17,59,103):
        af,aa,at=run_matched_title(after,delay)
        bf,ba,bt=run_matched_title(before,delay)
        assert at==bt and aa==ba,(delay,at,bt)
        assert af/FPS<2.0,(delay,af)
        starts.append(af)
    manifest={"rom_sha256":{k:hashlib.sha256(v.read_bytes()).hexdigest() for k,v in (("before",before),("after",after))},"startup_frames":starts,"art":"exact native map, attributes and glyphs; actual animation","save":"matched title loop samples, exact fresh-career bytes and read-only continuation"}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    print("PASS: exact title art, motion, menu transitions, save parity and startup",manifest)

if __name__=="__main__":
    main(*(Path(v).resolve() for v in sys.argv[1:5]))
