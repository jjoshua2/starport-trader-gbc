#!/usr/bin/env python3
"""Same-fixture native A/B of newspaper page publication; no story-rule changes."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines, graphical_footer
from emulator_interrupted_save import cartridge
from emulator_menu_clear_latency import capture, planes, pixels
from emulator_latency_test import FPS
from emulator_clock_policy import assert_speed

FIXTURES=("--news-browse","--news-refusal","--news-auto","--news-paid-long")


def exercise(rom,initial,fixture,expected=None):
    with TemporaryDirectory(prefix="starport-news-") as tmp:
        local=Path(tmp)/"news.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            press(p,"select",settle=90)
            assert screen_lines(p)[0]=="PORT REPORT",screen_lines(p)
            out=[]
            def step(key,label,measured=True):
                if expected is None:
                    press(p,key,settle=90)
                    result=capture(p)
                else:
                    want_label,want_measured,want=expected[len(out)]
                    assert (label,measured)==(want_label,want_measured)
                    p.button_press(key)
                    try:
                        for frame in range(1,181):
                            p.tick(1)
                            if frame==2:p.button_release(key)
                            assert_speed(p)
                            if planes(p)==want[0] and pixels(p)==want[1]:break
                        else:raise AssertionError((fixture,label,screen_lines(p),"no exact frame"))
                    finally:p.button_release(key)
                    p.tick(90)
                    assert capture(p)==want,(fixture,label,"unstable or unequal display")
                    result=frame
                out.append((label,measured,result))
                return screen_lines(p)
            rows=step("select","entry")
            assert rows[17] in ("A: Buy B: Cancel","B: Cancel","A: Next B: Back","A: Close B: Back"),rows
            if fixture in ("--news-browse","--news-refusal"):
                assert rows[6]=="THE GALAXY IN PRINT" and rows[17]==(
                    "B: Cancel" if fixture=="--news-refusal" else "A: Buy B: Cancel"),rows
                rows=step("a","purchase")
            if fixture=="--news-refusal":
                assert rows[13]=="Not enough credits" and rows[17]=="B: Cancel",rows
                assert cartridge(p)==before
            else:
                assert rows[5]=="HEADLINE 1",rows
                count=1
                # Visit every available page; compare both forward and reverse.
                while rows[17]=="A: Next B: Back":
                    count+=1
                    assert count<=128
                    rows=step("down",f"next-{count}")
                    assert rows[5]==f"HEADLINE {count}",rows
                if fixture=="--news-paid-long":assert count>=3
                # A direction beyond the last/first article must preserve
                # the entire image. Do not count a no-op as a fast transition.
                end=capture(p)
                press(p,"down",settle=90)
                assert capture(p)==end
                while count>1:
                    count-=1
                    rows=step("up",f"previous-{count}")
                    assert rows[5]==f"HEADLINE {count}",rows
                first=capture(p)
                press(p,"up",settle=90)
                assert capture(p)==first
            rows=step("b","report",False)
            assert rows[0]=="PORT REPORT",rows
            rows=step("select","reopen")
            if fixture=="--news-refusal":
                assert rows[6]=="THE GALAXY IN PRINT",rows
            else:
                assert rows[5]=="HEADLINE 1",rows
            if fixture in ("--news-refusal","--news-paid-long"):
                assert cartridge(p)==before,"read-only/refused newspaper changed SRAM"
                saved=before
            else:
                assert cartridge(p)==before,"purchase committed before explicit save"
                press(p,"b",settle=90)
                press(p,"start",settle=120)
                saved=cartridge(p)
                assert saved!=before and saved[8192:]==before[8192:], "newspaper save/isolation"
            if expected is not None:assert len(out)==len(expected)
            return out,saved
        finally:p.stop(save=False)


def check_blocked_step(p,key):
    # A redraw can erase an article for a few frames and then restore it.
    before=capture(p)
    p.button_press(key)
    for frame in range(1,13):
        p.tick(1)
        if frame==6:p.button_release(key)
        assert capture(p)==before,("blocked news step redrew the page",key,frame)


def check_cover_and_purchase(rom,planner):
    """Two different reports have distinct editorial pictures, not free text.

    Exercise actual A/B controller routes, the final-page exit, the exact
    one-time charge, and paid rereading after a saved power cycle.
    """
    covers=[];articles=[];cover_text=[];cover_photos=[]
    with TemporaryDirectory(prefix="starport-news-cover-") as tmp:
        for suffix in ("a","b"):
            local=Path(tmp)/("cover-"+suffix+".gbc")
            shutil.copyfile(rom,local)
            initial=subprocess.check_output([planner.resolve(),"--news-cover-"+suffix])
            local.with_suffix(".gbc.ram").write_bytes(initial)
            p=boot(local)
            try:
                press(p,"a",settle=1200)
                hub=screen_lines(p)
                credits=int(next(row.split()[1] for row in hub if row.startswith("Credits: ")))
                before=cartridge(p)
                press(p,"select");press(p,"select")
                rows=screen_lines(p)
                assert rows[6]=="THE GALAXY IN PRINT" and rows[7]=="Price: 3 cr" and rows[17]=="A: Buy B: Cancel",rows
                assert graphical_footer(p)==rows[17]
                covers.append(capture(p))
                cover_photo=p.screen.image.convert("RGB").crop((40,64,120,88)).tobytes()
                cover_text.append(rows)
                cover_photos.append(cover_photo)
                issue_photos=set()
                def verify_photo():
                    assert graphical_footer(p)==screen_lines(p)[17]
                    # The paid artwork is always on rows 12..14; verify
                    # the declared tile ownership before treating it as art.
                    pos=0x9800+32*12+5
                    assert bytes(p.memory[1,pos:pos+10])==bytes([11])*10,"Every paid page must have a picture"
                    p.tick(1,render=True)
                    photo=p.screen.image.convert("RGB").crop((40,96,120,120)).tobytes()
                    assert photo!=cover_photo and photo not in issue_photos,"Reused picture in this edition"
                    issue_photos.add(photo)
                for key in ("up","down"):
                    check_blocked_step(p,key)
                press(p,"b");assert screen_lines(p)[0]=="PORT REPORT"
                press(p,"b");assert screen_lines(p)==hub
                assert cartridge(p)==before,"Declining changed cartridge state"
                press(p,"select");press(p,"select");assert capture(p)==covers[-1]
                press(p,"a",settle=1200)
                first=screen_lines(p)
                assert first[5]=="HEADLINE 1" and first[7:9]==(
                    ["Experimental craft","stolen!"] if suffix=="a" else
                    ["Investigators spot","strange craft."]),first
                articles.append(first[7:9])
                verify_photo()
                check_blocked_step(p,"up")
                count=1
                while screen_lines(p)[17]=="A: Next B: Back":
                    press(p,"a",settle=120)
                    count+=1;assert count<=255
                    assert screen_lines(p)[5]==f"HEADLINE {count}"
                    verify_photo()
                assert screen_lines(p)[17]=="A: Close B: Back"
                check_blocked_step(p,"down")
                press(p,"a");assert screen_lines(p)[0]=="PORT REPORT"
                press(p,"b");assert f"Credits: {credits-3}" in screen_lines(p)
                # Reopen without charging even if A is pressed to turn pages.
                press(p,"select");press(p,"select");assert screen_lines(p)==first
                press(p,"b");press(p,"b")
                assert f"Credits: {credits-3}" in screen_lines(p)
                press(p,"start",settle=1200)
                p.stop();p=boot(local)
                press(p,"a",settle=1200)
                assert f"Credits: {credits-3}" in screen_lines(p)
                press(p,"select");press(p,"select");assert screen_lines(p)==first
                press(p,"b");press(p,"b");assert f"Credits: {credits-3}" in screen_lines(p)
            finally:p.stop(save=False)
    assert cover_text[0]==cover_text[1],"Unpaid cover text exposed paid news"
    assert cover_photos[0]!=cover_photos[1],"Different headlines reused a cover picture"
    assert articles[0]!=articles[1],"Fixture did not change the paid story"
    print("PASS: distinct covers hide paid headline text; no repeated illustrations within edition; decline, one charge, page turns, free reread after reboot")


def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
    check_cover_and_purchase(candidate,planner)
    fast,slow=[],[]
    for fixture in FIXTURES:
        initial=subprocess.check_output([planner.resolve(),fixture])
        expected,saved=exercise(reference,initial,fixture)
        old,old_saved=exercise(reference,initial,fixture,expected)
        new,new_saved=exercise(candidate,initial,fixture,expected)
        assert saved==old_saved==new_saved,(fixture,"committed SRAM mismatch")
        for (label,measured,a),(old_label,old_measured,b) in zip(new,old):
            assert (label,measured)==(old_label,old_measured)
            print(f"NEWS_ROW {fixture} {label}: {a}f vs {b}f",flush=True)
            assert a<=b+1,(fixture,label,a,b)
            if measured:fast.append(a);slow.append(b)
    print(f"NEWS_ROW mean {statistics.mean(fast):.2f}f vs {statistics.mean(slow):.2f}f ({statistics.mean(fast)/FPS*1000:.1f} vs {statistics.mean(slow)/FPS*1000:.1f}ms)",flush=True)
    assert sum(fast)<sum(slow),(fast,slow)
    print("PASS: exact full tile/attribute maps and native pixels, paid/refused/auto news, navigation and save isolation with faster news page publication")


if __name__=="__main__":main()
