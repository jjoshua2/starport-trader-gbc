#!/usr/bin/env python3
"""Compare actual old/new voyage terminal fields and native pixels."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import re
from PIL import Image
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, read_console_span
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import capture as frame_state, planes, pixels
from emulator_clock_policy import assert_speed
from emulator_latency_test import FPS
from emulator_port_test import GOVERNMENT_NAMES

FIXTURES=("compact-stock","voyage-fee-preview","voyage-fee-blocked","voyage-debt-blocked","voyage-jump","voyage-wild","voyage-large-balance")
# The planner's fixed maximum-balance/debt-ceiling wormhole fixture.
# Its original final-row "After fees: 99989949" occupies 20 columns
# and scrolls the legacy console. Keep this as an explicit baseline
# defect, not a fabricated paired timing or a removed candidate test.
LARGE_BALANCE_FIELDS=("Stakoron","Target: Adahn","Socialist State",
    "Tech 3 Govt 13","","Distance: 61","Fuel: 0/14","Wormhole: 50 cr",
    "Cash charge: 10050","","Interest: 10000","After fees: 99989949")

def legacy_large_scroll(rows):
    assert rows[0]=="Stakoron" and rows[2]=="Target: Adahn",rows
    assert rows[15]=="A: WARP B: BACK" and rows[16]=="After fees: 99989949" and not rows[17],rows
def measure(p,key,expected):
    """Measure the first full map, attribute and pixel match to this ROM's
    own settled screen. Never time an early matching text fragment."""
    p.button_press(key)
    try:
        for frame in range(1,61):
            p.tick(1)
            if frame==2:p.button_release(key)
            assert_speed(p)
            if planes(p)==expected[0] and pixels(p)==expected[1]:break
        else:raise AssertionError((key,screen_lines(p),"no complete frame"))
    finally:p.button_release(key)
    p.tick(40)
    assert frame_state(p)==expected,(key,"unstable redraw")
    return frame

def capture(rom,planner,out,candidate):
    out.mkdir(parents=True,exist_ok=True)
    results={}
    timings={}
    for fixture in FIXTURES:
        with TemporaryDirectory() as tmp:
            local=Path(tmp)/"review.gbc"
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([str(planner.resolve()),"--"+fixture]))
            p=boot(local)
            try:
                press(p,"a",settle=1200);saved=cartridge(p)
                open_hub_option(p,"GALAXY MAP")
                if fixture=="voyage-jump":press(p,"select")
                press(p,"a")
                if fixture=="voyage-wild":
                    press(p,"a")
                    assert "WILD NEEDS BEAM" in screen_lines(p),screen_lines(p)
                r=screen_lines(p)
                image=p.screen.image.convert("RGB")
                assert image.size==(160,144)
                image.save(out/(fixture+".png"))
                if candidate:
                    public_base=r[5]=="Police/Pirates base"
                    assert r[0].startswith("NAVIGATOR") and r[3].startswith("Target: "),r
                    assert r[10] in ("VOYAGE COSTS","KNOWN QUEST TARGET") and r[16]=="SELECT: AVG PRICES",r
                    for y in ((0,3,5) if public_base else (0,3,10)):
                        off=0x9800+32*y
                        assert bytes(p.memory[1,off:off+20])==bytes([1])*20
                    if public_base:
                        assert bytes(p.memory[1,0x9800+32*10:0x9800+32*10+20])==bytes([4 if r[10]=="KNOWN QUEST TARGET" else 1])*20
                    for y in ((2,) if public_base else (2,6)):
                        off=0x9800+32*y
                        if y==2 or not r[6]:
                            assert bytes(p.memory[0,off:off+20])==bytes([208])*20,(fixture,y,r)
                            assert bytes(p.memory[1,off:off+20])==bytes([2])*20
                        else:
                            assert r[6]=="KNOWN QUEST TARGET" and bytes(p.memory[1,off:off+20])==bytes([4])*20
                    assert bytes(p.memory[1,0x9800+32*8:0x9800+32*8+20])==bytes([2])*15+bytes([6])*5
                    blocked=fixture.endswith("-blocked")
                    action="Jump" if fixture=="voyage-jump" else "Leave" if fixture=="voyage-wild" else "Warp"
                    assert r[17]==("B: Back" if blocked else f"A: {action} B: Back"),r
                    if fixture=="voyage-jump":assert r[9]=="No fuel or time cost" and r[15]=="Use singularity?",r
                    if fixture=="voyage-wild":assert r[13]=="WILD NEEDS BEAM" and r[15]=="Leave Wild behind?",r
                    if blocked:
                        assert r[11]=="Need cash: 50",r
                        assert r[14]==("Bank: Repay debt" if fixture=="voyage-debt-blocked" else "Bank: Borrow"),r
                    if fixture=="voyage-large-balance":
                        assert r[11]=="Cash charge: 10050" and r[13]=="Interest: 10000",r
                        assert r[14]=="After fees: 99989949",r
                    # Read the physical last cells as well as semantic text.
                    # Each right-aligned numeric field must end at column 19.
                    for y in (7,11,12,13,14):
                        if r[y] and r[y][-1].isdigit():
                            assert 16<=p.memory[0,0x9800+32*y+19]<=25,(fixture,y,r)
                    if r[9].startswith("Wormhole:"):
                        assert read_console_span(p,9,17,3)==" cr",r
                    fuel=r[8]
                    val,cap=map(int,fuel.split()[-1].split("/"))
                    fill=min(40,val*40//cap) if cap else 0
                    off=0x9800+32*8+15
                    assert bytes(p.memory[0,off:off+5])==bytes(212+max(0,min(8,fill-i*8)) for i in range(5))
                    assert bytes(p.memory[1,off:off+5])==bytes([6])*5
                    assert bytes(p.memory[1,0x9800+32*17:0x9800+32*17+20])==bytes([7])*20
                    # The new exact recovery hint occupies the previously
                    # empty blocked row; compare economic fields separately.
                    government,tech,known=r[4],r[5],r[6]
                    if public_base:
                        # The numeric ID was redundant with its exact public
                        # name. Reconstruct it only in this comparison oracle
                        # to retain the historical field-by-field gate.
                        level,government=r[4].split(" ",1)
                        assert re.fullmatch(r"T[0-7]",level),r
                        tech=f"Tech {level[1]} Govt {GOVERNMENT_NAMES.index(government)}"
                        known=r[10] if r[10]=="KNOWN QUEST TARGET" else ""
                    results[fixture]=(r[1].removeprefix("From: "),r[3],government,tech,known,r[7],fuel,r[9],r[11],r[12],r[13],"" if blocked else r[14])
                elif fixture=="voyage-large-balance":
                    legacy_large_scroll(r)
                    # The old renderer is already demonstrably broken.
                    # Retain the actual screenshot and verify controls and
                    # state, but do not time a nonexistent stable frame.
                    results[fixture]=None
                    press(p,"b",settle=80)
                    press(p,"a",settle=80)
                    legacy_large_scroll(screen_lines(p))
                    press(p,"select",settle=80)
                    assert "AVG: Adahn" in screen_lines(p),screen_lines(p)
                    press(p,"b",settle=80)
                    legacy_large_scroll(screen_lines(p))
                    timings[fixture]={"map":None,"prices":None}
                    press(p,"b");press(p,"b")
                    assert cartridge(p)==saved
                    print("BASELINE DEFECT: maximum-balance legacy footer scroll; no stable paired frame",flush=True)
                    continue
                else:
                    if fixture=="voyage-jump":assert r[14]=="Use singularity?" and r[16]=="A: JUMP B: BACK",r
                    if fixture=="voyage-wild":assert r[14]=="Leave Wild behind?" and r[16]=="A: LEAVE B: BACK",r
                    fuel=read_console_span(p,10,0,12).strip()
                    results[fixture]=(r[1],r[3],r[7],r[6],r[4],r[9],fuel,r[11],r[8],r[12],r[13],r[17])
                results[fixture]=tuple(" ".join(x.split()) for x in results[fixture])
                if candidate and fixture=="voyage-large-balance":
                    assert results[fixture]==LARGE_BALANCE_FIELDS,results[fixture]
                if not candidate and fixture=="voyage-debt-blocked":
                    # Deliberate presentation correction: the old ROM
                    # reports a zero charge while its displayed mandatory
                    # wormhole fee is 50. Preserve and compare every other
                    # field; require the new exact fee independently above.
                    assert r[8]=="Cash charge: 0" and r[11]=="Wormhole: 50 cr" and not r[12],r
                    fields=list(results[fixture])
                    fields[8]="Need cash: 50"
                    results[fixture]=tuple(fields)
                expected=frame_state(p)
                # Measure the map-to-preview entry and the average-price
                # return. Wild dismissal is reached only after a denied
                # departure, so measure its return instead of resetting
                # the error by going through map selection again.
                timing={}
                if fixture!="voyage-wild":
                    press(p,"b",settle=80)
                    timing["map"]=measure(p,"a",expected)
                press(p,"select",settle=80)
                timing["prices"]=measure(p,"b",expected)
                timings[fixture]=timing
                assert p.screen.image.convert("RGB").tobytes()==image.tobytes()
                if candidate and fixture.endswith("-blocked"):
                    press(p,"a",settle=1200)
                    assert screen_lines(p)==r
                press(p,"b");press(p,"b")
                assert cartridge(p)==saved
            finally:p.stop(save=False)
    return results,timings

if __name__=="__main__":
    cli=argparse.ArgumentParser()
    for arg in ("baseline","candidate","planner","output"):cli.add_argument(arg,type=Path)
    a=cli.parse_args()
    old,old_times=capture(a.baseline,a.planner,a.output/"before",False)
    new,new_times=capture(a.candidate,a.planner,a.output/"after",True)
    sheet=Image.new("RGB",(640,288*len(FIXTURES)),(8,20,38))
    for i,key in enumerate(FIXTURES):
        for x,side in enumerate(("before","after")):
            im=Image.open(a.output/side/(key+".png")).convert("RGB").resize((320,288),Image.Resampling.NEAREST)
            sheet.paste(im,(320*x,288*i))
    sheet.save(a.output/"voyage-before-left-after-right.png")
    assert old["voyage-large-balance"] is None
    assert new["voyage-large-balance"]==LARGE_BALANCE_FIELDS
    assert {k:v for k,v in old.items() if k!="voyage-large-balance"}=={k:v for k,v in new.items() if k!="voyage-large-balance"},(old,new)
    import json
    pairs=[]
    for fixture in FIXTURES:
        assert old_times[fixture].keys()==new_times[fixture].keys()
        for entry,b in new_times[fixture].items():
            a_frames=old_times[fixture][entry]
            pairs.append((fixture,entry,a_frames,b))
            if a_frames is None:
                assert fixture=="voyage-large-balance"
                print(f"VOYAGE {fixture}/{entry}: legacy scroll defect; candidate {b}f ({b/FPS*1000:.1f}ms)",flush=True)
            else:
                print(f"VOYAGE {fixture}/{entry}: {a_frames}f -> {b}f ({a_frames/FPS*1000:.1f} -> {b/FPS*1000:.1f}ms)",flush=True)
    (a.output/"voyage-latency.json").write_text(json.dumps({
        "baseline":old_times,"candidate":new_times},indent=2)+"\n")
    # Preserve the shipping six-frame ceiling and prohibit regressions
    # against the actual already-optimized predecessor, not an artificial
    # slow formatter reference. Both measurements require exact final maps.
    assert all(b<=6 for _,_,a_frames,b in pairs),("six-frame shipping budget",pairs)
    assert sum(a_frames is None for _,_,a_frames,b in pairs)==2,pairs
    assert all(b<=a_frames for _,_,a_frames,b in pairs if a_frames is not None),("voyage latency regression",pairs)
    print("PASS: six matched native voyage previews plus explicit legacy-scroll repair at maximum balance; exact fields, gauge/footer, no writes, all candidate transitions <=6f and no regression on comparable paths")
