#!/usr/bin/env python3
"""Compare the approved full-color terminal with the legacy Buy/Sell layout.

Both ROMs use identical rules and fixtures. Measure complete *own-layout*
maps/pixels, not a partial label or a differently styled reference image.
"""
import argparse
import json
import re
import shutil
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from PIL import Image
from emulator_defeat_test import boot, open_hub_option, press, read_console_span, screen_lines
from emulator_interrupted_save import cartridge
from emulator_market_profit_review import NAMES, PALETTES, glyph, expect_name, hold
from emulator_menu_clear_latency import capture as frame_state, planes, pixels
from emulator_clock_policy import assert_speed

FIXTURES=("compact-stock","market-local-event","market-restrictions",
          "market-packet-large","market-profit-terminal")

def span(p,y,x,n):
    return read_console_span(p,y,x,n).strip()

def decode(p,fixture,selling,selected,new):
    rows=screen_lines(p)
    image=p.screen.image.convert("RGB")
    if new:
        assert span(p,1,13,7)=="PRICES",rows
        assert rows[3]==("GOODS   PRICE OWNED" if selling else "GOODS   PRICE STOCK"),rows
        used,cap=map(int,span(p,0,15,5).split("/"))
        credits=int(span(p,2,12,8))
        gauge=bytes(p.memory[0,0x9800+9:0x9800+14])
        fill=min(40,used*40//cap) if cap else 0
        assert gauge==bytes(213+max(0,min(8,fill-i*8)) for i in range(5)),gauge
        # Exact active tab patterns use the existing console glyphs.
        from emulator_defeat_test import font_preview_data
        font,_=font_preview_data()
        label=" SELL " if selling else " BUY "
        x=3 if selling else 0
        off=0x9800+2*32+x
        assert bytes(p.memory[0,off:off+len(label)])==bytes(range(236,236+len(label)))
        for j,ch in enumerate(label):
            at=(ord(ch)-32)*16
            assert glyph(p,236+j)==bytes(0 if k%2==0 else 255-v for k,v in enumerate(font[at:at+16]))
        assert span(p,2,0,3)=="BUY" if selling else span(p,2,5,4)=="SELL"
        assert rows[16]==("SEL:Dump Hold:Profit" if selling else "L/R Tabs SEL:Sell"),rows
        ready=rows[17]==("A: Sell B: Back" if selling else "A: Buy B: Back")
        assert ready or rows[17]=="B: Back",rows
        status="" if ready else rows[15]
    else:
        m=re.fullmatch(r"MARKET  HOLD (\d+)/(\d+)",rows[0])
        assert m,rows
        used,cap=map(int,m.groups())
        m=re.fullmatch(r"(BUY|SELL)  Cr:(\d+)",rows[2])
        assert m and m[1]==("SELL" if selling else "BUY"),rows
        credits=int(m[2])
        assert rows[17] in ("A: Quantity B: Back","B: Back"),rows
        ready=rows[17]=="A: Quantity B: Back" or rows[16]=="A: Quantity"
        if rows[17]=="A: Quantity B: Back":assert not rows[16],rows
        status="" if ready else rows[16]
    result=[];art=[]
    for i,name in enumerate(NAMES):
        y=4+i;off=0x9800+32*y
        icon=0 if new else 1
        assert p.memory[0,off+icon]==226+i
        assert p.memory[1,off+icon]==PALETTES[i]
        art.append((glyph(p,226+i),image.crop((icon*8,y*8,icon*8+8,y*8+8)).tobytes()))
        if new:
            expect_name(p,i,i==selected)
            price=span(p,y,9,5)
            count=int(span(p,y,15,5))
            marker=p.memory[0,off+14]
            assert marker in (0,ord("!")-32),(fixture,i,marker)
            event=marker!=0
            assert bytes(p.memory[1,off+9:off+15])==bytes([7 if event else 0])*6
            assert bytes(p.memory[1,off+1:off+9])==bytes(8)
        else:
            assert span(p,y,2,8)==name
            assert (p.memory[0,off]==ord(">")-32)==(i==selected)
            price=span(p,y,10,5)
            raw=span(p,y,16,4)
            # Legacy deliberately abbreviates the maximum stock fixture.
            # Verify the actual old pixels, then compare against its
            # known unabridged input rather than pretend it printed 65535.
            if raw.endswith("K"):
                assert fixture=="market-packet-large" and not selling and i==0 and raw=="65K"
                count=65535
            else:count=int(raw)
            event=bytes(p.memory[1,off+10:off+15])==bytes([7])*5
        assert price.isdecimal() or price in ("--","---"),(fixture,y,price)
        result.append((int(price) if price.isdecimal() else None,count,event))
    if fixture=="market-packet-large" and not selling:
        assert result[0][:2]==(65535,65535) and result[1][1]==9999 and credits==99999999
    return (used,cap,credits,ready,status,tuple(result)),tuple(art)

def measure(p,key,expected):
    p.button_press(key)
    try:
        for n in range(1,61):
            p.tick(1)
            if n==2:p.button_release(key)
            assert_speed(p)
            if planes(p)==expected[0] and pixels(p)==expected[1]:break
        else:raise AssertionError((key,"no complete target frame"))
    finally:p.button_release(key)
    p.tick(40)
    assert frame_state(p)==expected,(key,"unstable settled target")
    return n

def exercise(rom,data,fixture,out,new,expected=None):
    result=[];states=[];timings=[];art=None
    with TemporaryDirectory(prefix="starport-unified-market-") as tmp:
        local=Path(tmp)/"market.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(data)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            open_hub_option(p,"MARKET")
            press(p,"b")
            def step(key,label,selling,selected):
                nonlocal art
                if expected is None:press(p,key,settle=80)
                else:timings.append((label,measure(p,key,expected[len(states)])))
                states.append(frame_state(p))
                fields,icons=decode(p,fixture,selling,selected,new)
                if art is None:art=icons
                assert art==icons,(fixture,label,"icon pixels changed on tab or cursor movement")
                result.append(fields)
                if expected is None and selected in (0,2) and (label=="entry" or label=="sell" or label=="buy-cursor-2"):
                    p.screen.image.save(out/(fixture+"-"+label+".png"))
            step("a","entry",False,0)
            for i in range(1,11):step("down",f"buy-cursor-{i}",False,i%10)
            step("right","sell",True,0)
            for i in range(1,11):step("down",f"sell-cursor-{i}",True,i%10)
            step("left","buy",False,0)
            assert cartridge(p)==before,"Read-only view changed saved career"
            if fixture=="compact-stock":
                # Same ordinary A transactions, exact visible quote and
                # quantity, and exact committed save across the redesign.
                initial=result[-1][0]
                press(p,"a");rows=screen_lines(p)
                assert rows[3]=="Buy: Water" and rows[10].startswith("Quantity: 1 /"),rows
                step("a","purchase",False,0)
                assert result[-1][0]==initial+1
                step("right","sell-after-buy",True,0)
                press(p,"a");rows=screen_lines(p)
                assert rows[3]=="Sell: Water" and rows[10].startswith("Quantity: 1 /"),rows
                step("a","sale",True,0)
                assert result[-1][0]==initial
                press(p,"start",settle=1200)
                saved=cartridge(p)
                assert saved!=before and saved[8192:]==before[8192:]
            else:saved=before
            return result,states,timings,art,saved
        finally:p.stop(save=False)

def main():
    parser=argparse.ArgumentParser()
    for name in ("baseline","candidate","planner","output"):parser.add_argument(name,type=Path)
    a=parser.parse_args()
    report={}
    for fixture in FIXTURES:
        data=subprocess.check_output([a.planner.resolve(),"--"+fixture])
        old_dir=a.output/"before";new_dir=a.output/"after"
        old_dir.mkdir(parents=True,exist_ok=True);new_dir.mkdir(parents=True,exist_ok=True)
        old,old_states,_,old_art,old_save=exercise(a.baseline,data,fixture,old_dir,False)
        new,new_states,_,new_art,new_save=exercise(a.candidate,data,fixture,new_dir,True)
        assert old==new,(fixture,"different observed prices, stock, eligibility or balances",old,new)
        assert old_art==new_art,(fixture,"original colored icons changed")
        assert old_save==new_save,(fixture,"committed transaction mismatch")
        _,_,old_time,_,_=exercise(a.baseline,data,fixture,old_dir,False,old_states)
        _,_,new_time,_,_=exercise(a.candidate,data,fixture,new_dir,True,new_states)
        assert [k for k,v in old_time]==[k for k,v in new_time]
        report[fixture]=[(label,old_f,new_f) for (label,old_f),(_,new_f) in zip(old_time,new_time)]
        for label,old_f,new_f in report[fixture]:
            print(f"UNIFIED MARKET {fixture}/{label}: {old_f}f -> {new_f}f",flush=True)
    files=sorted((a.output/"after").glob("*.png"))
    sheet=Image.new("RGB",(640,288*len(files)),(8,20,38))
    for i,path in enumerate(files):
        for x,side in enumerate(("before","after")):
            im=Image.open(a.output/side/path.name).convert("RGB").resize((320,288),Image.Resampling.NEAREST)
            sheet.paste(im,(320*x,i*288))
    sheet.save(a.output/"unified-before-left-after-right.png")
    (a.output/"latency.json").write_text(json.dumps(report,indent=2)+"\n")
    # Do not trade away repeated market responsiveness for presentation.
    # Keep prior full-transition +1 frame tolerance and cursor <=2f or
    # the predecessor if a particular existing cursor path was slower.
    for fixture,results in report.items():
        for label,old_f,new_f in results:
            limit=max(2,old_f) if "-cursor-" in label else old_f+1
            assert new_f<=limit,(fixture,label,old_f,new_f,limit)
    print("PASS: matched Buy/Sell prices, exact stock, all ten colored icons, availability, transactions/SRAM and native frame budget")

if __name__=="__main__":main()
