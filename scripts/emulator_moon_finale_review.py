#!/usr/bin/env python3
"""Native one-shot Utopia landing: input, art, committed state, accessibility."""
from pathlib import Path
import os
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from PIL import Image
from emulator_campaign_test import fixture, open_event
from emulator_defeat_test import boot, press, screen_lines, story_tile_bytes
from emulator_interrupted_save import cartridge
from emulator_quest_offers_review import configure
from report_rom_banks import bank_budget

ROOT=Path(__file__).resolve().parents[1]
OUT=Path(os.environ.get("MOON_FINALE_OUT", ROOT/"build/moon-finale-review")).resolve()

def assets():
    header=(ROOT/"src/moon_finale_tiles.h").read_text()
    result={}
    for name,n,body in re.findall(r"const uint8_t (moon_\w+)\[(\d+)u\]=\{([^}]+)\}",header):
        result[name]=bytes(map(int,re.findall(r"\d+",body)))
        assert len(result[name])==int(n) and len(result[name])%16==0
    assert len(result)==7,result.keys()
    return result

ASSETS=assets()

def verify_bank(rom_path):
    data=rom_path.read_bytes()
    budget=bank_budget(rom_path.with_suffix(".map").read_text(),len(data)//16384)[59]
    bank=data[59*16384:59*16384+budget["code_bytes"]]
    # All graphics are emitted as one data-only object. Verify actual
    # bank-local addresses and contents, not just source-size arithmetic.
    offset=0
    for name,payload in ASSETS.items():
        assert bank[offset:offset+len(payload)]==payload,(name,offset)
        assert offset%16==0
        offset+=len(payload)
    assert offset<=budget["code_bytes"]<=16384
    print(f"PASS: bank 59 contains {offset} aligned art bytes, {budget['code_bytes']} linked bytes",flush=True)

def wait_for(p,condition,limit,description):
    for elapsed in range(1,limit+1):
        p.tick(1,render=False)
        if condition(p):
            p.tick(1,render=True)
            return elapsed
    raise AssertionError((description,screen_lines(p)))

def scene_ready(p):
    return screen_lines(p)[17]=="A/B/START: SKIP" and bool(p.memory[0xff40]&2)

def result_ready(p):
    rows=screen_lines(p)
    return rows[8]=="MOON CLAIMED" and rows[17]=="A: Rankings B: Title"

def check_background(p,prefix,rows):
    n=32*rows
    for bank, suffix in ((0,"map"),(1,"attrs")):
        expected=ASSETS[prefix+"_"+suffix]
        actual=bytes(p.memory[bank,0x9800:0x9800+n])
        assert len(expected)==n,(prefix,suffix,len(expected),n)
        if actual!=expected:
            mismatches=[(0x9800+i,i//32,i%32,e,a)
                        for i,(e,a) in enumerate(zip(expected,actual)) if e!=a]
            stem=OUT/(prefix+"-"+suffix)
            stem.with_suffix(".actual.bin").write_bytes(actual)
            stem.with_suffix(".expected.bin").write_bytes(expected)
            p.screen.image.save(OUT/(prefix+"-mismatch.png"))
            raise AssertionError((prefix,suffix,"address,row,column,expected,actual",
                                  len(mismatches),mismatches[:32],
                                  "LCDC",p.memory[0xff40],"VBK",p.memory[0xff4f],
                                  "HDMA5",p.memory[0xff55]))
    tiles=ASSETS[prefix+"_tiles"]
    assert story_tile_bytes(p,1,0,len(tiles)//16)==tiles
    assert len(p.screen.image.convert("RGB").crop((0,0,160,8*rows)).getcolors())>=5

def sprite_origin(p):
    return tuple(p.memory[0xfe00:0xfe02])

def check_intro(p):
    assert scene_ready(p),screen_lines(p)
    assert screen_lines(p)[14:18]==["UTOPIA","A new home awaits.","","A/B/START: SKIP"]
    check_background(p,"moon_finale",18)
    sprite=ASSETS["moon_lander_tiles"]
    assert bytes(p.memory[1,0x8000+224*16:0x8000+224*16+len(sprite)])==sprite
    assert not p.memory[0xff40]&4,"Unexpected 8x16 sprite mode"
    for i in range(10):
        y,x,t,at=p.memory[0xfe00+4*i:0xfe04+4*i]
        assert t==224+i and at&15==15,(i,y,x,t,at)
    for i in range(10,40):
        assert not p.memory[0xfe00+4*i],i

def prepare(rom,planner,temp,reduced):
    target=fixture(rom,planner,temp,"moon-claim")
    if reduced:
        path=target.with_suffix(".gbc.ram")
        data=bytearray(path.read_bytes())
        # Cartridge-wide settings codeword: sound, music, reduced motion.
        data[8190]=0x87
        path.write_bytes(data)
    return target

def verify_result(p,before,expected,new):
    assert result_ready(p),screen_lines(p)
    assert not p.memory[0xff40]&2,"Finale leaked sprites into the result"
    if new:check_background(p,"moon_summary",8)
    snapshot=cartridge(p)
    assert snapshot[:8192]==expected,"Finale changed host-generated committed outcome"
    assert snapshot[8192:]==before[8192:],"Other careers changed"
    return snapshot,screen_lines(p)[8:],p.screen.image.convert("RGB").copy()

def play(rom,planner,new,reduced=False,skip=None,cold=False,hold=False,capture=False):
    with TemporaryDirectory(prefix="moon-finale-") as temp:
        target=prepare(rom,planner,temp,reduced)
        p=boot(target)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            expected=subprocess.check_output([str(planner),"--quest-expected-save"],input=before[:8192])
            assert len(expected)==8192
            open_event(p,"YOUR MOON")
            pixels=p.screen.image.tobytes()
            press(p,"b");assert cartridge(p)==before
            press(p,"a");assert p.screen.image.tobytes()==pixels
            p.button_press("a");p.tick(2)
            if not hold:p.button_release("a")
            if new and not reduced:
                frames=wait_for(p,scene_ready,600,"committed finale start")
                check_intro(p)
                committed=cartridge(p)
                assert committed[:8192]==expected and committed[8192:]==before[8192:]
                origin=sprite_origin(p)
                first=p.screen.image.convert("RGB").copy()
                if capture:first.save(OUT/"descent-start.png")
                if cold:
                    p.stop();p=boot(target);press(p,"a",settle=1200)
                    assert result_ready(p),"Cold resume replayed the finale"
                elif skip:
                    p.tick(12,render=True)
                    assert sprite_origin(p)!=origin
                    p.button_press(skip)
                    latency=wait_for(p,result_ready,30,"skip to full summary")
                    p.button_release(skip);p.tick(2,render=True)
                    print(f"Skip {skip}: complete result in {latency} frames",flush=True)
                else:
                    animation=[first]
                    motion=[]
                    # Sample the genuine ROM over time. No reconstructed frames.
                    for i in range(35):
                        p.tick(4,render=True)
                        if not scene_ready(p):break
                        assert cartridge(p)==committed
                        motion.append(sprite_origin(p))
                        animation.append(p.screen.image.convert("RGB").copy())
                        if capture and i in (10,24,31):
                            animation[-1].save(OUT/f"descent-{i:02d}.png")
                    assert len(set(motion))>=18,motion
                    assert motion[-1][0]>origin[0] and motion[-1][1]<origin[1],motion
                    wait_for(p,result_ready,40,"automatic final result")
                    if capture:
                        animation.append(p.screen.image.convert("RGB").copy())
                        animation=[im.resize((320,288),Image.Resampling.NEAREST) for im in animation]
                        animation[0].save(OUT/"moon-finale.gif",save_all=True,append_images=animation[1:],
                                          duration=[67]*(len(animation)-1)+[1400],loop=0)
                if hold:
                    # The original acceptance edge must not skip or enter rankings.
                    assert result_ready(p)
                    p.button_release("a");p.tick(2)
                assert cartridge(p)==committed,"Animation, skip or resume rewrote SRAM"
                print(f"Committed animation published {frames} frames after accept",flush=True)
            else:
                # Reduced motion must not publish the animation footer or
                # enable its sprites even for one sampled frame.
                for _ in range(600):
                    assert not scene_ready(p),"Unexpected animation in static path"
                    if result_ready(p):break
                    p.tick(1,render=False)
                else:raise AssertionError(screen_lines(p))
                p.tick(1,render=True)
            snapshot,rows,img=verify_result(p,before,expected,new)
            progress=subprocess.check_output([str(planner),"--profile-progress"],input=snapshot[:8192]).splitlines()
            assert tuple(map(int,progress[0].split()))[0]==1,progress
            assert tuple(map(int,progress[0].split()))[3:5]==(1,1),progress
            press(p,"a")
            rankings=screen_lines(p)
            assert "1. MOON VICTORY" in rankings
            assert next(x for x in rows if x.startswith("Score: ")) in rankings
            assert cartridge(p)==snapshot
            p.stop();p=boot(target);press(p,"a",settle=1200)
            assert screen_lines(p)[8:]==rows
            assert p.screen.image.convert("RGB").tobytes()==img.tobytes()
            press(p,"a")
            assert screen_lines(p)==rankings and cartridge(p)==snapshot
            return snapshot,rows,img
        finally:p.stop(save=False)

def other_result(rom,planner,kind):
    with TemporaryDirectory(prefix="other-ending-") as temp:
        target=Path(temp)/"result.gbc"
        shutil.copyfile(rom,target)
        raw=subprocess.check_output([str(planner),"--ending-"+kind])
        target.with_suffix(".gbc.ram").write_bytes(raw)
        p=boot(target)
        try:
            press(p,"a",settle=1200)
            rows=screen_lines(p)
            assert ("CAREER COMPLETE" if kind=="retired" else "SHIP DESTROYED") in rows,rows
            assert cartridge(p)==raw
            return p.screen.image.convert("RGB").tobytes()
        finally:p.stop(save=False)

def main(old,new,planner):
    old,new,planner=map(lambda v:Path(v).resolve(),(old,new,planner))
    configure(10,True)
    OUT.mkdir(parents=True,exist_ok=True)
    (ROOT/"build/smoke").mkdir(parents=True,exist_ok=True)
    verify_bank(new)
    baseline=play(old,planner,False)
    baseline[2].save(OUT/"old-moon-result.png")
    candidate=play(new,planner,True,capture=True)
    candidate[2].save(OUT/"new-moon-result.png")
    assert baseline[:2]==candidate[:2]
    for key in ("a","b","start"):
        assert play(new,planner,True,skip=key)[:2]==candidate[:2]
    assert play(new,planner,True,cold=True)[:2]==candidate[:2]
    assert play(new,planner,True,hold=True)[:2]==candidate[:2]
    reduced=play(new,planner,True,reduced=True)
    assert reduced[1]==candidate[1] and reduced[2].tobytes()==candidate[2].tobytes()
    assert reduced[0][:8190]==candidate[0][:8190] and reduced[0][8191:]==candidate[0][8191:]
    for kind in ("retired","defeated"):
        assert other_result(old,planner,kind)==other_result(new,planner,kind)
    with TemporaryDirectory() as tmp:
        subprocess.run([sys.executable,ROOT/"scripts/emulator_campaign_test.py",new,planner],cwd=tmp,check=True)
    print("PASS: native moon descent, three skip buttons, held acceptance, cold mid-scene resume, reduced motion, exact committed outcome, retirement/defeat parity and complete campaign replay",flush=True)

if __name__=="__main__":
    main(*sys.argv[1:])
