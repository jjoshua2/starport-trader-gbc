#!/usr/bin/env python3
"""Real-ROM optional Flight Academy practice, including four-bank isolation."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys

from emulator_defeat_test import open_title_menu, title_state
from emulator_defeat_test import boot, press, screen_lines, open_hub_option, check_story_frame, check_story_heading, save_and_exit_port
from emulator_interrupted_save import cartridge, select_bank, newest, stride, HEADER, BANK
from emulator_defeat_test import graphical_footer
from emulator_trade_panel_review import luminance

GUIDE_TITLES = ("1. PLAN A TRADE", "2. TRADE & TRAVEL", "3. COMBAT BASICS",
                "4. AUTO COMBAT", "5. SAVE & EXIT")

def expect(p, *labels):
    rows = screen_lines(p)
    for label in labels:
        assert label in rows, (label, rows)


def snap(p, name):
    p.tick(1, render=True)
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    p.screen.image.save(out / f"academy-{name}.png")


def attrs(p, row):
    return bytes(p.memory[1,0x9800+32*row:0x9800+32*row+20])


def check_action_footer(p,label,slot=7):
    p.tick(1,render=True)
    assert graphical_footer(p)==label,(label,screen_lines(p))
    assert attrs(p,17)==bytes([slot])*20
    tiles=bytes(p.memory[0,0x9800+32*17:0x9800+32*17+20])
    right=18-len(label.rsplit("B: ",1)[1])
    assert tiles[right:right+2]==bytes([96,0]),(label,tiles)
    if label.startswith("A: "):assert tiles[:2]==bytes([95,0])
    else:assert 95 not in tiles
    colors=p.screen.image.convert("RGB").crop((0,136,160,144)).getcolors()
    assert len(colors)==2,(label,colors)
    lo,hi=sorted(luminance(rgb) for _,rgb in colors)
    assert (hi+.05)/(lo+.05)>=12.0,(label,colors)


def check_guide_art(p, lesson):
    p.tick(1, render=True)
    assert attrs(p,0)==bytes([1])*20
    check_action_footer(p,"A: Toggle B: Back" if not lesson else
                        "A: Done B: Back" if lesson==5 else "A: Next B: Back",3)
    expected=bytearray(20)
    image=p.screen.image.convert("RGB")
    emblems=[]
    for i in range(5):
        x=1+4*i
        expected[x:x+2]=bytes([15 if lesson==i+1 else 14])*2
        emblem=image.crop((x*8,8,(x+2)*8,16))
        assert len(emblem.getcolors())>=3, (lesson,i,emblem.getcolors())
        emblems.append(emblem.tobytes())
    assert attrs(p,1)==bytes(expected), (lesson,attrs(p,1))
    assert len(set(emblems))==5
    assert max(image.getpixel((151,4*8+7)))<100, "Guide body should be dark"
    if lesson:
        check_story_heading(p,2,GUIDE_TITLES[lesson-1])
        assert attrs(p,3)==bytes([2])*20
        check_story_frame(p,4,15,16)
        assert all(attrs(p,y)[1:19]==bytes(18) for y in range(4,16))
    else:
        assert attrs(p,4)==bytes([2])*6+bytes([12])*2+bytes(12), "Story frame leaked onto settings"
    return emblems


def check_panel(p, row):
    p.tick(1, render=True)
    assert set(attrs(p,row))==set(attrs(p,row+1))=={10,12}
    art=p.screen.image.convert("RGB").crop((0,row*8,160,(row+2)*8))
    for x in (0,112):
        assert len(art.crop((x,0,x+48,16)).getcolors())>=3
    assert len(art.getcolors())>=6, (row,art.getcolors())
    return art.tobytes()


def check(p, before, *, integrated=False, token_slot=None, capture=snap):
    """Play every drill stage; only an explicitly expected journal token may change.

    The integrated caller supplies its selected slot when this is a first
    completion. Durable-profile replays and ordinary drills supply no slot.
    Capture callbacks also let the focused Academy test inspect the entire
    live game at each stage without changing the fixture or controller.
    """
    header = "SIMULATED CAREER" if integrated else "SIMULATION - NO SAVE"
    press(p, "down")
    expect(p, "FLIGHT DRILL 1/6", header, "TRAINING PORT A")
    if integrated:
        expect(p, "Only Flight School", "uses real storage.")
    p.button_press("start");p.tick(210);p.button_release("start");p.tick(30)
    expect(p,header,"TRAINING PORT A")
    assert cartridge(p)==before,"Held START in simulation wrote real career"
    assert attrs(p,2)==bytes([1])*20
    check_action_footer(p,"A: Market B: Exit")
    dock=check_panel(p,9)
    capture(p, "01-port")
    press(p, "left")
    expect(p, "BUY MARKET")
    check_action_footer(p,"A: Quantity B: Back")
    water=check_panel(p,11)
    assert dock!=water
    capture(p,"market-panel")
    press(p, "a")
    expect(p, "BUY WATER", "Quantity: 1/5", "Total: 20 cr")
    check_action_footer(p,"A: Buy B: Cancel")
    press(p, "right")
    expect(p, "Quantity: 5/5", "Total: 100 cr")
    press(p, "b")
    expect(p, "BUY MARKET", "Credits: 3000", "Water: 0/5 bays")
    press(p, "a")
    p.button_press("up")
    p.tick(55)
    p.button_release("up")
    p.tick(20)
    expect(p, "Quantity: 5/5")
    press(p, "select")
    expect(p, "Quantity: 1/5")
    press(p, "select")
    expect(p, "Quantity: 5/5")
    check_panel(p,15)
    capture(p, "02-buy")
    press(p, "a")
    expect(p, "Credits: 2900", "Water: 5/5 bays")
    check_action_footer(p,"A: Map B: Exit")
    capture(p, "depart-port")
    press(p, "right")
    expect(p, "TRAINING NAVIGATOR", "Fuel range: 10 pc", "Distant     17 OUT")
    check_action_footer(p,"A: Route B: Back")
    route=check_panel(p,5)
    assert route not in (dock,water)
    capture(p, "03-route")
    press(p, "down")
    press(p, "a")
    expect(p, "WARP TO CINDER", "Fuel left: 1 pc")
    check_action_footer(p,"A: Warp B: Cancel")
    capture(p,"warp-confirm")
    press(p, "b")
    expect(p, "TRAINING NAVIGATOR", "Fuel range: 10 pc")
    press(p, "up")
    press(p, "a")
    expect(p, "WARP TO BOREAL", "Fuel left: 4 pc")
    assert check_panel(p,9)==route
    capture(p,"warp-boreal")
    press(p, "a")
    expect(p, "TRAINING PORT B")
    check_action_footer(p,"A: Market B: Exit")
    capture(p, "arrived-port")
    press(p, "left")
    expect(p, "BUY MARKET")
    check_action_footer(p,"B: Back")
    expect(p, "Sell all your Water.", "Right: Open Sell tab")
    assert sum("Right:" in row for row in screen_lines(p)) == 1
    press(p, "a")
    expect(p, "BUY MARKET", "Water: 5/5 bays", "Credits: 2900")
    capture(p, "arrived-buy")
    press(p, "right")
    expect(p, "SELL MARKET", "Left: Open Buy tab", "Sell all your Water.", "Water: 5/5 bays")
    check_action_footer(p,"A: Quantity B: Back")
    press(p, "left")
    expect(p, "BUY MARKET", "Right: Open Sell tab")
    press(p, "right")
    capture(p, "sell-market")
    press(p, "a")
    expect(p, "SELL WATER", "Quantity: 1/5", "Profit: +15 cr")
    check_action_footer(p,"A: Sell B: Cancel")
    press(p, "a")
    expect(p, "SELL MARKET", "Credits: 2935", "Water: 4/5 bays", "Sell all your Water.")
    press(p, "a")
    press(p, "select")
    expect(p, "Quantity: 4/4", "Profit: +60 cr")
    check_panel(p,15)
    capture(p, "04-sale")
    press(p, "a")
    expect(p, "SERVICE SHIP", "Credits: 3075", "Fuel: 4/14", "Hull: 80/100", "Total: 40 cr")
    check_action_footer(p,"A: Service B: Exit")
    check_panel(p,13)
    capture(p, "05-service")
    press(p, "a")
    expect(p, "Credits: 3035", "Fuel: 14/14", "Hull: 100/100", "Service complete.")
    check_action_footer(p,"A: Next B: Exit")
    capture(p,"service-complete")
    press(p, "a")
    expect(p, "SHIPYARD EQUIPMENT")
    check_action_footer(p,"A: Select B: Exit")
    capture(p,"equipment-market")
    press(p, "a")
    expect(p, "BUY PULSE LASER?", "Left: 1035 cr")
    check_action_footer(p,"A: Buy B: Cancel")
    laser=check_panel(p,10)
    assert laser not in (dock,water,route)
    capture(p,"laser-panel")
    press(p, "b")
    expect(p, "SHIPYARD EQUIPMENT", "Credits: 3035")
    press(p, "a")
    press(p, "a")
    expect(p, "PRACTICE CONTACT", "Win in 50 rounds.")
    check_action_footer(p,"A: Attack B: Retreat")
    press(p, "down")
    expect(p, "> Retreat")
    check_action_footer(p,"A: Retreat B: Retreat")
    press(p, "up")
    expect(p, "> Attack")
    drone=check_panel(p,5)
    assert drone not in (dock,water,route,laser)
    capture(p, "06-manual")
    press(p, "a")
    expect(p, "AUTO PAUSED", "Round: 01/50", "Win at round 50.", "Select: Auto attack")
    check_action_footer(p,"A: Attack B: Retreat")
    expect(p, "A: One round only")
    expect(p, "During auto attack", "Hold Right for Fast", "Let go for Medium")
    capture(p,"one-manual-round")
    press(p, "select", settle=8)
    # Observe actual revealed rounds, not a fixed screenshot delay.
    def current():
        field = screen_lines(p)[4]
        assert field.startswith("Round: ") and field.endswith("/50") and len(field)==12, field
        return int(field[7:9])
    def next_round():
        old = current()
        for frame in range(1, 61):
            p.tick(1, render=False)
            if current() != old:
                assert current() == old+1
                return frame
        raise AssertionError("Practice round did not advance")
    p.tick(6)
    expect(p, "AUTO ATTACK", "Speed: Medium", "Hold Right for Fast")
    expect(p, "Any other button", "pauses auto attack.")
    check_action_footer(p,"B: Stop")
    p.button_press("right")
    next_round()
    expect(p, "Speed: Fast", "Let go for Medium")
    fast = next_round()
    p.button_release("right")
    medium = next_round()
    assert 11 <= fast <= 18 and 25 <= medium <= 35, (fast, medium)
    expect(p, "Speed: Medium", "Hold Right for Fast")
    capture(p, "07-auto")
    # A new B edge while Right remains held wins over the speed override.
    p.button_press("right")
    p.tick(1)
    before_stop=current()
    p.button_press("b")
    p.tick(2)
    p.button_release("b")
    p.button_release("right")
    p.tick(120)
    expect(p, "AUTO PAUSED", f"Round: {before_stop:02d}/50")
    capture(p, "08-paused")
    # Other controller tests cover immediate retreat. Finish this run by
    # attacking, with a real stop and restart partway through the exercise.
    press(p, "select", settle=12)
    p.button_press("right")
    p.tick(50*14+60, render=False)
    p.button_release("right")
    p.tick(15)
    expect(p, "FLIGHT DRILL 6/6", "Drone defeated!", "Round: 50/50")
    assert attrs(p,5)==bytes([3])*20
    capture(p, "drone-defeated")
    expect(p, "SAFE AT PORT", "Credits: 1035")
    expect(p, "Port: Tap Start to", "save a real career.", "Start: Save (sim)")
    if integrated:
        expect(p, "Only Flight School", "uses real storage.")
    else:
        expect(p, "Practice never", "writes cartridge.")
    check_action_footer(p,"B: Exit")
    save=check_panel(p,12)
    assert save not in (dock,water,route,laser,drone)
    capture(p,"save-simulation")
    assert cartridge(p)==before,"Practice wrote before simulated save/completion"
    press(p, "start")
    expect(p, "DRILL COMPLETE", "No career changed.")
    check_action_footer(p,"A: Done B: Back")
    assert check_panel(p,3)==save
    capture(p, "09-done")
    expected=bytearray(before)
    if token_slot is not None:
        assert integrated
        expected[token_slot*BANK+BANK-3]=0xa5
        expect(p,"Achievement earned")
    assert cartridge(p)==bytes(expected), "Practice changed more than its permitted journal token"
    press(p, "a")
    print(f"PASS: practice completed; fast/medium revealed round periods {fast}/{medium} frames")
    return {"fast_frames":fast,"medium_frames":medium,
            "token_slot":token_slot}


def main(build_rom):
    with TemporaryDirectory(prefix="starport-flight-drill-") as tmp:
        rom=Path(tmp)/"drill.gbc"
        shutil.copyfile(build_rom,rom)
        p=boot(rom)
        try:
            blank=cartridge(p)
            open_title_menu(p)
            press(p,"right")
            expect(p,"FLIGHT CONTROLS","Down: Practice")
            muted=check_guide_art(p,0)
            snap(p,"controls-panel")
            # Both advertised ways to leave credits are navigation only.
            press(p,"start")
            expect(p,"CREDITS & LICENSE","Left: Back")
            check_action_footer(p,"B: Back",3)
            snap(p,"credits-panel")
            press(p,"left")
            expect(p,"FLIGHT CONTROLS")
            assert cartridge(p)==blank
            press(p,"down")
            press(p,"b")
            expect(p,"FLIGHT CONTROLS")
            press(p,"right")
            for lesson,label in enumerate(GUIDE_TITLES,1):
                expect(p,f"FLIGHT ACADEMY {lesson}/5",label,"Left/Right: Pages")
                icons=check_guide_art(p,lesson)
                assert all((a!=b)==(i==lesson-1) for i,(a,b) in enumerate(zip(icons,muted)))
                if lesson==2:
                    expect(p,"Debt interest: 10%","per ordinary warp.")
                    press(p,"left")
                    expect(p,"FLIGHT ACADEMY 1/5")
                    press(p,"right")
                    expect(p,"FLIGHT ACADEMY 2/5")
                snap(p,f"guide-{lesson}")
                press(p,"a")
            assert cartridge(p)==blank, "Skipping/reading training touched blank cartridge"
            # Four distinct actual saves (seeds and names can be default).
            for slot in range(4):
                if slot:select_bank(p,slot-1,slot)
                press(p,"start",settle=1000)
                expect(p,"Credits: 1000")
                save_and_exit_port(p,settle=1000)
                assert title_state(p)=="active",screen_lines(p)
            before=cartridge(p)
            assert all(before[n*8192:n*8192+4]==b"STG1" for n in range(4))
            open_title_menu(p)
            press(p,"right")
            check(p,before)
            expect(p,"FLIGHT CONTROLS")
            press(p,"b")
            assert cartridge(p)==before
            # Run from a live career's lesson with reduced motion enabled.
            press(p,"right")
            press(p,"a")
            expect(p,"Reduced motion: ON")
            press(p,"b")
            press(p,"a",settle=1000)
            expect(p,"Credits: 1000")
            press(p,"start",settle=1000)
            press(p,"select")
            press(p,"up")
            press(p,"select")
            expect(p,"COMBAT OPTIONS")
            assert attrs(p,0)==bytes([1])*20 and attrs(p,4)==bytes([1])*20
            press(p,"down")
            assert attrs(p,4)==bytes(20) and attrs(p,5)==bytes([1])*20
            press(p,"up")
            snap(p,"combat-settings")
            press(p,"select")
            expect(p,"FLIGHT ACADEMY 4/5")
            before_live=cartridge(p)
            check(p,before_live)
            expect(p,"FLIGHT ACADEMY 4/5")
            for _ in range(4):press(p,"b")
            expect(p,"Credits: 1000")
            assert cartridge(p)==before_live,"Live career or cartridge metadata changed"
            # Serialize the live game again: compare complete payload, not
            # merely unchanged SRAM or displayed credits. CRC/sequence differ.
            def payload(raw):
                bank=raw[3*BANK:4*BANK]
                size=stride(bank)
                slot,_=newest(bank,size)
                return bank[slot*size+HEADER:(slot+1)*size]
            press(p,"start",settle=1000)
            before_pending=cartridge(p)
            assert payload(before_pending)==payload(before_live),"Live career state or RNG changed during practice"
            assert before_pending[:3*BANK]==before_live[:3*BANK]
            # An actual pending transaction must neither be committed by
            # practice nor discarded; normal idle saving resumes on exit.
            open_hub_option(p,"BANK")
            press(p,"a",settle=24)
            press(p,"b",settle=24)
            expect(p,"Credits: 1500")
            for button in ("select","up","select","select","down"):
                press(p,button,settle=24)
            expect(p,"SIMULATION - NO SAVE")
            assert cartridge(p)==before_pending
            p.tick(600,render=False)
            assert cartridge(p)==before_pending,"Existing pending transaction committed during drill"
            press(p,"b",settle=24)
            expect(p,"FLIGHT ACADEMY 4/5")
            p.tick(450,render=False)
            after_pending=cartridge(p)
            assert payload(after_pending)!=payload(before_pending),"Pending port save did not resume"
            assert after_pending[:3*BANK]==before_pending[:3*BANK]
            for _ in range(4):press(p,"b")
            expect(p,"Credits: 1500")
            save_and_exit_port(p,settle=1000)
            p.stop()
            p=boot(rom)
            assert title_state(p)=="active",screen_lines(p)
            press(p,"a",settle=1000)
            expect(p,"Credits: 1500")
        finally:
            p.stop(save=False)
    print("PASS: skip/replay, four-bank isolation, live-career return, reduced motion, cold resume")


if __name__=="__main__":
    main(Path(sys.argv[1]))
