#!/usr/bin/env python3
"""Drive the actual review game's menus and a genuine tutorial/market award."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from emulator_defeat_test import boot, press, screen_lines, open_title_menu, open_hub_option, title_state
from achievement_screen import achievement_active, achievement_rows, tile_row
from emulator_defeat_test import read_console_span
from emulator_interrupted_save import cartridge, select_bank, BANK
from emulator_autosave_test import buy_available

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
    expect(p, "DOWN: RECORDS")
    press(p, "down")
    expect(p, "CAREER RANKINGS", "SEL: ACHIEVEMENTS")
    press(p, "select")
    expect(p, "ACHIEVEMENTS", f"Earned: {count}/64")


def leave_browser(p):
    press(p, "b")
    expect(p, "CAREER RANKINGS")
    press(p, "b")
    assert title_state(p) in ("empty", "active")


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


def main(source):
    with TemporaryDirectory(prefix="achievement-integrated-") as tmp:
        rom = Path(tmp) / "review.gbc"
        shutil.copyfile(source, rom)
        p = boot(rom)
        try:
            browser(p, 0)
            snap(p, "empty-profile")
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
            press(p, "start", settle=6000)
            expect(p, "Credits: 1000")
            open_hub_option(p, "MARKET")
            buy_available(p)
            press(p, "b", settle=40)
            check_trade_notice(p)
            open_hub_option(p, "CAREER")
            expect(p, "LEFT: ACHIEVEMENTS")
            press(p, "left")
            expect(p, "ACHIEVEMENTS", "Earned: 2/64")
            snap(p, "live-career")
            press(p, "a"); press(p, "down"); press(p, "down"); press(p, "a")
            expect(p, "Open for", "Business", "EARNED")
            snap(p, "real-trade")
            press(p, "b"); press(p, "b"); press(p, "b")
            expect(p, "COMMANDER CAREER")
            press(p, "start", settle=1000)
            p.stop()
            p = boot(rom)
            assert title_state(p) == "active"
            browser(p, 2)
            print("PASS: real title/career menu browser, empty-profile training, accepted market trade, selected-player isolation and cold resume")
        finally:
            p.stop(save=False)


if __name__ == "__main__":
    main(Path(sys.argv[1]))
