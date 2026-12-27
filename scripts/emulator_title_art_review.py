#!/usr/bin/env python3
"""Title artwork is presentation only: actual native maps, motion and controls."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, json, re, shutil, subprocess, sys
from PIL import Image
from emulator_clock_policy import assert_speed
from emulator_defeat_test import (boot, press, screen_lines, glyph_address, HUB_FOOTERS,
                                 splash_slot, font_preview_data, preview_font_active)
from emulator_interrupted_save import cartridge
from emulator_startup_parity import run_matched_title
from emulator_latency_test import FPS

ROOT=Path(__file__).resolve().parents[1]
def arrays(path,preview):
    s=path.read_text()
    def get(n):
        m=re.search(r"static const uint8_t "+n+r"\[\d+\] = \{(.*?)\};",s,re.S)
        return bytes(int(v,16) for v in re.findall(r"0x[0-9a-f]+",m.group(1)))
    first=int(re.search(r"#define ST_TITLE_MOON_FIRST (\d+)u",s).group(1)) if preview else 0
    count=int(re.search(r"#define ST_TITLE_MOON_COUNT (\d+)u",s).group(1)) if preview else 0
    moon=get("title_moon_patterns") if preview else b""
    lamps=set(get("title_lamp_cols")) if preview else set()
    return (get("title_patterns"),get("title_tiles"),get("title_attrs"),get("title_prompt_tiles") if preview else b"",get("title_prompt_attrs") if preview else b"",first,count,moon,lamps)

def verify_art(p,expected,prompt=0,animated=True,slot=None,legacy_cue=False,slot_keys=False):
    patterns,tiles,attrs,pt,pa,first,count,moon,lamps=expected
    if pt:
        tiles=tiles[:320]+pt[20*prompt:20*(prompt+1)]+tiles[340:]
        attrs=attrs[:320]+pa[20*prompt:20*(prompt+1)]+attrs[340:]
    art_tiles=tiles
    if pt:
        actual_slot=splash_slot(p)
        if legacy_cue:assert actual_slot is None,"Baseline unexpectedly has a slot cue"
        elif slot is not None:assert actual_slot==slot,("slot cue",actual_slot,slot)
        if actual_slot is not None:
            cue=bytes(ord(c)-32 for c in f"SLOT {actual_slot+1}")
            tiles=tiles[:7]+cue+tiles[13:]
            attrs=attrs[:7]+bytes([1])*6+attrs[13:]
            if slot_keys:
                hint=bytes(ord(c)-32 for c in "UP/DN")
                tiles=tiles[:14]+hint+tiles[19:]
                attrs=attrs[:14]+bytes([1])*5+attrs[19:]
                cue+=hint
            if slot is not None:assert preview_font_active(p),"Slot cue lost the canonical thin font"
            if preview_font_active(p):
                body,_=font_preview_data()
                for tile in set(cue):
                    addr=glyph_address(p,tile)
                    assert bytes(p.memory[0,addr:addr+16])==body[16*tile:16*(tile+1)],("cue glyph",tile)
    columns=set()
    lamp_dim=set()
    prompt_glints={16:set(),17:set()}
    for row in range(len(tiles)//20):
        addr=0x9800+32*row
        assert bytes(p.memory[0,addr:addr+20])==tiles[20*row:20*(row+1)],("map",row)
        actual=bytes(p.memory[1,addr:addr+20])
        base=attrs[20*row:20*(row+1)]
        for col,(a,b) in enumerate(zip(actual,base)):
            if a!=b:
                if pt and animated and row==15 and col in lamps:
                    assert a==((b&0xf8)|7),("lamp",row,col,a,b)
                    lamp_dim.add(col)
                    continue
                assert pt and animated and (1<=row<6 or row in (16,17)) and a==((b&0xf8)|6),("attrs",row,col,a,b)
                columns.add(col)
                if row in prompt_glints:prompt_glints[row].add(col)
    assert len(columns)<=2 and (len(columns)<2 or max(columns)-min(columns)==1),columns
    if pt:assert prompt_glints[16]==prompt_glints[17]==columns, (columns,prompt_glints)
    # The dynamic region must always match a generated moon phase;
    # every other pattern is immutable, including prompts and scenery.
    phase=0
    if count:
        actual=b"".join(bytes(p.memory[1,glyph_address(p,t):glyph_address(p,t)+16]) for t in range(first,first+count))
        stride=count*16
        matches=[i for i in range(len(moon)//stride) if actual==moon[i*stride:(i+1)*stride]]
        assert matches, "moon surface differs from generated frames"
        if not animated:assert 0 in matches
        phase=matches[0]
    for tile in set(art_tiles):
        if first<=tile<first+count:continue
        addr=glyph_address(p,tile)
        assert bytes(p.memory[1,addr:addr+16])==patterns[tile*16:(tile+1)*16]
    assert_speed(p)
    return columns,phase,lamp_dim

def motion_frames(p,expected,preview=True,prompt=0,slot=None,legacy_cue=False,slot_keys=False):
    """Share the existing complete artwork/motion gate with family titles."""
    rows=screen_lines(p)[12:]
    frames=[];glints=set();phases=set();lamp_states=set();flames=set();positions=[]
    trail=set()
    for _ in range(160 if preview else 64):
        p.tick(4,render=True)
        cols,phase,dim=verify_art(p,expected,prompt,slot=slot,legacy_cue=legacy_cue,slot_keys=slot_keys)
        glints.update(cols);phases.add(phase);lamp_states.add(frozenset(dim))
        if not preview:assert screen_lines(p)[12:]==rows
        if p.memory[0xfe00+14*4]:trail.add(p.memory[0xfe01+14*4])
        flames.add((p.memory[0xfe00+12*4],p.memory[0xfe00+12*4+2]))
        positions.append(p.memory[0xfe01]);frames.append(p.screen.image.convert("RGB"))
    assert len({im.tobytes() for im in frames})>2,"Title shuttle no longer animates"
    if preview:
        assert len(trail)>=8 and min(trail)>=12 and max(trail)<=52,("missing sky trail",trail)
        assert len(glints)==20,("logo sweep did not cover width",glints)
        assert len(phases)>=12,("moon did not rotate",phases)
        assert len(lamp_states)>=5 and len(set().union(*lamp_states))==len(expected[-1]),("missing independent lamp flicker",lamp_states)
        assert len({tile for y,tile in flames if y})>=2 and any(y==0 for y,tile in flames),("missing engine sputter",flames)
        visible=[x for x in positions if 8<=x<168]
        assert len(visible)>30 and any(x>=168 or x<8 for x in positions)
        assert all(b>=a or (a>=164 and b<=10) for a,b in zip(visible,visible[1:])),positions
    return frames,{"glint_columns":sorted(glints),"moon_phases":sorted(phases),
                   "lamp_states":len(lamp_states),"shuttle_frames":len(frames)}

def capture(rom,planner,out,label,expected,preview):
    with TemporaryDirectory(prefix="title-review-") as d:
        local=Path(d)/"title.gbc"
        shutil.copyfile(rom,local)
        p=boot(local)
        try:
            verify_art(p,expected)
            if not preview:assert "START: NEW GAME" in screen_lines(p)
            initial=cartridge(p)
            frames,_=motion_frames(p,expected,preview)
            frames[0].save(out/(label+"-native.png"))
            frames[0].resize((480,432),Image.Resampling.NEAREST).save(out/(label+"-3x.png"))
            frames[0].save(out/(label+"-motion.gif"),save_all=True,append_images=frames[1:],duration=67,loop=0)
            if preview:
                press(p,"select");assert "CAREER MENU" in screen_lines(p)
                p.screen.image.convert("RGB").save(out/"career-menu.png")
            press(p,"select");assert "AUTO NAME" in screen_lines(p)
            press(p,"b")
            if preview:assert "CAREER MENU" in screen_lines(p)
            else:verify_art(p,expected)
            press(p,"up");assert "SELECT CAREER SLOT" in screen_lines(p)
            press(p,"b")
            press(p,"down");assert "CAREER RANKINGS" in screen_lines(p)
            press(p,"b")
            assert cartridge(p)==initial,"Read-only title controls changed career SRAM"
            # Existing settings route, not a test-only memory mutation.
            press(p,"right");assert "FLIGHT CONTROLS" in screen_lines(p)
            press(p,"a");assert "Reduced motion: ON" in screen_lines(p)
            press(p,"b")
            if preview:
                assert "CAREER MENU" in screen_lines(p)
                press(p,"left")
            verify_art(p,expected,animated=False)
            p.tick(1,render=True)
            still=p.screen.image.convert("RGB")
            p.tick(128,render=True)
            verify_art(p,expected,animated=False)
            assert p.screen.image.convert("RGB").tobytes()==still.tobytes(),"Reduced-motion title animates"
            still.save(out/(label+"-reduced-motion.png"))
            changed=cartridge(p)
            assert changed[:8190]==initial[:8190] and changed[8191:]==initial[8191:], "Motion setting changed career or selector"
        finally:p.stop(save=False)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([str(planner.resolve()),"--dock-tech-7"]))
        p=boot(local)
        try:
            verify_art(p,expected,1)
            if not preview:assert "A: CONTINUE" in screen_lines(p)
            p.screen.image.convert("RGB").save(out/(label+"-saved.png"))
            initial=cartridge(p)
            if preview:
                press(p,"select");press(p,"start")
                assert "START A NEW CAREER" in screen_lines(p)
                press(p,"b");assert "CAREER MENU" in screen_lines(p)
                assert cartridge(p)==initial
                press(p,"left");verify_art(p,expected,1)
            press(p,"start" if preview else "a",settle=100)
            assert screen_lines(p)[17] in HUB_FOOTERS
            assert cartridge(p)==initial
        finally:p.stop(save=False)

def main(before,after,planner,out):
    out.mkdir(parents=True,exist_ok=True)
    a=arrays(ROOT/"src/cinematic_tiles.h",False)
    b=arrays(ROOT/"src/title_art_tiles.h",True)
    capture(before,planner,out,"before",a,False)
    capture(after,planner,out,"after",b,True)
    with Image.open(out/"before-native.png") as before_img, Image.open(out/"after-native.png") as after_img:
        comparison=Image.new("RGB",(320,144))
        comparison.paste(before_img.convert("RGB"),(0,0))
        comparison.paste(after_img.convert("RGB"),(160,0))
        comparison.resize((960,432),Image.Resampling.NEAREST).save(out/"comparison-3x.png")
    starts=[]
    for delay in (0,17,59,103):
        af,aa,at=run_matched_title(after,delay,lambda p:verify_art(p,b))
        bf,ba,bt=run_matched_title(before,delay)
        assert at==bt and aa==ba,(delay,at,bt)
        assert af/FPS<2.0,(delay,af)
        starts.append(af)
    manifest={"rom_sha256":{k:hashlib.sha256(v.read_bytes()).hexdigest() for k,v in (("before",before),("after",after))},"startup_frames":starts,"art":"exact full-screen map, attributes and canonical glyphs; actual animation and secondary menu","save":"matched title loop samples, exact fresh-career bytes and read-only continuation"}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    print("PASS: exact title art, motion, menu transitions, save parity and startup",manifest)

def default_font(rom,out):
    """Cold-boot title art before the diagnostic console has ever loaded."""
    out.mkdir(parents=True,exist_ok=True)
    expected=arrays(ROOT/"src/title_art_tiles.h",True)
    with TemporaryDirectory(prefix="title-default-font-") as tmp:
        local=Path(tmp)/"title.gbc";shutil.copyfile(rom,local)
        p=boot(local)
        try:
            assert not preview_font_active(p),"Diagnostic unexpectedly uses the preview font"
            assert splash_slot(p)==0,"Default-font title lost its selected-slot cue"
            verify_art(p,expected)
            initial=cartridge(p)
            frames,motion=motion_frames(p,expected)
            assert splash_slot(p)==0 and cartridge(p)==initial
            image_path=out/"default-font-native.png"
            frames[0].save(image_path)
            frames[0].save(out/"default-font-motion.gif",save_all=True,append_images=frames[1:],duration=67,loop=0)
        finally:p.stop(save=False)
    manifest={"rom_sha256":hashlib.sha256(rom.read_bytes()).hexdigest(),"font":"default",
              "motion":motion,"capture_sha256":hashlib.sha256(image_path.read_bytes()).hexdigest(),"result":"pass"}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    print("PASS: cold default-font title cue, exact artwork, full animation and unchanged SRAM",manifest)

if __name__=="__main__":
    if len(sys.argv)==4 and sys.argv[1]=="--default-font":
        default_font(*(Path(v).resolve() for v in sys.argv[2:4]))
    else:main(*(Path(v).resolve() for v in sys.argv[1:5]))
