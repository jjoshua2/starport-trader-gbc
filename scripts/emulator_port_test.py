#!/usr/bin/env python3
"""Verify controller navigation, live port data, and reduced motion in the GBC ROM."""
from pathlib import Path
from functools import lru_cache
import re
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import open_title_menu, return_to_splash, title_state
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, HUB_FOOTERS, glyph_address, read_console_span
from emulator_autosave_test import raw
from emulator_flight_practice import check_action_footer
from emulator_menu_clear_latency import planes, pixels as native_pixels


GOVERNMENT_NAMES=("Anarchy","Capitalist State","Communist State","Confederacy",
                  "Corporate State","Cybernetic State","Democracy","Dictatorship",
                  "Fascist State","Feudal State","Military State","Monarchy",
                  "Pacifist State","Socialist State","State of Satori","Technocracy","Theocracy")


@lru_cache(maxsize=1)
def report_art_data():
    src=(Path(__file__).resolve().parents[1]/"src/port_report_tiles.h").read_text()
    def data(name):
        match=re.search(name+r"\[.*?\]=\{(.*?)\};",src,re.S)
        assert match,name
        return bytes(int(v,16) for v in re.findall(r"0x[0-9a-fA-F]+",match[1]))
    crests=data("port_report_crests")
    meters=data("port_report_meters")
    icons=data("port_report_icons")
    assert len(crests)==17*64 and len({crests[i:i+64] for i in range(0,len(crests),64)})==17
    maps=re.search(r"port_report_meter_maps\[8\]\[6\]=\{(.*?)\};",src,re.S)[1]
    maps=bytes(map(int,re.findall(r"\d+",maps)))
    assert len(maps)==48 and len(icons)==48 and len(meters)%16==0
    return crests,meters,maps,icons


def assert_port_instruments(p,expected_government=None):
    rows=screen_lines(p)
    assert rows[0] in ("PORT REPORT","PORT REPORT REACTOR!"),rows
    assert rows[2] in GOVERNMENT_NAMES and rows[4]=="WORLD DATA",rows
    if expected_government is not None:
        assert rows[2]==expected_government,rows
    government=GOVERNMENT_NAMES.index(rows[2])
    crests,meters,maps,icons=report_art_data()
    def attrs(y):
        return bytes(p.memory[1,0x9800+32*y:0x9800+32*y+20])
    def pattern(tile):
        address=glyph_address(p,tile)
        return bytes(p.memory[0,address:address+16])
    for i in range(4):
        off=0x9800+32*(1+i//2)+i%2
        tile=192+i
        assert p.memory[0,off]==tile and p.memory[1,off]==7
        at=government*64+i*16
        assert pattern(tile)==crests[at:at+16]
    police,pirates=(int(rows[y].split()[1].rstrip(":")) for y in (12,13))
    role=5 if pirates>=5 else 4 if pirates else 3
    for x,value,palette in ((0,police,2),(10,pirates,role)):
        off=0x9800+32*10+x
        value=min(value,7)  # NG+ can display 8 on a seven-pip gauge.
        expected=maps[value*6:value*6+6]
        assert bytes(p.memory[0,off:off+6])==expected,(rows,x,value)
        assert bytes(p.memory[1,off:off+6])==bytes([palette])*6
        for tile in expected:
            i=(tile-196)*16
            assert pattern(tile)==meters[i:i+16]
        # Verify the rendered seven pips, not just the generated lookup.
        for j in range(7):
            pix=6*j
            b=pattern(expected[pix//8])
            mask=1<<(7-pix%8)
            assert (bool(b[4]&mask),bool(b[5]&mask))==(True,j<value)
    first=196+len(meters)//16
    for i,(x,y) in enumerate(((0,8),(10,8),(19,3))):
        assert p.memory[0,0x9800+32*y+x]==first+i
        assert p.memory[1,0x9800+32*y+x]==1
        assert pattern(first+i)==icons[16*i:16*i+16]
    assert read_console_span(p,3,0,10)=="WORLD DATA"
    assert read_console_span(p,8,1,6)=="POLICE"
    assert read_console_span(p,8,11,7)=="PIRATES"
    assert attrs(8)==bytes([1])*9+bytes([0])+bytes([1])*10
    assert attrs(9)==bytes([2])*10+bytes([role])*10
    assert attrs(4)==bytes([2])*5+bytes([0])*7+bytes([2])*6+bytes([0])*2
    assert all(v<95 for v in p.memory[0,0x9800+32*4:0x9800+32*4+20]),"Size/Stock must use ordinary font"
    for y,i in ((11,14),(12,15)):
        assert attrs(y)==bytes([0])*17+bytes([3 if rows[i].startswith("OK:") else 5])*3
    assert p.memory[0xff4f]&1==0
    assert all(not(v&8) for y in range(18) for v in attrs(y))


def check_port_report(emulator):
    hub = screen_lines(emulator)
    press(emulator, "select")
    report = screen_lines(emulator)
    assert report[1]==hub[1] and report[0]=="PORT REPORT" and "STARPORT TRADER" not in report, report
    assert report[3]=="L: Crew  Up: Options" and report[7]=="POLICE PIRATES",report
    assert_port_instruments(emulator)
    assert report[2] and report[5] in {f"Size:{size} Stock:{count}" for size in ("Tiny", "Small", "Medium", "Large", "Huge") for count in range(11)}, report
    tech=("Pre-agri.","Agricultural","Medieval","Renaissance","Early ind.","Industrial","Post-ind.","Hi-tech")
    activity=("Absent","Minimal","Few","Some","Moderate","Many","Abundant","Swarms")
    assert report[6] in {f"Tech {i}: {label}" for i,label in enumerate(tech)},report
    assert report[8] in {f"Market: {status}" for status in ("Steady", "War", "Plague", "Drought",
                         "Boredom", "Cold spell", "Crop failure", "Labor short")}, report
    assert report[9] in {f"R: {resource}" for resource in ("Nothing special", "Mineral rich", "Mineral poor",
                         "Desert", "Sweetwater oceans", "Rich soil", "Poor soil", "Rich fauna", "Lifeless",
                         "Weird mushrooms", "Special herbs", "Artistic populace", "Warlike populace")}, report
    assert report[12] in {f"Police {i}: {label}" for i,label in enumerate(activity)},report
    assert report[13] in {f"Pirates {i}: {label}" for i,label in enumerate(activity)},report
    assert report[14] in {"OK: Blasters", "Ban: Blasters"}, report
    assert report[15] in {"OK: Alien Crystals", "Ban: Alien Crystals"}, report
    def attrs(row):
        return bytes(emulator.memory[1,0x9800+32*row:0x9800+32*row+20])
    assert attrs(0)==bytes([1])*15+bytes([7])*5
    # The crest and the orbital inset share the seventh palette.
    assert attrs(17)==bytes([6])*20
    for y in range(17):
        assert 6 not in attrs(y)
        assert [x for x,v in enumerate(attrs(y)) if v==7]==([0,1] if y in (1,2) else [])+([15,16,17,18,19] if y<2 else [])
    assert bytes(emulator.memory[0,0x9800+32*17+14:0x9800+32*17+20])==bytes([96,0,34,65,67,75])
    report_attrs=tuple(attrs(y) for y in range(18))
    report_pixels=emulator.screen.image.convert("RGB").tobytes()
    assert attrs(5)==bytes([2])*20
    assert attrs(15)==attrs(16)==bytes([2])*20
    assert attrs(0)[15:]==attrs(1)[15:]==bytes([7])*5
    assert len(emulator.screen.image.convert("RGB").crop((120,0,160,16)).getcolors())==4
    assert all(224<=v<=255 for y in (13,14) for v in emulator.memory[0,0x9800+32*y:0x9814+32*y])
    emulator.screen.image.save("build/smoke/port-report.png")
    press(emulator, "up")
    options = screen_lines(emulator)
    assert "FLIGHT OPTIONS" in options and options[4].endswith("OFF"), options
    assert options[0]=="CAPTAIN SETTINGS" and options[2]=="Select: Combat",options
    def check_option_attrs(selected, speed="Medium"):
        current=screen_lines(emulator)
        assert attrs(0)==attrs(3)==bytes([1])*20 and attrs(17)==bytes([3])*20
        assert attrs(1)[:10]==bytes(10) and attrs(2)==bytes(20)
        if options[1]=="START: Quick Play":
            assert attrs(1)==bytes(20)
        else:
            assert set(attrs(1)[10:])=={10,12}
            assert len(emulator.screen.image.crop((80,8,160,16)).getcolors())>=6
        assert attrs(16)==bytes([2])*20
        for i,row in enumerate(current[4:16]):
            y=i+4
            assert attrs(y)[:17]==bytes([1 if i==selected else 0])*17,(i,row,attrs(y))
            expected=2 if i==11 else 14 if row.endswith("ON") else 15
            assert attrs(y)[17:]==bytes([expected])*3,(i,row,attrs(y))
        assert emulator.memory[0xff4f]&1==0
        if selected==10:
            hint=f"L/R:{speed:<6} SEL:Opts"
        elif selected==11:
            hint="L/R: Change reserve"
        else:
            hint=("Refuel if affordable","Repair if affordable","Pass safe patrols",
                  "Pass safe pirates","Pass safe traders","Pass trade offers",
                  "Keep voyage fees","Buy when opened","Compare avg. prices",
                  "Remind every 5 days")[selected]
        assert read_console_span(emulator,16)==hint.ljust(20),current
        if selected==11:
            action="Reset" if int(current[15].split()[-1]) else None
        else:
            action="Toggle"
        check_action_footer(emulator,f"A: {action} B: Back" if action else "B: Back",3)
    def option_display():
        return planes(emulator),native_pixels(emulator)
    def check_option_return(selected,speed="Medium"):
        # Select/Back exercises the full renderer at the retained focus;
        # compare its complete map planes and RGB with the partial move.
        partial=option_display()
        saved=[raw(emulator,i) for i in range(4)]
        press(emulator,"select")
        assert screen_lines(emulator)[0]=="COMBAT OPTIONS",screen_lines(emulator)
        press(emulator,"b")
        check_option_attrs(selected,speed)
        assert option_display()==partial,("Flight Options full/partial mismatch",selected)
        assert [raw(emulator,i) for i in range(4)]==saved,"Combat Options round trip saved"
    check_option_attrs(0)
    before_options=[raw(emulator,i) for i in range(4)]
    original_pixels=emulator.screen.image.convert("RGB").tobytes()
    original_attrs=tuple(attrs(y) for y in range(18))
    # Selection is only visual; the actual ON/OFF state cells stay fixed.
    references={0:option_display()}
    for i in range(1,13):
        press(emulator,"down")
        check_option_attrs(i%12)
        check_option_return(i%12)
        references[i%12]=option_display()
        emulator.screen.image.save(f"build/smoke/flight-option-{i%12:02d}.png")
    timings=[]
    for i in range(1,13):
        complete=None
        emulator.button_press("down")
        try:
            for frame in range(1,25):
                emulator.tick(1)
                if frame==2:emulator.button_release("down")
                if complete is None and option_display()==references[i%12]:complete=frame
                if complete is not None and frame>=2:break
        finally:emulator.button_release("down")
        assert complete is not None and complete<=12,("Flight Options cursor budget",i%12,complete)
        emulator.tick(40)
        assert option_display()==references[i%12],("Flight Options changed after settling",i%12)
        timings.append(complete)
    print(f"Flight Options complete cursor updates: {min(timings)}-{max(timings)} frames")
    assert tuple(attrs(y) for y in range(18))==original_attrs
    assert emulator.screen.image.convert("RGB").tobytes()==original_pixels
    assert [raw(emulator,i) for i in range(4)]==before_options
    press(emulator,"b")
    assert screen_lines(emulator)==report
    assert tuple(attrs(y) for y in range(18))==report_attrs
    assert emulator.screen.image.convert("RGB").tobytes()==report_pixels
    press(emulator,"up")
    assert screen_lines(emulator)==options
    assert tuple(attrs(y) for y in range(18))==original_attrs
    assert emulator.screen.image.convert("RGB").tobytes()==original_pixels
    emulator.screen.image.save("build/smoke/flight-options.png")
    press(emulator, "a", settle=1200)
    assert screen_lines(emulator)[4].endswith("ON")
    check_option_attrs(0)
    emulator.screen.image.save("build/smoke/flight-options-enabled.png")
    press(emulator, "a", settle=1200)  # Keep the original default for the warp test.
    assert screen_lines(emulator)[4].endswith("OFF")
    # The final numeric setting wraps upward from Auto fuel. Verify that
    # editing and clearing it do not toggle the ordinary flag settings.
    press(emulator, "up")
    assert screen_lines(emulator)[15].startswith(">Leave bays empty"), screen_lines(emulator)
    assert screen_lines(emulator)[15].endswith("0")
    check_option_attrs(11)
    empty_reserve=option_display()
    empty_saved=[raw(emulator,i) for i in range(4)]
    press(emulator,"a",settle=1200)
    assert option_display()==empty_reserve,"Reset at zero changed the display"
    assert [raw(emulator,i) for i in range(4)]==empty_saved,"Reset at zero saved"
    press(emulator, "right", settle=1200)
    check_option_attrs(11)
    press(emulator, "right", settle=1200)
    assert screen_lines(emulator)[15].endswith("2"), screen_lines(emulator)
    check_option_attrs(11)
    check_option_return(11)
    emulator.screen.image.save("build/smoke/flight-option-reserve-2.png")
    press(emulator, "left", settle=1200)
    assert screen_lines(emulator)[15].endswith("1")
    check_option_attrs(11)
    press(emulator, "a", settle=1200)
    assert screen_lines(emulator)[15].endswith("0")
    check_option_attrs(11)
    assert option_display()==empty_reserve,"Reset did not restore the empty-reserve footer"
    # Held L/R can reach large reserves without dozens of separate taps.
    emulator.button_press("right")
    emulator.tick(180,render=False)
    emulator.button_release("right")
    emulator.tick(30,render=False)
    n=int(screen_lines(emulator)[15].split()[-1])
    assert 10<=n<=99, screen_lines(emulator)
    emulator.tick(60,render=False)
    assert int(screen_lines(emulator)[15].split()[-1])==n
    emulator.button_press("left")
    emulator.tick(900,render=False)
    emulator.button_release("left")
    emulator.tick(30,render=False)
    assert screen_lines(emulator)[15].endswith("0")
    check_option_attrs(11)
    assert screen_lines(emulator)[4].endswith("OFF")
    # Restore the Palm Continuous preference, default off. Editing it
    # must leave the separate cargo-reserve control unchanged.
    press(emulator, "up")
    assert screen_lines(emulator)[14].startswith(">Auto combat"), screen_lines(emulator)
    assert screen_lines(emulator)[14].endswith("OFF")
    options=screen_lines(emulator)
    check_option_attrs(10)
    option_pixels=emulator.screen.image.convert("RGB").tobytes()
    option_attributes=tuple(attrs(y) for y in range(18))
    assert options[17]=="A: Toggle B: Back",options
    before_help=[raw(emulator,i) for i in range(4)]
    press(emulator,"select")
    settings=screen_lines(emulator)
    assert "COMBAT OPTIONS" in settings and ">Preset: Balanced" in settings and " Hull stop: 35%".strip() in settings,settings
    press(emulator,"select")
    lesson=screen_lines(emulator)
    assert lesson[2] == "4. AUTO COMBAT",lesson
    assert lesson[11:16] == ["Hold Right: Fast", "Release restores",
                             "the chosen speed.", "New other key:",
                             "Stop; no action."],lesson
    press(emulator,"b")
    assert screen_lines(emulator)==settings
    assert [raw(emulator,i) for i in range(4)]==before_help,"Reading help changed SRAM"
    press(emulator,"right")
    assert ">Preset: Aggressive" in screen_lines(emulator) and "Hull stop: 15%" in screen_lines(emulator)
    press(emulator,"right")
    assert ">Preset: Cautious" in screen_lines(emulator) and "Hull stop: 50%" in screen_lines(emulator)
    press(emulator,"right")
    assert ">Preset: Balanced" in screen_lines(emulator)
    press(emulator,"down");press(emulator,"down");press(emulator,"right")
    assert ">Hull stop: 50%" in screen_lines(emulator) and "Preset: Custom" in screen_lines(emulator)
    press(emulator,"left")
    assert ">Hull stop: 35%" in screen_lines(emulator)
    press(emulator,"down");press(emulator,"a")
    assert ">Shield down: OFF" in screen_lines(emulator)
    press(emulator,"a")
    assert ">Shield down: ON" in screen_lines(emulator)
    press(emulator,"down");press(emulator,"a")
    assert ">Heavy hit: OFF" in screen_lines(emulator)
    press(emulator,"a")
    assert ">Heavy hit: ON" in screen_lines(emulator)
    emulator.screen.image.save("build/smoke/combat-options.png")
    press(emulator,"b")
    assert screen_lines(emulator)==options,"Options did not return to the selected preference"
    assert tuple(attrs(y) for y in range(18))==option_attributes
    assert emulator.screen.image.convert("RGB").tobytes()==option_pixels
    check_option_attrs(10)
    press(emulator,"right",settle=1200)
    check_option_attrs(10,"Fast")
    check_option_return(10,"Fast")
    emulator.screen.image.save("build/smoke/flight-option-combat-fast.png")
    press(emulator,"right",settle=1200)
    check_option_attrs(10,"Slow")
    check_option_return(10,"Slow")
    emulator.screen.image.save("build/smoke/flight-option-combat-slow.png")
    press(emulator,"right",settle=1200)
    check_option_attrs(10)
    emulator.screen.image.save("build/smoke/flight-option-combat-medium.png")
    press(emulator, "a", settle=1200)
    assert screen_lines(emulator)[14].endswith("ON")
    check_option_attrs(10)
    assert screen_lines(emulator)[15].endswith("0")
    press(emulator, "a", settle=1200)
    assert screen_lines(emulator)[14].endswith("OFF")
    press(emulator, "b")
    assert screen_lines(emulator) == report
    press(emulator, "b")
    assert screen_lines(emulator) == hub, "Port Report changed the active hub"

    # Purchase the normal-difficulty edition, return to port, and reread
    # without paying a second time. Opening it must not leave the hub menu.
    credits = int(next(x for x in hub if x.startswith("Credits: ")).split()[1])
    press(emulator, "select")
    press(emulator, "select")
    rows = screen_lines(emulator)
    assert rows[17]=="A: Buy B: Cancel" and "Price: 3 cr" in rows and rows[6]=="THE GALAXY IN PRINT", rows
    def news_attrs(row):
        return bytes(emulator.memory[1,0x9800+32*row:0x9800+32*row+20])
    def check_news_footer():
        assert all(news_attrs(y)==bytes([7])*20 for y in (16,17))
        assert news_attrs(2)==news_attrs(15)==bytes([6])*20
        for y in (2,15):
            assert bytes(emulator.memory[0,0x9800+32*y:0x9800+32*y+20])==bytes([239])*20
        pixels=emulator.screen.image.convert("RGB")
        from emulator_trade_panel_review import luminance
        from emulator_defeat_test import graphical_footer
        assert graphical_footer(emulator)==screen_lines(emulator)[17]
        footer=bytes(emulator.memory[0,0x9800+32*17:0x9800+32*17+20])
        assert footer[0]==95 and footer[1]==0
        right=12 if screen_lines(emulator)[17].endswith("Cancel") else 14
        assert footer[right]==96 and footer[right+1]==0
        a_colors={color for _,color in pixels.crop((0,136,80,144)).getcolors()}
        b_colors={color for _,color in pixels.crop((80,136,160,144)).getcolors()}
        assert len(a_colors)==2 and a_colors==b_colors,(a_colors,b_colors)
        dark,light=sorted(luminance(v) for v in a_colors)
        assert (light+.05)/(dark+.05)>=12.0
        assert screen_lines(emulator)[0]=="LOCAL EDITION" and "Day " in screen_lines(emulator)[1],screen_lines(emulator)
    assert news_attrs(3)==news_attrs(4)==bytes([1])*20
    for y in range(8,11):
        assert news_attrs(y)[5:15]==bytes([11])*10
    assert len(emulator.screen.image.convert("RGB").crop((40,64,120,88)).getcolors())==4
    check_news_footer()
    emulator.screen.image.save("build/smoke/port-newspaper-purchase.png")
    press(emulator,"a",settle=1200)
    first=screen_lines(emulator)
    assert first[5]=="HEADLINE 1",first
    assert first[17] in ("A: Next B: Back","A: Close B: Back"),first
    assert news_attrs(3)==news_attrs(4)==bytes([1])*20
    assert news_attrs(5)==news_attrs(6)==bytes([2])*20
    for y in range(12,15):
        assert news_attrs(y)[5:15]==bytes([11])*10
    pixels=emulator.screen.image.convert("RGB")
    assert pixels.getpixel((159,31))==pixels.getpixel((159,71)),"Masthead must be ink on paper"
    assert pixels.getpixel((159,143))!=pixels.getpixel((159,71)),"Game footer must be dark"
    assert len(pixels.crop((40,96,120,120)).getcolors())==4
    check_news_footer()
    first_pixels=pixels.tobytes()
    first_attrs=tuple(news_attrs(y) for y in range(18))
    emulator.screen.image.save("build/smoke/port-newspaper.png")
    press(emulator, "b")
    press(emulator, "b")
    assert f"Credits: {credits-3}" in screen_lines(emulator), screen_lines(emulator)
    press(emulator, "select")
    press(emulator, "select")
    assert screen_lines(emulator) == first, screen_lines(emulator)
    assert tuple(news_attrs(y) for y in range(18))==first_attrs
    assert emulator.screen.image.convert("RGB").tobytes()==first_pixels
    press(emulator, "b")
    assert news_attrs(0)==bytes([1])*15+bytes([7])*5 and 6 not in news_attrs(6),"News rule colors leaked into port report"
    press(emulator, "b")
    assert f"Credits: {credits-3}" in screen_lines(emulator), screen_lines(emulator)


def check_reduced_warp(emulator):
    open_hub_option(emulator, "GALAXY MAP")
    origin = screen_lines(emulator)[1]
    press(emulator, "a")
    assert screen_lines(emulator)[3].startswith("Target: "), "Warp confirmation missing"
    emulator.button_press("a")
    emulator.tick(2)
    emulator.button_release("a")
    for _ in range(150):
        emulator.tick(4)
        rows = screen_lines(emulator)
        assert "ARRIVING AT" not in rows, "Reduced motion still played the arrival cinematic"
        if (rows[17] in HUB_FOOTERS or rows[0]=="SPACE ENCOUNTER") and rows[1] not in ("", origin):
            return
    raise AssertionError("Warp did not reach a new system with reduced motion")


def main(build_rom):
    Path("build/smoke").mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-port-") as temp:
        rom = Path(temp) / "port.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        try:
            open_title_menu(emulator)
            press(emulator, "right")
            rows = screen_lines(emulator)
            assert "FLIGHT CONTROLS" in rows and "Reduced motion: OFF" in rows, rows
            assert "Right: Lessons" in rows
            assert rows[17]=="A: Toggle B: Back",rows
            # Each lesson is accessible without starting a career. A
            # advances, Left revisits, B exits without changing settings.
            before_guide=[raw(emulator,i) for i in range(4)]
            press(emulator,"right")
            for n,heading in enumerate(("1. PLAN A TRADE","2. TRADE & TRAVEL","3. COMBAT BASICS","4. AUTO COMBAT","5. SAVE & EXIT"),1):
                lesson=screen_lines(emulator)
                assert f"FLIGHT ACADEMY {n}/5" in lesson and heading in lesson,lesson
                assert lesson[17]==("A: Done B: Back" if n==5 else "A: Next B: Back"),lesson
                emulator.screen.image.save(f"build/smoke/guide-{n}.png")
                if n<5:press(emulator,"a")
            press(emulator,"left")
            assert "4. AUTO COMBAT" in screen_lines(emulator)
            press(emulator,"a")
            press(emulator,"a")
            assert title_state(emulator)=="empty"
            assert [raw(emulator,i) for i in range(4)]==before_guide
            press(emulator,"right")
            press(emulator, "a")
            assert "Reduced motion: ON" in screen_lines(emulator)
            emulator.screen.image.save("build/smoke/flight-controls.png")
            press(emulator, "b")
            return_to_splash(emulator)
            title = emulator.screen.image.tobytes()
            emulator.tick(36)
            assert title == emulator.screen.image.tobytes(), "Reduced-motion title drifted"
            press(emulator, "start", settle=6000)
            if "FLIGHT SCHOOL 1/6" in screen_lines(emulator):
                press(emulator, "b")
                assert "NEW COMMANDER" in screen_lines(emulator)
                press(emulator, "a", settle=1800)
            check_port_report(emulator)
            check_reduced_warp(emulator)
        finally:
            emulator.stop(save=False)
    print("PASS: Flight Controls, local Port Report, newspaper purchase/reread, static title and skippable motion")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
