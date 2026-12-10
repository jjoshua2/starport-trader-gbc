#!/usr/bin/env python3
"""Matched native destination-price screenshots and exact quote/marker parity."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import shutil
import subprocess
from PIL import Image
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, read_console_span
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import capture as frame_state

FIXTURES=("compact-stock","average-resource","market-unquoted-good","ui-layout-extremes")
NAMES=("Water","Furs","Food","Ore","Games","Blasters","Medicine","Machines","Crystals","Robots")
PALETTES=(2,3,3,3,2,4,5,4,6,4)

def fields(p,candidate,difference):
    r=screen_lines(p)
    assert r[2].startswith("AVG: "),r
    assert r[4]==("Vs local buy (est.)" if difference else "Average price (est.)"),r
    assert r[15]=="* Buy below average",r
    if candidate:
        assert r[0]=="TRADE ESTIMATES",r
        assert r[17]==("A: Prices B: Back" if difference else "A: Compare B: Back"),r
        assert r[16].startswith("Free bays: "),r
        free=int(r[16].split()[-1])
    else:
        assert r[16]=="A: PRICE / DIFF" and r[17].startswith("B: BACK  FREE:"),r
        free=int(r[17].split()[-1])
    data=[]
    for i,name in enumerate(NAMES):
        y=5+i
        row=r[y].strip()
        match=re.fullmatch(r"(\*?)"+re.escape(name)+r"\s+([+-]?\d+|---)",row)
        assert match,(name,r)
        marker,value=match.groups()
        if candidate:
            off=0x9800+32*y
            assert p.memory[0,off+1]==226+i
            assert bytes(p.memory[1,off:off+20])==bytes([0,PALETTES[i]])+bytes(18)
            assert read_console_span(p,y,14,6).strip()==value,(name,value,r)
            assert p.memory[0,off+19] in tuple(range(16,26))+(13,)
        data.append((bool(marker),value))
    return (r[1].removeprefix("From: "),r[2],r[3],free,tuple(data))

def capture(rom,planner,out,candidate):
    out.mkdir(parents=True,exist_ok=True)
    result={}
    for fixture in FIXTURES:
        with TemporaryDirectory() as tmp:
            local=Path(tmp)/"prices.gbc"
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([str(planner.resolve()),"--"+fixture]))
            p=boot(local)
            try:
                press(p,"a",settle=1200)
                saved=cartridge(p)
                open_hub_option(p,"MARKET")
                assert screen_lines(p)[2].startswith("BUY"),screen_lines(p)
                quotes=[]
                for i in range(10):
                    price=read_console_span(p,4+i,10,5).strip()
                    stock=read_console_span(p,4+i,15,5).strip()
                    quotes.append((int(price) if price.isdecimal() else 0,stock not in ("","0")))
                press(p,"b")
                open_hub_option(p,"GALAXY MAP")
                press(p,"a")
                warp=frame_state(p)
                press(p,"select")
                avg=fields(p,candidate,False)
                image=p.screen.image.convert("RGB")
                assert image.size==(160,144)
                image.save(out/(fixture+"-prices.png"))
                assert cartridge(p)==saved,"Read-only navigation changed save"
                press(p,"a")
                diff=fields(p,candidate,True)
                p.screen.image.save(out/(fixture+"-difference.png"))
                assert avg[:4]==diff[:4]
                for (marker,price),(other,value),(local_price,stock) in zip(avg[4],diff[4],quotes):
                    expected=int(price) if price!="---" else 0
                    assert marker==other==bool(expected>local_price and local_price and stock),(fixture,avg,diff,quotes)
                    delta=expected-local_price
                    want="---" if not expected or not local_price else f"{delta:+d}" if delta else "0"
                    assert value==want,(fixture,price,local_price,value,want)
                press(p,"left")
                assert fields(p,candidate,False)==avg
                assert p.screen.image.convert("RGB").tobytes()==image.tobytes()
                press(p,"right")
                assert fields(p,candidate,True)==diff
                press(p,"a")
                assert fields(p,candidate,False)==avg
                # Preference writes are intentional for toggles; read-only navigation is not.
                settled=cartridge(p)
                press(p,"b")
                assert frame_state(p)==warp
                press(p,"select")
                assert fields(p,candidate,False)==avg
                assert p.screen.image.convert("RGB").tobytes()==image.tobytes()
                press(p,"b")
                assert frame_state(p)==warp
                assert cartridge(p)==settled
                result[fixture]=(avg,diff)
            finally:p.stop(save=False)
    return result

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    for arg in ("baseline","candidate","planner","output"):parser.add_argument(arg,type=Path)
    a=parser.parse_args()
    old=capture(a.baseline,a.planner,a.output/"before",False)
    new=capture(a.candidate,a.planner,a.output/"after",True)
    names=[fixture+"-"+mode+".png" for fixture in FIXTURES for mode in ("prices","difference")]
    sheet=Image.new("RGB",(640,288*len(names)),(8,20,38))
    for i,name in enumerate(names):
        for x,side in enumerate(("before","after")):
            image=Image.open(a.output/side/name).convert("RGB").resize((320,288),Image.Resampling.NEAREST)
            sheet.paste(image,(x*320,i*288))
    sheet.save(a.output/"destination-before-left-after-right.png")
    assert old==new,(old,new)
    print("PASS: eight matched native destination-price views; exact prices, signed differences, marks, resources and free bays; full warp roundtrips")
