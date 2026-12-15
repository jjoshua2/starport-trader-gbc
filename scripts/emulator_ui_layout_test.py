#!/usr/bin/env python3
"""Exercise 20-column layouts and full-screen cursor latency on a real ROM.

The synthetic save is written using the production codec; this is a UI
boundary fixture, not a controller-only gameplay replay.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import shutil
import subprocess
import sys

from emulator_clock_policy import assert_speed
from emulator_defeat_test import open_title_menu, story_tile_bytes
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, terminal_hud, read_hub_fuel
from emulator_crew_test import select_shipyard
from emulator_menu_clear_latency import capture, transition

NAME = "ABCDEFGHIJKLMNOPQRST"
HEADLINE = "Invasion Imminent! Plans in Place to Repel Hostile Invaders."


def bank(p, index=0):
    return bytes(p.memory[index, 0xA000:0xBFFF]) + bytes([p.memory[index, 0xBFFF]])


def tilemap(p):
    return tuple(bytes(p.memory[0x9800 + 32 * y:0x9800 + 32 * y + 20])
                 for y in range(18))


def attributes(p):
    return tuple(bytes(p.memory[1,0x9800+32*y:0x9800+32*y+20]) for y in range(18))


def setup_screen(p):
    p.tick(1)
    return tilemap(p),attributes(p),p.screen.image.convert("RGB").tobytes()

def measure_setup(p,key,expected,highlight=None):
    p.button_press(key)
    for frame in range(1,13):
        p.tick(1,render=False)
        if frame==2:p.button_release(key)
        assert_speed(p)
        if tilemap(p)==expected[0] and attributes(p)==expected[1]:
            p.button_release(key)
            p.tick(4)
            if highlight is not None:
                # Keep the original display deadline. Compare every pixel
                # during the single-segment cue, then after it clears.
                assert setup_screen(p)==highlight,"unexpected allocation highlight"
                p.tick(20)
            assert setup_screen(p)==expected,"setup partial redraw did not settle"
            return frame
    p.button_release(key)
    raise AssertionError((key,screen_lines(p)))

def check_setup_art(p, out):
    open_title_menu(p)
    saved=tuple(bank(p,i) for i in range(4))
    press(p,"select")
    rows=screen_lines(p)
    assert rows[0]=="NEW COMMANDER" and rows[13]=="20/20 points ready",rows
    attrs=attributes(p)
    assert attrs[0]==bytes([1])*20 and attrs[13]==bytes([3])*20
    assert rows[14]=="Dodge and escape" and rows[17]=="A: Confirm B: Back",rows
    original=tilemap(p)
    header=(Path(__file__).resolve().parents[1]/"src/commander_tiles.h").read_text()
    def art(name):
        body=header.split(name+"[",1)[1].split("={",1)[1].split("};",1)[0]
        return bytes(map(int,re.findall(r"\d+",body)))
    native=art("deck_tiles")
    assert len(native)<=120*16 and story_tile_bytes(p,1,0,len(native)//16)==native
    assert b"".join(original[1:7])==art("deck_map")
    assert b"".join(attrs[1:7])==art("deck_attrs")
    assert len(p.screen.image.convert("RGB").crop((0,8,160,56)).getcolors())>=10
    for row in range(8,12):
        assert original[row][1]==241+row-8
        assert original[row][13:18]==bytes((238,238,237,236,236))
        assert attrs[row]==bytes([int(row==8)])*20
    p.screen.image.save(out/"commander-skill-gauges.png")
    initial=setup_screen(p)
    press(p,"left",settle=7)
    highlight=setup_screen(p)
    p.tick(20)
    rows=screen_lines(p)
    assert rows[13]=="Spend 1 more point" and rows[8].split()[:2]==[">PILOT","4"]
    assert rows[15]=="Select: Name" and rows[17]=="B: Back",rows
    assert attributes(p)[13]==bytes([4])*20 and attributes(p)[17]==bytes([7])*20
    assert tilemap(p)[8][13:18]==bytes((238,238,236,236,236))
    pending=setup_screen(p)
    p.screen.image.save(out/"commander-unspent-points.png")
    press(p,"a")
    assert setup_screen(p)==pending,"Unspent skill points allowed launch"
    press(p,"right")
    assert setup_screen(p)==initial
    assert highlight[:2]==pending[:2] and highlight[2]!=pending[2]
    edit=measure_setup(p,"left",pending,highlight)
    assert edit<=8,edit
    press(p,"right")
    assert setup_screen(p)==initial
    press(p,"down")
    assert screen_lines(p)[14]=="Laser hit chance"
    moved=setup_screen(p)
    press(p,"up")
    assert setup_screen(p)==initial
    move=measure_setup(p,"down",moved)
    assert move<=6,move
    for help_text in ("Better trade prices","Damage and repairs","Sets game challenge"):
        press(p,"down")
        assert screen_lines(p)[14]==help_text,screen_lines(p)
    press(p,"right")
    assert screen_lines(p)[12].split()==[">LEVEL","HARD"]
    partial=setup_screen(p)
    press(p,"b")
    press(p,"select")
    assert setup_screen(p)==partial,"Full and partial setup differ"
    press(p,"left")
    press(p,"down")
    assert setup_screen(p)==initial and tilemap(p)==original and attributes(p)==attrs
    assert tuple(bank(p,i) for i in range(4))==saved,"Setup browsing wrote SRAM"
    print(f"COMMANDER_SETUP cursor {move}f; point edit {edit}f",flush=True)
    press(p,"b")


def measure_move(p, key, expected, budget):
    p.button_press(key)
    for frame in range(1, budget + 1):
        p.tick(1, render=False)
        if frame == 2:
            p.button_release(key)
        assert_speed(p)
        if tilemap(p) == expected:
            p.button_release(key)
            p.tick(3, render=False)
            assert tilemap(p) == expected, "Screen changed after reported completion"
            return frame
    p.button_release(key)
    raise AssertionError(f"Completed {key} redraw exceeded {budget} frames: {screen_lines(p)}")


def check_shipyard_return(p, source, reopen="a"):
    # The hub replaces the dry dock. Re-enter there to compare a full
    # upload with both the original return and a repeated round trip.
    press(p, "b", settle=40)
    expected = capture(p)
    press(p, "b", settle=40)
    cold = transition(p, "a", "shipyard", expected)
    press(p, reopen, settle=40)
    warm = transition(p, "b", "shipyard", expected)
    assert warm < cold, (source, warm, cold)
    print(f"Shipyard from {source} {warm}f, full redraw {cold}f", flush=True)


def check(p, out):
    open_title_menu(p)
    before = [bank(p, i) for i in range(4)]
    press(p, "down", settle=1200)
    rows = screen_lines(p)
    assert "CAREER RANKINGS" in rows and NAME in rows, rows
    assert rows[2:7]==["1. RETIRED",NAME,rows[4],"Worth: 99999999","Day 65535 NORMAL"],rows
    assert rows[4].startswith("Score: "),rows
    assert rows[10]=="Worth: 99999999" and rows[15]=="Worth: 99999999",rows
    assert attributes(p)[1]==bytes([1])*20
    assert attributes(p)[2]==bytes([2])*20
    p.screen.image.save(out / "rankings-full-width-color.png")
    press(p, "b")
    check_setup_art(p,out)
    press(p, "up", settle=1200)
    rows = screen_lines(p)
    for slot in range(4):
        row = 3 + 3 * slot
        assert f"SLOT {slot + 1}: ACTIVE" in rows[row], rows
        assert rows[row + 1:row + 3] == [NAME, "Day 65535"], rows
    assert rows[17] == "A: Select B: Back"
    slot_attrs=attributes(p)
    assert slot_attrs[1]==bytes([5])*20
    for slot in range(4):
        row=3+3*slot
        assert slot_attrs[row]==bytes([slot+1])*20
        assert slot_attrs[row+1]==slot_attrs[row+2]==bytes(20)
    # Native pixels must actually use the four palette identities.
    image=p.screen.image.convert("RGB")
    assert len({image.getpixel((159,(3+3*i)*8+7)) for i in range(4)})==4
    p.screen.image.save(out / "layout-four-full-slots.png")
    press(p, "down")
    expected = tilemap(p)
    press(p, "up")
    slot_frames = measure_move(p, "down", expected, 4)
    assert attributes(p)==slot_attrs,"Cursor movement changed family identity colors"
    press(p, "up")
    press(p, "b")
    press(p, "a", settle=1200)
    rows = screen_lines(p)
    assert rows[3] == "Credits: 99999999", rows
    assert rows[4] == "Day 65535", rows
    assert rows[5] == "Termite 70/70 bays", rows
    assert terminal_hud(p)[1:]==("65535","99999999","70/70","Termite"),terminal_hud(p)
    from emulator_service_test import check_native_berth
    check_native_berth(p,8)
    p.tick(1,render=True)
    p.screen.image.save(out / "dock-tech-7-termite.png")
    assert rows[0]!="STARPORT TRADER"
    assert read_hub_fuel(p)=="13/13"
    assert screen_lines(p)[17]=="SELECT: PORT INFO"
    open_hub_option(p, "MARKET")
    assert screen_lines(p)[16] == "Repay debt first", screen_lines(p)
    for _ in range(10):
        press(p, "down")
        assert screen_lines(p)[16] == "Repay debt first", screen_lines(p)
    blocked = tilemap(p)
    press(p, "a")
    assert tilemap(p) == blocked
    press(p, "b")
    open_hub_option(p, "MARKET")
    assert tilemap(p) == blocked, "Full redraw disagrees with debt footer"
    press(p, "right")
    rows = screen_lines(p)
    assert rows[2].startswith("SELL") and rows[2].endswith("99999999"), rows
    assert rows[4].split()[-1] == "70", rows
    press(p, "a")
    rows = screen_lines(p)
    assert "Owned: 70" in rows and "Free bays: 0" in rows, rows
    press(p, "select")
    assert "Quantity: 70 / 70" in screen_lines(p), screen_lines(p)
    p.screen.image.save(out / "layout-full-cargo.png")
    press(p, "b")
    press(p, "b")

    open_hub_option(p, "SHIPYARD")
    rows = screen_lines(p)
    assert rows[4][:12].strip() == "Cargo 70/70", rows
    assert rows[6][:12].strip() == "Hull 200/200", rows
    p.screen.image.save(out/"shipyard-full-cargo.png")
    start_ship=tilemap(p)
    start_attrs=attributes(p)
    assert start_attrs[8][:12]==bytes([9])*12 and start_attrs[9][:12]==bytes([8])*12
    press(p,"down")
    next_ship=tilemap(p)
    moved=attributes(p)
    assert moved[9][:12]==bytes([9])*12 and moved[8][:12]==bytes([8])*12
    assert all(moved[y][12:]==start_attrs[y][12:] for y in range(2,14))
    press(p,"up")
    assert tilemap(p)==start_ship and attributes(p)==start_attrs
    ship_frames=measure_move(p,"down",next_ship,4)
    press(p,"up")
    press(p, "select")
    rows = screen_lines(p)
    assert rows[4] == "1 Morgan's laser", rows
    assert rows[8:11] == ["1 Energy 100/100", "2 Reflective 200/200", "3 Lightning 350/350"], rows
    assert rows[12:15] == ["1 5 extra cargo bays", "2 5 extra cargo bays", "3 (not available)"], rows
    p.screen.image.save(out / "layout-fitted-full.png")
    check_shipyard_return(p, "installed equipment", "select")
    select_shipyard(p, "BUY EQUIPMENT")
    press(p, "down")
    assert "Beam laser" in screen_lines(p), screen_lines(p)
    expected = tilemap(p)
    press(p, "up")
    gear_frames = measure_move(p, "down", expected, 12)
    press(p, "b")
    press(p, "b")

    world=screen_lines(p)[1]
    open_hub_option(p, "BANK")
    rows = screen_lines(p)
    assert rows[8:11]==[f"Credits:{99999999:>10}",f"Debt:{99999999:>13}",f"Loan:{0:>13}"],rows
    assert rows[12]=="BUY/WARP BLOCKED",rows
    from emulator_bank_ui_test import check_hall, expect_hall_color, check_bank_heading
    hall=check_hall(p,world)
    expect_hall_color(p,9,5);expect_hall_color(p,12,5)
    p.screen.image.save(out / "bank-debt-block-guidance.png")
    press(p, "right")
    rows = screen_lines(p)
    assert rows[14] == "Fees paid 4294967295" and rows[7]=="RECOVERY TERMS", rows
    check_bank_heading(p,world,True)
    assert attributes(p)[7]==attributes(p)[15]==bytes([1])*20 and attributes(p)[17]==bytes([7])*20
    assert attributes(p)[0]==bytes([1])*17+bytes([14])*3
    assert len(p.screen.image.convert("RGB").crop((136,0,160,8)).getcolors())==4
    assert rows[17] == "A: Install pod B: Back", rows
    p.screen.image.save(out / "layout-max-fees.png")
    press(p, "b")
    assert check_hall(p,world)==hall
    press(p, "b")
    port=screen_lines(p)[1]
    open_hub_option(p, "CAREER")
    rows = screen_lines(p)
    assert rows[6]==f"At: {port}",rows
    assert rows[4] == NAME and re.fullmatch(r"Day 65535 +NORMAL", rows[5]), rows
    assert "Police: -32768" in rows and "Reputation: 65535" in rows, rows
    p.tick(1,render=True)
    dossier=tilemap(p);dossier_attrs=attributes(p)
    crest=p.screen.image.convert("RGB").crop((40,0,120,24))
    assert len(crest.getcolors())==4
    for y in range(3):
        assert dossier_attrs[y]==bytes(5)+bytes([14])*10+bytes(5)
        assert dossier[y][:5]==dossier[y][15:]==bytes(5), "Generic header leaks beside crest"
    assert dossier_attrs[3]==bytes([1])*20 and dossier_attrs[4]==bytes([2])*20
    assert dossier_attrs[8]==dossier_attrs[10]==bytes([4])*20
    assert max(p.screen.image.convert("RGB").getpixel((159,47)))<100
    p.screen.image.save(out/"career-dossier.png")
    press(p,"a")
    assert "CONFIRM RETIREMENT" in screen_lines(p) and "Cannot be undone." in screen_lines(p)
    assert attributes(p)[3]==bytes([4])*20 and attributes(p)[15]==bytes([5])*20
    assert tilemap(p)[:3]==dossier[:3] and screen_lines(p)[6]==f"At: {port}"
    p.screen.image.save(out/"career-retirement-confirmation.png")
    press(p,"b")
    assert tilemap(p)==dossier and attributes(p)==dossier_attrs
    assert [bank(p,i) for i in range(4)]==before
    press(p, "right")
    rows = screen_lines(p)
    assert rows[4] == NAME and "Kills: 4294967295" in rows, rows
    assert "Record: Psycho" in rows and "Rep: Elite" in rows, rows
    assert rows[5]==f"At: {port}" and tilemap(p)[:3]==dossier[:3]
    p.tick(1,render=True)
    assert p.screen.image.convert("RGB").crop((40,0,120,24)).tobytes()==crest.tobytes()
    assert attributes(p)[6]==bytes([1])*20 and attributes(p)[13]==bytes([4])*20
    p.screen.image.save(out / "layout-max-stats.png")
    press(p, "b")
    press(p, "b")
    press(p, "select")
    press(p, "select")
    for _ in range(120):
        rows = screen_lines(p)
        if " ".join(row for row in rows[7:12] if row) == HEADLINE:
            break
        assert rows[17]=="A: Next B: Back",rows
        press(p, "down")
    else:
        raise AssertionError("Long headline was missing")
    assert rows[17] in ("A: Next B: Back","A: Close B: Back"),rows
    p.screen.image.save(out / "layout-long-headline.png")
    assert [bank(p, i) for i in range(4)] == before, "UI-only browsing changed SRAM"
    print(f"PASS: max-width fixture, 4 full slots, full cargo, gear, stats, long headline; "
          f"slot cursor {slot_frames}f, shipyard cursor {ship_frames}f, equipment cursor {gear_frames}f", flush=True)


def check_market_restrictions(p):
    press(p, "a", settle=1200)
    open_hub_option(p, "MARKET")
    original = bank(p)
    assert screen_lines(p)[16] == "Cargo bays reserved", screen_lines(p)
    press(p, "a")
    assert screen_lines(p)[16] == "Cargo bays reserved"
    press(p, "down")
    assert screen_lines(p)[16] == "Out of stock"
    press(p, "a")
    press(p, "down")
    assert screen_lines(p)[16] == "No local quote"
    press(p, "a")
    press(p, "right")
    press(p, "up")
    assert screen_lines(p)[16] == "None aboard"
    press(p, "a")
    assert bank(p) == original, "Blocked trade changed SRAM"
    press(p, "b")
    press(p, "select")
    press(p, "up")
    press(p, "up")
    assert screen_lines(p)[15].endswith("14")
    press(p, "a")  # clear reservation
    press(p, "b")
    press(p, "b")
    open_hub_option(p, "MARKET")
    press(p, "left")  # buy
    press(p, "down")
    press(p, "down")
    assert screen_lines(p)[16] == "Not enough credits", screen_lines(p)
    press(p, "a")
    press(p, "up")
    press(p, "up")
    press(p, "up")
    assert not screen_lines(p)[16] and screen_lines(p)[17] == "A: Quantity B: Back"
    press(p, "a")
    press(p, "select")
    assert screen_lines(p)[10] == "Quantity: 14 / 14"
    press(p, "a", settle=520)
    assert screen_lines(p)[16] == "Cargo hold full", screen_lines(p)
    press(p, "right")
    assert not screen_lines(p)[16] and screen_lines(p)[17] == "A: Quantity B: Back", screen_lines(p)
    print("PASS: market footer restrictions, reserve reset, no-op actions and full hold", flush=True)


def check_impossible_width(p):
    open_title_menu(p)
    press(p, "down")
    rows=screen_lines(p)
    assert rows[6]=="Day 65535 IMPOSSIBLE" and rows[3]==NAME, rows
    assert rows[5]=="Worth: 10000",rows
    assert rows[7]=="2. SHIP LOST" and rows[8]=="DEBTOR",rows
    assert rows[10]=="Worth: -99999999" and rows[11]=="Day 65535 IMPOSSIBLE",rows
    assert attributes(p)[7]==attributes(p)[10]==bytes([5])*20
    press(p,"b")
    press(p,"a",settle=1200)
    open_hub_option(p,"CAREER")
    rows=screen_lines(p)
    assert rows[5]=="Day 65535 IMPOSSIBLE" and rows[4]==NAME, rows
    initial=bank(p)
    press(p,"right")
    rows=screen_lines(p)
    for y in range(7,11):
        assert "5 / 4" in rows[y],rows
        assert attributes(p)[y]==bytes(10)+bytes([4])*10
    p.screen.image.save("build/smoke/career-effective-skills-impossible.png")
    press(p,"b");press(p,"b")
    assert bank(p)==initial
    print("PASS: full-width Impossible difficulty and maximum day counter; actual skill changes",flush=True)


def sale_colors(p,positive):
    assert all(bytes(p.memory[1,0x9800+32*y:0x9800+32*y+20])==bytes([1])*10+bytes([2])+bytes([6])*9 for y in (10,11))
    assert bytes(p.memory[1,0x9800+32*17:0x9800+32*17+20])==bytes([4])*20
    attrs=bytes(p.memory[1,0x9800+32*13:0x9800+32*13+20])
    assert attrs==bytes([7])*20,attrs
    colors=p.screen.image.convert("RGB").crop((0,104,160,112)).getcolors()
    if positive:
        assert any(g>r+30 and g>b+30 for _,(r,g,b) in colors),colors
    else:
        assert any(r>g+30 and r>b+30 for _,(r,g,b) in colors),colors

def check_sale_motion(p, reduced):
    """A rapid edit must replace the quote. Only a real sale gets the light."""
    if reduced:
        open_title_menu(p)
        for key in ("right", "a", "b"):
            press(p,key)
    press(p,"a",settle=1200)
    open_hub_option(p,"MARKET")
    press(p,"right")
    press(p,"a")
    p.button_press("up")
    p.tick(96)
    p.button_release("up")
    p.tick(40)
    assert screen_lines(p)[10:14]==["Quantity: 7 / 7","Total: 147","Basis: 103","Profit: 44"]
    press(p,"select",settle=6)
    assert screen_lines(p)[10]=="Quantity: 1 / 7"
    frames=[]
    for _ in range(44):
        p.tick(1,render=True)
        frames.append(p.screen.image.convert("RGB").tobytes())
    assert len(set(frames))==(1 if reduced else 4)
    assert len(set(frames[-10:]))==1
    for frame in frames:
        changed=[i//3 for i,(a,b) in enumerate(zip(frame,frames[-1])) if a!=b]
        assert all(120<=i%160 and 130<=i//160<134 for i in changed)
    # Hold through the entire transfer. A single sale must still finish
    # its cue and leave the market visible with the exact new credits.
    p.button_press("a")
    light=[]
    for frame in range(60):
        if frame==40:p.button_release("a")
        p.tick(1,render=True)
        light.append(bool(p.memory[0xff40]&2))
    assert (not any(light) if reduced else 18<=sum(light)<=23),light
    assert not light[-1] and screen_lines(p)[2]=="SELL  Cr:1021"
    print("PASS: held sale, exact reset, confined pulse and transfer light", reduced,flush=True)


def check_sale_preview(p):
    press(p,"a",settle=1200)
    open_hub_option(p,"MARKET")
    press(p,"right")
    original=bank(p)
    press(p,"a")
    rows=screen_lines(p)
    assert rows[10:14]==["Quantity: 1 / 7","Total: 21","Basis: 15","Profit: 6"],rows
    assert rows[7]=="Can sell: 7",rows
    sale_colors(p,True)
    p.screen.image.save("build/smoke/sale-profit-color.png")
    initial=tilemap(p)
    press(p,"select")
    rows=screen_lines(p)
    assert rows[10:14]==["Quantity: 7 / 7","Total: 147","Basis: 103","Profit: 44"],rows
    expanded=tilemap(p)
    sale_colors(p,True)
    assert all(initial[y]==expanded[y] for y in range(18) if y not in (10,11,12,13,16))
    press(p,"select")
    assert tilemap(p)==initial
    press(p,"b")
    assert bank(p)==original
    press(p,"down")
    press(p,"a")
    rows=screen_lines(p)
    assert rows[10:14]==["Quantity: 1 / 2","Total: 40","Basis: 101","Loss: 61"],rows
    sale_colors(p,False)
    p.screen.image.save("build/smoke/sale-loss-color.png")
    press(p,"a",settle=520)
    rows=screen_lines(p)
    assert rows[2]=="SELL  Cr:1040" and rows[5].split()[-1]=="1",rows
    press(p,"a")
    rows=screen_lines(p)
    assert rows[10:14]==["Quantity: 1 / 1","Total: 40","Basis: 100","Loss: 60"],rows
    print("PASS: actual sale basis, proportional rounding, profit/loss, max toggle and no-op cancel",flush=True)


def check_equipment_sale(p,out):
    press(p,"a",settle=1200)
    initial=bank(p)
    open_hub_option(p,"SHIPYARD")
    select_shipyard(p,"BUY EQUIPMENT")
    press(p,"down")
    rows=screen_lines(p)
    assert rows[4]=="Beam laser" and rows[5]=="Laser power: 25",rows
    assert rows[11]=="Free slots: 0/1" and rows[12]=="Fitted power: 25",rows
    expected=tilemap(p)
    attrs=tuple(bytes(p.memory[1,0x9800+y*32:0x9800+y*32+20]) for y in range(18))
    press(p,"up")
    frames=measure_move(p,"down",expected,12)
    assert tuple(bytes(p.memory[1,0x9800+y*32:0x9800+y*32+20]) for y in range(18))==attrs
    press(p,"select")
    assert screen_lines(p)[0]=="INSTALLED EQUIPMENT"
    assert screen_lines(p)[8]=="1 Energy 22/100",screen_lines(p)
    condition=bytes(p.memory[1,0x9800+8*32:0x9800+8*32+20])
    assert condition==bytes([5])*20,"Low installed shield charge must be red"
    p.screen.image.save(out/"installed-equipment-low-charge.png")
    press(p,"b")
    assert screen_lines(p)==rows and tilemap(p)==expected
    assert tuple(bytes(p.memory[1,0x9800+y*32:0x9800+y*32+20]) for y in range(18))==attrs
    print(f"Equipment full item redraw: {frames}f",flush=True)
    image=p.screen.image.convert("RGB")
    assert image.size==(160,144)
    assert len(set(image.crop((0,40,32,72)).getdata()))>=3
    for y in range(5,9):
        off=0x9800+32*y
        assert bytes(p.memory[0,off:off+4])==bytes(range(192+4*(y-5),196+4*(y-5)))
        assert bytes(p.memory[1,off:off+4])==bytes([6])*4
    image.save(out/"equipment-buy-comparison.png")
    check_shipyard_return(p, "buy equipment")
    select_shipyard(p,"SELL EQUIPMENT")
    rows=screen_lines(p)
    assert rows[4]=="Beam laser" and rows[11:13]==["Refund: 9375","After: 10375"],rows
    press(p,"a")
    assert screen_lines(p)[14:]==["Confirm sale?","Power 25>0","","A: Confirm B: Cancel"]
    press(p,"b")
    assert screen_lines(p)==rows
    press(p,"right")
    rows=screen_lines(p)
    assert rows[5]=="Shield max: 100" and rows[6]=="Charge: 22/100" and rows[8]=="22%",rows
    assert rows[11:13]==["Refund: 3750","After: 4750"] and rows[15]=="Shield 100>0",rows
    p.screen.image.save(out/"equipment-sell-quote.png")
    press(p,"right")
    rows=screen_lines(p)
    assert rows[15]=="CARGO TOO FULL" and rows[17]=="B: Back",rows
    press(p,"a")
    assert screen_lines(p)==rows and bank(p)==initial
    press(p,"select");press(p,"b")
    assert screen_lines(p)==rows
    press(p,"left");press(p,"left")
    press(p,"a");press(p,"a",settle=520)
    rows=screen_lines(p)
    assert rows[4]=="(empty slot)" and rows[10]=="Credits: 10375" and rows[14]=="DONE",rows
    assert bank(p)!=initial
    press(p,"b")
    rows=screen_lines(p)
    assert rows[3]=="Credits: 10375" and rows[15]=="DONE",rows
    press(p,"a")
    check_shipyard_return(p, "sell equipment")
    print("PASS: catalog power/slots, fitted inspection return, exact sale preview, blocked cargo bay sale, confirmed proceeds",flush=True)

def check_rare_transfers(p, out):
    press(p, "a", settle=1200)
    original = tuple(bank(p, i) for i in range(4))
    open_hub_option(p, "SHIPYARD")
    select_shipyard(p, "BUY SHIP")
    assert screen_lines(p)[1] == "Termite"
    press(p, "down")
    press(p, "a")
    rows = screen_lines(p)
    assert rows[1] == "Wasp        C35 F14" and rows[0] == "CONFIRM TRADE   L/R", rows
    assert rows[10:12] == ["Morgan's laser  KEEP","Lightning       KEEP"], rows
    assert rows[16] == "Cargo/rest gear sold", rows
    p.screen.image.save(out/"ship-rare-keep.png")
    press(p, "right")
    sell = screen_lines(p)
    assert all(row.endswith("SELL") for row in sell[10:12]) and sell[13] != rows[13], sell
    press(p, "left")
    assert screen_lines(p) == rows
    press(p, "b")
    press(p, "down")
    press(p, "a")
    forced = screen_lines(p)
    assert forced[1] == "Flea        C10 F20" and forced[0] == "CONFIRM TRADE", forced
    assert forced[16] == "Cargo/rest gear sold", forced
    assert all(row.endswith("NO SLOT") for row in forced[10:12]), forced
    p.screen.image.save(out/"ship-rare-no-slot.png")
    press(p, "b")
    assert tuple(bank(p, i) for i in range(4)) == original


def check_ship_quote(p, out, fixture):
    press(p,"a",settle=1200)
    original=tuple(bank(p,i) for i in range(4))
    open_hub_option(p,"SHIPYARD")
    select_shipyard(p,"BUY SHIP")
    rows=screen_lines(p)
    assert rows[0].startswith("SHOWROOM") and rows[1]=="Gnat",rows
    press(p,"down")
    rows=screen_lines(p)
    infested=fixture!="clean"
    assert rows[0].startswith("TRIBBLE CUT" if infested else "SHOWROOM"),rows
    assert rows[1].startswith("Firefly"),rows
    assert rows[1].endswith("Base 25%")==infested,rows
    assert attributes(p)[0]==bytes([4 if infested else 1])*20
    assert rows[13].startswith("Cost: "),rows
    quote=rows[13]
    if fixture=="debt":
        assert rows[15]=="REPAY DEBT FIRST",rows
    if infested:
        p.screen.image.save(out/f"ship-quote-{fixture}.png")
    def picture():
        return p.screen.image.convert("RGB").crop((0,16,160,80)).tobytes()
    art=picture()
    p.screen.image.save(out/f"ship-{fixture}-showroom.png")
    press(p,"select")
    details=screen_lines(p)
    assert details[0].startswith("COMPARE SHIPS") and details[13]==quote,details
    assert details[1]==rows[1] and picture()==art
    assert rows[10:13]==["Cargo 15>20","Fuel 14>17","Hull 100=100"],rows
    assert details[10].split()==["Laser","1=1","Shield","0>1"],details
    assert details[11].split()==["Gear","1=1","Crew","0=0"],details
    assert "Need T5" in details[12] and "At T7" in details[15],details
    p.screen.image.save(out/f"ship-{fixture}-details.png")
    press(p,"a")
    confirm=screen_lines(p)
    assert confirm[13]==quote and confirm[0].startswith("CONFIRM TRADE"),confirm
    assert confirm[1]==rows[1] and picture()==art
    assert confirm[12].split()==["Cash:","100000"],confirm
    if fixture=="debt":
        assert confirm[15:]==["REPAY DEBT FIRST","Trade unavailable","B: Cancel"],confirm
    else:
        assert confirm[14].split()==["After:",str(100000-int(quote.split()[1]))],confirm
        assert confirm[16:]==["Complete trade?","A: Confirm B: Cancel"],confirm
    p.screen.image.save(out/f"ship-{fixture}-confirm.png")
    press(p,"b")
    assert screen_lines(p)==details
    press(p,"select")
    assert screen_lines(p)==rows
    press(p,"a")
    assert screen_lines(p)==confirm and picture()==art
    press(p,"b")
    assert screen_lines(p)==rows
    press(p,"up")
    assert screen_lines(p)[0].startswith("SHOWROOM") and screen_lines(p)[1]=="Gnat"
    check_shipyard_return(p, "showroom")
    assert tuple(bank(p,i) for i in range(4))==original
    return int(quote.split()[1])

def check_named_bank(p,out,world):
    from emulator_bank_ui_test import check_hall, check_bank_heading
    press(p,"a",settle=1200)
    original=tuple(bank(p,i) for i in range(4))
    assert screen_lines(p)[1]==world,screen_lines(p)
    open_hub_option(p,"BANK")
    hall=check_hall(p,world)
    p.screen.image.save(out/f"bank-{world.lower()}.png")
    press(p,"up")
    assert screen_lines(p)[3]=="BORROW CREDITS"
    check_bank_heading(p,world,True)
    if world=="Frolix":p.screen.image.save(out/"bank-frolix-loan.png")
    press(p,"b")
    assert check_hall(p,world)==hall
    press(p,"right")
    assert screen_lines(p)[3]=="SHIP COVERAGE"
    check_bank_heading(p,world,True)
    if world=="Frolix":p.screen.image.save(out/"bank-frolix-coverage.png")
    press(p,"b");assert check_hall(p,world)==hall
    press(p,"b")
    assert screen_lines(p)[1]==world
    assert tuple(bank(p,i) for i in range(4))==original
    print(f"PASS: {world} Bank, exact name and badge on all finance screens, no duplicate label or SRAM writes",flush=True)

def main(rom, planner):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-ui-layout-") as temp:
        local = Path(temp) / "layout.gbc"
        shutil.copyfile(rom, local)
        raw = subprocess.check_output([str(planner.resolve()), "--ui-layout-extremes"])
        assert len(raw) == 32768
        # Identical valid records exercise the layout of all four populated
        # banks. Distinct player identity is covered by save-slots tests.
        local.with_suffix(".gbc.ram").write_bytes(raw[:8192] * 4)
        p = boot(local)
        try:
            check(p, out)
        finally:
            p.stop(save=False)
        for world in ("Frolix","Tarchannen"):
            local=Path(temp)/f"bank-{world.lower()}.gbc"
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()),f"--bank-{world.lower()}"]))
            p=boot(local)
            try:check_named_bank(p,out,world)
            finally:p.stop(save=False)
        restricted = Path(temp) / "market-restrictions.gbc"
        shutil.copyfile(rom, restricted)
        restricted.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()), "--market-restrictions"]))
        p = boot(restricted)
        try:
            check_market_restrictions(p)
        finally:
            p.stop(save=False)
        sale = Path(temp) / "sale-preview.gbc"
        shutil.copyfile(rom, sale)
        sale.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()), "--sale-preview"]))
        p=boot(sale)
        try:
            check_sale_preview(p)
        finally:
            p.stop(save=False)
        for reduced in (False,True):
            p=boot(sale)
            try:
                check_sale_motion(p,reduced)
            finally:
                p.stop(save=False)
        equipment = Path(temp) / "equipment-sale-preview.gbc"
        shutil.copyfile(rom,equipment)
        equipment.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--equipment-sale-preview"]))
        p=boot(equipment)
        try:check_equipment_sale(p,out)
        finally:p.stop(save=False)
        local = Path(temp) / "ship-rare.gbc"
        shutil.copyfile(rom, local)
        local.with_suffix(".gbc.ram").write_bytes(raw)
        p = boot(local)
        try:
            check_rare_transfers(p, out)
        finally:
            p.stop(save=False)
        quotes={}
        for name in ("clean","tribbles","debt"):
            local=Path(temp)/f"ship-quote-{name}.gbc"
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()),f"--ship-quote-{name}"]))
            p=boot(local)
            try:quotes[name]=check_ship_quote(p,out,name)
            finally:p.stop(save=False)
        # Original Gnat base 10000; 75% -> 25% increases cost by 5000.
        # Gear, trader discount, damage and fuel are identical.
        assert quotes["tribbles"]==quotes["clean"]+5000==quotes["debt"],quotes
        print("PASS: exact tribble hull penalty, debt warning, details and confirmation, no SRAM writes",flush=True)
        extreme = Path(temp) / "impossible-width.gbc"
        shutil.copyfile(rom, extreme)
        extreme.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()), "--ui-impossible-width"]))
        p = boot(extreme)
        try:
            check_impossible_width(p)
        finally:
            p.stop(save=False)


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
