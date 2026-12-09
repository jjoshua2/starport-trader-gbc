#!/usr/bin/env python3
"""Same-fixture native A/B of newspaper text spans; no story-rule changes."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import statistics
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines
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
            assert rows[17]=="B: PORT REPORT",rows
            if fixture in ("--news-browse","--news-refusal"):
                assert rows[6]=="Buy today\'s edition?" and rows[15]=="A: BUY",rows
                rows=step("a","purchase")
            if fixture=="--news-refusal":
                assert rows[13]=="Not enough credits" and rows[15]=="A: BUY",rows
                assert cartridge(p)==before
            else:
                assert rows[5]=="HEADLINE 1",rows
                count=1
                # Visit every available page; compare both forward and reverse.
                while rows[15]=="A/DOWN: NEXT":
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
                assert rows[6]=="Buy today\'s edition?",rows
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


def main():
    candidate,reference,planner=map(Path,sys.argv[1:4])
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
    print("PASS: exact full tile/attribute maps and native pixels, paid/refused/auto news, navigation and save isolation with faster news publication")


if __name__=="__main__":main()
