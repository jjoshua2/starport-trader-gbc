#!/usr/bin/env python3
"""Drive the actual review game's menus and a genuine tutorial/market award."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_defeat_test import boot, press, screen_lines, open_title_menu, open_hub_option, title_state
from achievement_screen import (
    achievement_active, achievement_rows, tile_row, check_achievement_footer,
)
from emulator_defeat_test import read_console_span, glyph_address
from emulator_interrupted_save import cartridge, select_bank, BANK
from emulator_autosave_test import buy_available
from emulator_clock_policy import assert_speed

OUT = Path("build/achievement-ui")
OUT.mkdir(parents=True, exist_ok=True)


def expect(p, *labels):
    rows = achievement_rows(p) if achievement_active(p) else screen_lines(p)
    for label in labels:
        assert label in rows, (label, rows)


def snap(p, name):
    p.tick(1, render=True)
    p.screen.image.save(OUT / f"integrated-{name}.png")


def browser(p, count):
    open_title_menu(p)
    expect(p, "DOWN: RECORDS", "Then SELECT for", "Achievements")
    if not count:
        snap(p, "menu")
    press(p, "down")
    expect(p, "CAREER RANKINGS", "SEL: ACHIEVEMENTS")
    if not count:
        snap(p, "records")
    press(p, "select")
    expect(p, "ACHIEVEMENTS", f"Earned: {count}/64")


def leave_browser(p):
    press(p, "b")
    expect(p, "CAREER RANKINGS")
    press(p, "b")
    assert title_state(p) in ("empty", "active")


def filter_actions(p, name, earned):
    """Exercise actual blank and genuinely trained profiles using controls."""
    before = cartridge(p)
    check_achievement_footer(p, "Open")
    press(p, "a")
    expect(p, "Getting Started")
    for label, count in (("All",9), ("Unfinished",9-earned), ("Earned",earned), ("New",earned)):
        expect(p, f"{label} {1 if count else 0}/{count}", "Select: Filter")
        check_achievement_footer(p, "Info" if count else None)
        snap(p, f"{name}-{label.lower()}")
        pixels, maps = p.screen.image.tobytes(), visible_map(p,0,18)
        press(p, "a")
        if count:
            check_achievement_footer(p, None)
            expect(p, "ACHIEVEMENT")
            snap(p, f"{name}-{label.lower()}-detail")
            press(p, "b")
        else:
            expect(p, "No matching goals", "B Back")
            for key in ("up", "down", "left", "right"):
                press(p, key)
        assert visible_map(p,0,18) == maps and p.screen.image.tobytes() == pixels
        assert cartridge(p) == before, (name,label,"browser wrote SRAM")
        press(p, "select")
    # Select returns an empty New list to All and restores its usable action.
    check_achievement_footer(p, "Info")
    press(p, "b")
    check_achievement_footer(p, "Open")
    assert cartridge(p) == before, "browser changed a family profile"
    print(f"PASS: {name} All/Unfinished/Earned/New, exact native footer pixels, empty A no-op, detail return and all-four-bank isolation")


def practice(p):
    open_title_menu(p)
    press(p, "right")
    expect(p, "FLIGHT CONTROLS", "Down: Practice")
    press(p, "down")
    expect(p, "TRAINING PORT A")
    # The genuine controller's trade, flight, service, equipment, combat,
    # and simulated save actions. Retreat is a legitimate drill choice.
    for key in ("a", "a", "a", "a", "a", "a", "a", "right", "a", "a", "a", "a", "a", "a", "b", "start"):
        press(p, key, settle=90)
    expect(p, "DRILL COMPLETE", "No career changed.")


def visible_map(p, first, last):
    return tuple(bytes(p.memory[bank,0x9800+32*row:0x9814+32*row])
                 for bank in (0,1) for row in range(first,last))


def port_notice(p):
    return tile_row(p,0)[0]==96 and bytes(p.memory[1,0x9800:0x9814])==bytes([5])*20


def wait_notice(p):
    for _ in range(100):
        if port_notice(p):
            assert read_console_span(p,1,preview=True).strip()=="Open for Business"
            return
        p.tick(5)
    raise AssertionError(("no committed trade notification",screen_lines(p)))


def check_trade_notice(p):
    # A normal port purchase has a dirty-save countdown. Do not manufacture
    # a notification: await the real save and the next quiet safe frame.
    header=visible_map(p,0,3)
    scenery=visible_map(p,3,18)
    assert not port_notice(p)
    wait_notice(p)
    assert visible_map(p,3,18)==scenery, "banner damaged port art/controls"
    snap(p,"trade-unlock")
    # Normal direction input must still change the hub selection, after
    # restoring the header, without acknowledging the interrupted award.
    press(p,"down",settle=15)
    assert not port_notice(p) and visible_map(p,0,3)==header
    assert visible_map(p,3,18)!=scenery, "direction consumed by notification"
    scenery=visible_map(p,3,18)
    wait_notice(p)
    assert visible_map(p,3,18)==scenery
    p.tick(210)
    assert not port_notice(p) and visible_map(p,0,3)==header
    assert visible_map(p,3,18)==scenery
    p.tick(450)
    assert not port_notice(p), "acknowledged achievement replayed"
    snap(p,"restored-port")


def exploration(p, seen, visited_name=None):
    """Check actual chart tile/attribute packets, controls and read-only state."""
    # Settle unrelated arrival saves and any durable notification acknowledgment.
    p.tick(1200)
    open_hub_option(p, "GALAXY MAP")
    assert screen_lines(p)[2] == "GALAXY MAP SEL: View"
    route_target = screen_lines(p)[14]
    before = cartridge(p)
    press(p, "select")
    assert screen_lines(p)[2] == "TECH LEVEL SEL: View"
    press(p, "select")
    expect(p, "EXPLORE SEL:VIEW", f"Seen:{seen}/120 Left:{120-seen}", "A: Route B: Back")
    assert screen_lines(p)[14].startswith(route_target + " ")
    # Native shape distinctions and independently assigned range palettes.
    patterns = (
        "00000000000018001800000000000000", "00000000180024002400180000000000",
        "000000000018003c003c001800000000", "00000018002400420042002400180000",
        "000018183c3c7e7e7e7e3c3c18180000", "81814242000018181818000042428181",
        "8181424218183c3c3c3c181842428181")
    for tile, pattern in enumerate(patterns, 208):
        at = glyph_address(p, tile)
        assert bytes(p.memory[0,at:at+16]) == bytes.fromhex(pattern), tile
    assert [p.memory[0,0x9860+x] for x in (0,5,11,17)] == [211,210,212,213]
    assert [p.memory[1,0x9860+x] for x in (0,5,11,17)] == [2,2,3,4]
    kinds = set()
    for row in range(4,13):
        for x in range(1,19):
            addr = 0x9800+32*row+x
            tile,attr=p.memory[0,addr],p.memory[1,addr]
            assert tile in (0,208,209,210,211,212,213,214), (tile,row,x)
            assert attr == (0 if tile==0 else (1,1,2,2,3,4,4)[tile-208]), (tile,attr)
            kinds.add(tile)
    assert kinds & {213,214} and kinds & {212,214}, kinds
    if seen==1:
        assert 208 not in kinds and 210 not in kinds and screen_lines(p)[14].endswith(" NEW")
    if visited_name:
        for _ in range(120):
            if screen_lines(p)[14]==visited_name+" SEEN":break
            press(p,"down",settle=80)
        else:raise AssertionError((visited_name,screen_lines(p)))
        snap(p,"explore-visited")
        if screen_lines(p)[16]=="U/D All  L/R New":
            press(p,"right")
            assert screen_lines(p)[14].endswith(" NEW"),screen_lines(p)
    label=screen_lines(p)[14]
    if screen_lines(p)[16]=="U/D All  L/R New":
        assert label.endswith(" NEW"),label
        press(p,"right");assert screen_lines(p)[14].endswith(" NEW")
        press(p,"left");assert screen_lines(p)[14]==label,screen_lines(p)
    else:
        expect(p,"U/D All  No new")
        press(p,"right");press(p,"left");assert screen_lines(p)[14]==label,screen_lines(p)
    snap(p,"explore-"+str(seen))
    # START still changes scale and preserves the exploration selection.
    snapshot=visible_map(p,0,18)
    press(p,"start");assert p.memory[0xff40]&2
    press(p,"start");assert not p.memory[0xff40]&2 and visible_map(p,0,18)==snapshot
    press(p,"select");assert screen_lines(p)[2]=="GALAXY MAP SEL: View"
    press(p,"b");expect(p,"SELECT: PORT INFO")
    assert cartridge(p)==before,"exploration changed SRAM"
    print(f"PASS: native exploration chart, {seen}/120 count, reachable unvisited cycling, scale/view return and no writes")


def main(source, budget_save=None):
    with TemporaryDirectory(prefix="achievement-integrated-") as tmp:
        rom = Path(tmp) / "review.gbc"
        shutil.copyfile(source, rom)
        p = boot(rom)
        try:
            assert_speed(p)
            browser(p, 0)
            snap(p, "empty-profile")
            filter_actions(p, "empty-profile", 0)
            leave_browser(p)
            blank = cartridge(p)
            practice(p)
            expect(p, "* FLIGHT SCHOOL! *", "Achievement earned")
            snap(p, "flight-school")
            changed = [i for i, (a, b) in enumerate(zip(blank, cartridge(p))) if a != b]
            assert changed == [BANK - 3], changed
            press(p, "a"); press(p, "b")
            assert title_state(p) == "empty"
            browser(p, 1)
            filter_actions(p, "trained-profile", 1)
            press(p, "a"); press(p, "a")
            expect(p, "Flight School", "EARNED")
            snap(p, "earned-detail")
            press(p, "b"); press(p, "b")
            leave_browser(p)
            p.stop()
            p = boot(rom)
            assert title_state(p) == "empty"
            browser(p, 1); leave_browser(p)
            select_bank(p, 0, 1)
            browser(p, 0); leave_browser(p)
            select_bank(p, 1, 0)
            press(p, "start", settle=80)
            expect(p, "NEW COMMANDER", "Allocate 20 points")
            press(p, "a", settle=6000)
            expect(p, "Credits: 1000")
            assert_speed(p)
            exploration(p,1)
            open_hub_option(p, "MARKET")
            buy_available(p)
            press(p, "b", settle=40)
            check_trade_notice(p)
            open_hub_option(p, "CAREER")
            expect(p, "Left: Achievements")
            career = visible_map(p, 0, 18)
            press(p, "left")
            expect(p, "ACHIEVEMENTS", "Earned: 2/64")
            snap(p, "live-career")
            press(p, "a"); press(p, "down"); press(p, "down"); press(p, "a")
            expect(p, "Open for", "Business", "EARNED")
            snap(p, "real-trade")
            press(p, "b"); press(p, "b"); press(p, "b")
            expect(p, "COMMANDER CAREER")
            assert visible_map(p, 0, 18) == career
            snap(p, "career-return")
            press(p, "start", settle=1000)
            p.stop()
            p = boot(rom)
            assert title_state(p) == "active"
            assert_speed(p)
            browser(p, 2)
            if budget_save is not None:
                budget_save.write_bytes(cartridge(p))
            print("PASS: real title/career menu browser, empty-profile training, accepted market trade, selected-player isolation and cold resume")
        finally:
            p.stop(save=False)


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]) if len(sys.argv) > 2 else None)
