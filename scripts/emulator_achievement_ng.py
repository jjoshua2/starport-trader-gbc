#!/usr/bin/env python3
"""NG+ actual setup/retirement/rankings; prior moon wins are fixture evidence."""
import shutil
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from emulator_defeat_test import boot, press, screen_lines, open_title_menu, open_hub_option, title_state, glyph_address, read_console_span
from emulator_interrupted_save import select_bank, BANK, cartridge

OUT = Path('build/achievement-ui')
OUT.mkdir(parents=True, exist_ok=True)


def expect(p, *labels):
    rows = screen_lines(p)
    for label in labels:
        assert label in rows, (label, rows)
    return rows


def expect_footer(p, left, right):
    """Check exact BG0 cap art, both label spans and the full dark footer."""
    caps=bytes([60,60,102,102,219,219,219,219,195,195,219,219,90,90,60,60,
                60,60,70,70,219,219,199,199,219,219,219,219,70,70,60,60])
    row=bytes(p.memory[0,0x9a20:0x9a34])
    attrs=bytes(p.memory[1,0x9a20:0x9a34])
    assert attrs==bytes([7])*20,attrs
    assert row[0]==(95 if left else 0),row
    x=18-len(right)
    assert row[x]==96,row
    assert read_console_span(p,17,2,len(left))==left if left else 95 not in row
    assert read_console_span(p,17,x+2,len(right))==right,row
    for tile in (95,96):
        at=glyph_address(p,tile);i=(tile-95)*16
        assert bytes(p.memory[0,at:at+16])==caps[i:i+16],tile


def snap(p, label):
    p.tick(1, render=True)
    p.screen.image.save(OUT / f'ng-{label}.png')


def setup(p):
    open_title_menu(p)
    press(p, 'select')
    expect(p, 'NEW COMMANDER')


def rankings(p):
    open_title_menu(p)
    press(p, 'down')
    expect(p, 'CAREER RANKINGS')
    press(p, 'right')
    expect(p, 'NG+ RANKINGS', 'Selected player')


def main(source, fixture):
    initial=fixture.read_bytes()
    assert len(initial)==4*BANK
    with TemporaryDirectory(prefix='ng-setup-') as tmp:
        rom=Path(tmp)/'ng.gbc'
        shutil.copyfile(source,rom)
        Path(f'{rom}.ram').write_bytes(initial)
        p=boot(rom)
        try:
            select_bank(p,0,1)
            setup(p)
            expect(p,'Allocate 20 points','Left: 0')
            expect_footer(p,'Confirm','Back')
            untouched=cartridge(p)
            press(p,'left');expect(p,'Left: 1','Spend remaining pts')
            expect_footer(p,'','Back')
            press(p,'a');expect(p,'NEW COMMANDER','Left: 1')
            assert cartridge(p)==untouched, 'under-20 allocation changed SRAM'
            press(p,'right');expect(p,'Left: 0')
            press(p,'up');press(p,'right');press(p,'right')
            expect(p,'>LEVEL: HARD','Moon unlocks IMP.')
            snap(p,'locked')
            press(p,'b');rankings(p);expect(p,'1. EMPTY');press(p,'b');press(p,'b')
            select_bank(p,1,0)
            setup(p)
            expect(p,'NG+ 21 points max','Used: 20/21','Bonus pts optional')
            expect_footer(p,'Review','Back')
            snap(p,'optional')
            untouched=cartridge(p)
            press(p,'a')
            rows=expect(p,'UNUSED SKILL POINTS','Used: 20/21','1 point unused','Bonus points stay')
            expect_footer(p,'Continue','Edit')
            assert 'THE PURIST' not in rows
            press(p,'b');expect(p,'NEW COMMANDER','Used: 20/21')
            press(p,'up');press(p,'right');press(p,'right');expect(p,'>LEVEL: IMPOSSIBLE')
            # Holding START must never accept the confirmation implicitly.
            p.button_press('start');p.tick(120);p.button_release('start');p.tick(30)
            expect(p,'UNUSED SKILL POINTS','THE PURIST','Eligible: win on','Impossible with 20')
            expect_footer(p,'Continue','Edit')
            snap(p,'purist-confirm')
            press(p,'b');expect(p,'NEW COMMANDER','Used: 20/21','>LEVEL: IMPOSSIBLE')
            # Title shortcut must not bypass the same unused-points prompt.
            press(p,'b');open_title_menu(p);press(p,'start')
            expect(p,'UNUSED SKILL POINTS','THE PURIST')
            press(p,'a');expect(p,'START A NEW CAREER')
            press(p,'b');expect(p,'NEW COMMANDER','Used: 20/21','>LEVEL: IMPOSSIBLE')
            assert cartridge(p)==untouched, 'cancelled allocations changed SRAM'
            press(p,'down');press(p,'right');expect(p,'Used: 21/21')
            press(p,'up');expect(p,'>LEVEL: IMPOSSIBLE')
            expect_footer(p,'Confirm','Back')
            snap(p,'bonus')
            press(p,'a');expect(p,'START A NEW CAREER');press(p,'a',settle=6000)
            expect(p,'Credits: 1000','SELECT: PORT INFO')
            open_hub_option(p,'CAREER');press(p,'a');expect(p,'CONFIRM RETIREMENT')
            press(p,'a',settle=1200);expect(p,'CAREER COMPLETE')
            press(p,'b',settle=300);assert title_state(p)=='result',screen_lines(p)
            rankings(p);expect(p,'1. RETIRED','Impossible / 21 pts','2. EMPTY')
            snap(p,'rank')
            p.stop();p=boot(rom);rankings(p)
            expect(p,'1. RETIRED','Impossible / 21 pts','2. EMPTY')
            # Slot selector is global; all other career banks are untouched.
            assert cartridge(p)[BANK:]==initial[BANK:]
            print('PASS: NG+ minimum/optional allocation confirmation, Purist hint, 21-point Impossible creation, real retirement, separate rank and cold reboot')
        finally:
            p.stop(save=False)


def challenge(source, fixture):
    initial=fixture.read_bytes()
    with TemporaryDirectory(prefix='ng-challenge-') as tmp:
        rom=Path(tmp)/'challenge.gbc'
        shutil.copyfile(source,rom)
        Path(f'{rom}.ram').write_bytes(initial)
        p=boot(rom)
        try:
            setup(p)
            expect(p,'RULE: Classic','NG+ 21 points max')
            untouched=cartridge(p)
            # Set ordinary Impossible, then select Hard+. Its effective
            # level must be Hard and the Purist hint must not appear.
            press(p,'up');press(p,'right');press(p,'right')
            expect(p,'>LEVEL: IMPOSSIBLE')
            press(p,'up');press(p,'right')
            expect(p,'>RULE: Hard+','LEVEL: HARD')
            # One victory must not expose Impossible+ yet.
            press(p,'right');expect(p,'>RULE: Classic','LEVEL: IMPOSSIBLE')
            press(p,'right');expect(p,'>RULE: Hard+','LEVEL: HARD')
            expect_footer(p,'Review','Back')
            snap(p,'challenge-setup')
            press(p,'down');press(p,'right')
            expect(p,'>LEVEL: HARD','Fixed by challenge')
            press(p,'a');rows=expect(p,'CHALLENGE BRIEF','Hard+ / Discovery','Level: HARD','Rules last all run.')
            offered=rows[6];assert offered in ('WARZONE','TRADE EMBARGO','POLICE STATE'),rows
            expect_footer(p,'Continue','Edit');snap(p,'challenge-brief')
            p.button_press('start');p.tick(120);p.button_release('start');p.tick(30)
            expect(p,'CHALLENGE BRIEF',offered)
            press(p,'b');expect(p,'NEW COMMANDER','>LEVEL: HARD')
            press(p,'a');expect(p,'CHALLENGE BRIEF',offered)
            press(p,'a');rows=expect(p,'UNUSED SKILL POINTS','Bonus points stay');assert 'THE PURIST' not in rows
            press(p,'a');expect(p,'START A NEW CAREER')
            press(p,'b');expect(p,'NEW COMMANDER','>LEVEL: HARD')
            assert cartridge(p)==untouched,'cancelled challenge changed SRAM'
            press(p,'a');expect(p,'CHALLENGE BRIEF',offered)
            press(p,'a');expect(p,'UNUSED SKILL POINTS')
            press(p,'a');expect(p,'START A NEW CAREER')
            press(p,'a',settle=6000);expect(p,'Credits: 1000','SELECT: PORT INFO')
            assert cartridge(p)[BANK:]==initial[BANK:],'challenge modified another family profile'
            p.stop();p=boot(rom)
            press(p,'a',settle=1200);expect(p,'Credits: 1000','SELECT: PORT INFO')
            open_hub_option(p,'CAREER');press(p,'a');expect(p,'CONFIRM RETIREMENT')
            press(p,'a',settle=1200);expect(p,'CAREER COMPLETE')
            press(p,'b',settle=300);rankings(p)
            rank_label={'WARZONE':'Warzone','TRADE EMBARGO':'Embargo','POLICE STATE':'Police'}[offered]
            rows=expect(p,'1. RETIRED','Hard+ / 20 pts')
            assert any(row.startswith(rank_label+' / Day ') for row in rows),rows
            snap(p,'challenge-ranking')
            press(p,'b');press(p,'b');setup(p)
            press(p,'up');press(p,'up');press(p,'right');expect(p,'>RULE: Hard+')
            press(p,'right');expect(p,'>RULE: '+{'WARZONE':'Warzone','TRADE EMBARGO':'Trade Embargo','POLICE STATE':'Police State'}[offered])
            press(p,'a');expect(p,'CHALLENGE BRIEF',offered);press(p,'b');press(p,'left')
            press(p,'a');rows=expect(p,'CHALLENGE BRIEF','Hard+ / Discovery')
            assert rows[6]!=offered,rows
            print('PASS: actual Hard+ briefing, held START/cancel safety, immutable offer, saved scenario ranking, discovered choice and nonrepeating offer after cold reboot')
        finally:
            p.stop(save=False)


def impossible_plus(source, fixture):
    """Two seeded wins; all new selection, retirement and reload use controls."""
    initial=fixture.read_bytes()
    with TemporaryDirectory(prefix='ng-impossible-plus-') as tmp:
        rom=Path(tmp)/'impossible-plus.gbc'
        shutil.copyfile(source,rom)
        Path(f'{rom}.ram').write_bytes(initial)
        p=boot(rom)
        try:
            select_bank(p,0,2)
            press(p,'down');classic_board=expect(p,'CAREER RANKINGS')
            press(p,'right');expect(p,'NG+ RANKINGS','1. EMPTY')
            press(p,'b');press(p,'b');setup(p)
            expect(p,'NG+ 22 points max','Used: 20/22','RULE: Classic')
            untouched=cartridge(p)
            press(p,'up');press(p,'up');press(p,'right');expect(p,'>RULE: Hard+')
            press(p,'right');expect(p,'>RULE: Impossible+','LEVEL: IMPOSSIBLE')
            expect_footer(p,'Review','Back');snap(p,'impossible-plus-setup')
            press(p,'down');press(p,'left')
            expect(p,'>LEVEL: IMPOSSIBLE','Fixed by challenge')
            press(p,'a');expect(p,'CHALLENGE BRIEF','Impossible+','IMPOSSIBLE+',
                                'Level: IMPOSSIBLE','Rules last all run.')
            expect_footer(p,'Continue','Edit');snap(p,'impossible-plus-brief')
            press(p,'a');rows=expect(p,'UNUSED SKILL POINTS','Used: 20/22','2 points unused','Bonus points stay')
            assert 'THE PURIST' not in rows,rows
            press(p,'b');expect(p,'NEW COMMANDER','Used: 20/22')
            assert cartridge(p)==untouched,'cancelled Impossible+ changed SRAM'
            # Spend both optional points; no unused-points dialog should follow.
            press(p,'down');press(p,'right');press(p,'right')
            expect(p,'Used: 22/22','All points assigned')
            expect_footer(p,'Review','Back');snap(p,'impossible-plus-full')
            press(p,'a');expect(p,'CHALLENGE BRIEF','IMPOSSIBLE+')
            press(p,'a');expect(p,'START A NEW CAREER','career in slot 3?')
            press(p,'a',settle=6000);expect(p,'Credits: 1000','SELECT: PORT INFO')
            p.stop();p=boot(rom)
            press(p,'a',settle=1200);expect(p,'Credits: 1000','SELECT: PORT INFO')
            open_hub_option(p,'CAREER');press(p,'a');expect(p,'CONFIRM RETIREMENT')
            press(p,'a',settle=1200);expect(p,'CAREER COMPLETE')
            press(p,'b',settle=300);rankings(p)
            expect(p,'1. RETIRED','Impossible+ / 22 pts','2. EMPTY')
            snap(p,'impossible-plus-ranking')
            press(p,'b');assert screen_lines(p)==classic_board,screen_lines(p)
            p.stop();p=boot(rom);rankings(p)
            expect(p,'1. RETIRED','Impossible+ / 22 pts','2. EMPTY')
            after=cartridge(p)
            assert after[:2*BANK]==untouched[:2*BANK] and after[3*BANK:]==untouched[3*BANK:], 'Impossible+ changed another profile'
            print('PASS: two-win Impossible+ unlock, forced level, cancellation, full 22-point start, cold resume and isolated separate ranking')
        finally:
            p.stop(save=False)


if __name__=='__main__':
    main(Path(sys.argv[1]),Path(sys.argv[2]))
    challenge(Path(sys.argv[1]),Path(sys.argv[2]))
    impossible_plus(Path(sys.argv[1]),Path(sys.argv[2]))
