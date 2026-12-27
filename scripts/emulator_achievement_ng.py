#!/usr/bin/env python3
"""NG+ actual setup/retirement/rankings; prior moon wins are fixture evidence."""
import shutil
import sys
import re
from pathlib import Path
from tempfile import TemporaryDirectory
from emulator_defeat_test import boot, press, screen_lines, open_title_menu, open_hub_option, title_state, glyph_address, read_console_span
from emulator_defeat_test import check_port_notice, wait_port_notice
from emulator_interrupted_save import select_bank, BANK, bank, capture, cartridge, stride, newest
from emulator_achievement_integrated import port_notice, visible_map
from achievement_screen import achievement_rows
from build_briefings import encode
from profile_startup import symbols
from emulator_port_test import GOVERNMENT_NAMES, assert_port_instruments

OUT = Path('build/achievement-ui')
OUT.mkdir(parents=True, exist_ok=True)


def expect(p, *labels):
    rows = screen_lines(p)
    for label in labels:
        assert label in rows, (label, rows)
    return rows


def expect_footer(p, left, right, secondary=''):
    """Check exact BG0 cap art, both label spans and the full dark footer."""
    caps=bytes([60,60,102,102,219,219,219,219,195,195,219,219,90,90,60,60,
                60,60,70,70,219,219,199,199,219,219,219,219,70,70,60,60])
    row=bytes(p.memory[0,0x9a20:0x9a34])
    attrs=bytes(p.memory[1,0x9a20:0x9a34])
    assert attrs==bytes([7])*20,attrs
    if secondary:
        assert not left and read_console_span(p,17,0,len(secondary))==secondary,row
    else:
        assert row[0]==(95 if left else 0),row
    x=18-len(right)
    assert row[x]==96,row
    assert read_console_span(p,17,2,len(left))==left if left else 95 not in row
    assert read_console_span(p,17,x+2,len(right))==right,row
    end=max(len(secondary),len(left)+2 if left else 0)
    assert end<=x and row[end:x]==bytes(x-end),row
    for tile in (95,96):
        at=glyph_address(p,tile);i=(tile-95)*16
        assert bytes(p.memory[0,at:at+16])==caps[i:i+16],tile


def snap(p, label):
    p.tick(1, render=True)
    p.screen.image.save(OUT / f'ng-{label}.png')


def setup(p):
    open_title_menu(p)
    press(p, 'select')
    if '> NEW GAME+' in screen_lines(p):
        press(p,'a')
        expect(p,'>FRONTIER: On')
        press(p,'left')
        expect(p,'>FRONTIER: Off')
        press(p,'down')
    expect(p, 'NEW COMMANDER')


def rankings(p):
    open_title_menu(p)
    press(p, 'down')
    expect(p, 'CAREER RANKINGS')
    expect_footer(p, '', 'Back', secondary='Right: NG+')
    snap(p, 'classic-rank')
    press(p, 'right')
    rows=expect(p, 'NG+ RANKINGS')
    assert re.fullmatch(r'Selected player [1-4]',rows[1]),rows
    expect_footer(p, '', 'Back')


def mural(p, index):
    data, attrs = encode(index)
    start = glyph_address(p, 0)
    assert bytes(p.memory[1, start:start+1920]) == data, index
    for y in range(6):
        offset = 0x9820 + y*32
        assert bytes(p.memory[0, offset:offset+20]) == bytes(range(y*20, y*20+20)), (index,y)
        assert bytes(p.memory[1, offset:offset+20]) == attrs[y*20:y*20+20], (index,y)
    assert p.memory[0xff4f] & 1 == 0, "VBK not restored"


def gallery(source, fixture):
    """Inspect every illustration via real input with a disposable unlocked history."""
    with TemporaryDirectory(prefix='ng-art-') as tmp:
        rom=Path(tmp)/'brief.gbc'
        shutil.copyfile(source,rom)
        shutil.copyfile(fixture,Path(f'{rom}.ram'))
        p=boot(rom)
        try:
            select_bank(p,0,2)
            setup(p)
            untouched=cartridge(p)
            press(p,'up');press(p,'up')
            before=expect(p,'>LEVEL: NORMAL','Select: Level guide')
            press(p,'select')
            for i,title in enumerate(('NORMAL','HARD','IMPOSSIBLE','BEGINNER','EASY')):
                scene=(i+2)%5
                expect(p,title,'NG+ BASE DIFFICULTY')
                expect_footer(p,'Next','Back')
                mural(p,scene)
                snap(p,'guide-'+title.lower())
                press(p,'a')
            press(p,'left');expect(p,'EASY')
            press(p,'right');expect(p,'NORMAL')
            press(p,'b')
            assert screen_lines(p)==before
            press(p,'up');press(p,'right');press(p,'a')
            expect(p,'HARD+ / REPLAY')
            snap(p,'replay')
            press(p,'b');press(p,'right')
            for i,(rule,title) in enumerate((('Warzone','WARZONE'),('Trade Embargo','TRADE EMBARGO'),
                                             ('Police State','POLICE STATE'),('Wormhole Net','WORMHOLE NETWORK'))):
                press(p,'right')
                before=expect(p,'>RULE: '+rule,'LEVEL: NORMAL')
                press(p,'a')
                expect(p,title,'CHALLENGE BRIEF')
                mural(p,5+i)
                expect_footer(p,'Continue','Edit')
                snap(p,'rule-'+rule.lower().replace(' ','-'))
                press(p,'b')
                assert screen_lines(p)==before
            assert cartridge(p)==untouched,'viewing guide or rule cards changed SRAM'
            print('PASS: all Classic and unlocked scenario cards, exact native art, navigation and SRAM')
        finally:
            p.stop(save=False)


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
            expect(p,'Allocate 20 points','Used: 20/20 Left: 0')
            expect_footer(p,'Confirm','Back')
            untouched=cartridge(p)
            press(p,'left');expect(p,'Used: 19/20 Left: 1','Assign at least 20')
            expect_footer(p,'','Back')
            press(p,'a');expect(p,'NEW COMMANDER','Used: 19/20 Left: 1')
            assert cartridge(p)==untouched, 'under-20 allocation changed SRAM'
            press(p,'right');expect(p,'Used: 20/20 Left: 0')
            press(p,'up');press(p,'right');press(p,'right')
            expect(p,'>LEVEL: HARD','Moon unlocks IMP.')
            snap(p,'locked')
            press(p,'select');press(p,'right')
            expect(p,'IMPOSSIBLE','WIN A MOON TO UNLOCK')
            press(p,'start');expect(p,'IMPOSSIBLE')
            press(p,'b');press(p,'right');expect(p,'>LEVEL: HARD')
            assert cartridge(p)==untouched, 'locked preview changed SRAM'
            press(p,'b');rankings(p);expect(p,'1. EMPTY');press(p,'b');press(p,'b')
            select_bank(p,1,0)
            setup(p)
            expect(p,'NG+ 21 points max','Used: 20/21 Left: 1','Bonus pts optional')
            expect_footer(p,'Review','Back')
            snap(p,'optional')
            untouched=cartridge(p)
            press(p,'a')
            rows=expect(p,'UNUSED SKILL POINTS','Used: 20/21','1 point unused','Bonus points stay')
            expect_footer(p,'Continue','Edit')
            assert 'THE PURIST' not in rows
            press(p,'b');expect(p,'NEW COMMANDER','Used: 20/21 Left: 1')
            press(p,'up');press(p,'up');press(p,'right');press(p,'right');expect(p,'>LEVEL: IMPOSSIBLE')
            # Holding START must never accept the confirmation implicitly.
            p.button_press('start');p.tick(120);p.button_release('start');p.tick(30)
            expect(p,'UNUSED SKILL POINTS','THE PURIST','Eligible: win on','Impossible with 20')
            expect_footer(p,'Continue','Edit')
            snap(p,'purist-confirm')
            press(p,'b');expect(p,'NEW COMMANDER','Used: 20/21 Left: 1','>LEVEL: IMPOSSIBLE')
            # Title shortcut must not bypass the same unused-points prompt.
            press(p,'b');press(p,'b');open_title_menu(p);press(p,'start')
            expect(p,'> NEW GAME+');press(p,'a');press(p,'a')
            expect(p,'UNUSED SKILL POINTS','THE PURIST')
            press(p,'a');expect(p,'START A NEW CAREER')
            press(p,'b');expect(p,'NEW COMMANDER','Used: 20/21 Left: 1','>LEVEL: IMPOSSIBLE')
            assert cartridge(p)==untouched, 'cancelled allocations changed SRAM'
            press(p,'down');press(p,'down');press(p,'right');expect(p,'Used: 21/21 Left: 0')
            # A known name lets us test reuse after the next Classic start.
            press(p,'select');press(p,'select');expect(p,'COMMANDER NAME','COMMANDER')
            press(p,'a',settle=1200);expect(p,'NEW COMMANDER','COMMANDER')
            press(p,'up');press(p,'up');expect(p,'>LEVEL: IMPOSSIBLE')
            expect_footer(p,'Confirm','Back')
            snap(p,'bonus')
            press(p,'a');expect(p,'START A NEW CAREER');press(p,'a',settle=6000)
            expect(p,'Credits: 1000','SELECT: PORT INFO')
            open_hub_option(p,'CAREER');press(p,'a');expect(p,'CONFIRM RETIREMENT')
            press(p,'a',settle=1200);expect(p,'CAREER COMPLETE')
            assert 'FIRST SCORE' in screen_lines(p)[15],screen_lines(p)
            snap(p,'personal-best')
            press(p,'b',settle=300);assert title_state(p)=='result',screen_lines(p)
            rankings(p);expect(p,'1. RETIRED','Impossible / 21 pts','2. EMPTY')
            snap(p,'rank')
            p.stop();p=boot(rom);rankings(p)
            expect(p,'1. RETIRED','Impossible / 21 pts','2. EMPTY')
            # Replace this result. Only the NG+ ranking now remembers COMMANDER.
            press(p,'b');press(p,'b');setup(p)
            press(p,'a');expect(p,'UNUSED SKILL POINTS')
            press(p,'a');expect(p,'START A NEW CAREER')
            press(p,'a',settle=6000);expect(p,'Credits: 1000','SELECT: PORT INFO')
            open_hub_option(p,'CAREER')
            assert 'COMMANDER' not in screen_lines(p),screen_lines(p)
            p.stop();p=boot(rom);setup(p)
            untouched=cartridge(p)
            press(p,'select');press(p,'select');expect(p,'COMMANDER NAME','COMMANDER')
            press(p,'a',settle=1200);expect(p,'COMMANDER NAME','NAME ALREADY USED')
            assert cartridge(p)==untouched,'rejected NG+ name changed saved data'
            print('PASS: NG+ ranking alone reserves a retired captain name after replacement and reboot')
            # Slot selector is global; all other career banks are untouched.
            assert cartridge(p)[BANK:]==initial[BANK:]
            print('PASS: NG+ minimum/optional allocation confirmation, Purist hint, 21-point Impossible creation, real retirement, separate rank and cold reboot')
        finally:
            p.stop(save=False)


def scenario_report(p, rule):
    # Baseline government activity in original_market.c order.
    base = ((0,7),(3,2),(6,4),(4,3),(6,2),(7,7),(3,2),(4,5),(7,7),
            (1,6),(7,0),(4,3),(2,1),(2,5),(1,1),(6,3),(6,1))
    labels = ("Absent","Minimal","Few","Some","Moderate","Many","Abundant","Swarms","Extreme")
    press(p,'select')
    rows=expect(p,'PORT REPORT')
    police,pirates=base[GOVERNMENT_NAMES.index(rows[2])]
    if rule=='POLICE STATE':
        police=min(7,police+2) if police else 0
        pirates//=2
    elif rule in ('WARZONE','IMPOSSIBLE+') and pirates>=4:
        pirates+=1
    expect(p,f'Police {police}: {labels[police]}',f'Pirates {pirates}: {labels[pirates]}')
    assert_port_instruments(p)
    press(p,'b')
    expect(p,'SELECT: PORT INFO')


def challenge(source, fixture):
    initial=fixture.read_bytes()
    with TemporaryDirectory(prefix='ng-challenge-') as tmp:
        rom=Path(tmp)/'challenge.gbc'
        shutil.copyfile(source,rom)
        Path(f'{rom}.ram').write_bytes(initial)
        p=boot(rom)
        try:
            setup(p)
            expect(p,'RULE: Standard','NG+ 21 points max')
            untouched=cartridge(p)
            # Set ordinary Impossible, then select Hard+. Its effective
            # level must be Hard and the Purist hint must not appear.
            press(p,'up');press(p,'up');press(p,'right');press(p,'right')
            expect(p,'>LEVEL: IMPOSSIBLE')
            press(p,'up');press(p,'right')
            expect(p,'>RULE: Hard+','LEVEL: HARD')
            # One victory must not expose Impossible+ yet.
            press(p,'right');expect(p,'>RULE: Standard','LEVEL: IMPOSSIBLE')
            press(p,'right');expect(p,'>RULE: Hard+','LEVEL: HARD')
            expect_footer(p,'Review','Back')
            snap(p,'challenge-setup')
            press(p,'down');press(p,'right')
            expect(p,'>LEVEL: HARD','Fixed by challenge')
            press(p,'a');rows=expect(p,'HARD+ / NEW SCENARIO','HARD / NG+ RANKS')
            offered=rows[0];assert offered in ('WARZONE','TRADE EMBARGO','POLICE STATE'),rows
            expect_footer(p,'Continue','Edit');snap(p,'challenge-brief')
            p.button_press('start');p.tick(120);p.button_release('start');p.tick(30)
            expect(p,'HARD+ / NEW SCENARIO',offered)
            press(p,'b');expect(p,'NEW COMMANDER','>LEVEL: HARD')
            press(p,'a');expect(p,'HARD+ / NEW SCENARIO',offered)
            press(p,'a');rows=expect(p,'UNUSED SKILL POINTS','Bonus points stay');assert 'THE PURIST' not in rows
            press(p,'a');expect(p,'START A NEW CAREER')
            press(p,'b');expect(p,'NEW COMMANDER','>LEVEL: HARD')
            assert cartridge(p)==untouched,'cancelled challenge changed SRAM'
            press(p,'a');expect(p,'HARD+ / NEW SCENARIO',offered)
            press(p,'a');expect(p,'UNUSED SKILL POINTS')
            press(p,'a');expect(p,'START A NEW CAREER')
            press(p,'a',settle=6000);expect(p,'Credits: 1000','SELECT: PORT INFO')
            assert cartridge(p)[BANK:]==initial[BANK:],'challenge modified another family profile'
            p.stop();p=boot(rom)
            press(p,'a',settle=1200);expect(p,'Credits: 1000','SELECT: PORT INFO')
            scenario_report(p,offered)
            open_hub_option(p,'CAREER');press(p,'a');expect(p,'CONFIRM RETIREMENT')
            press(p,'a',settle=1200);expect(p,'CAREER COMPLETE')
            press(p,'b',settle=300);rankings(p)
            rank_label={'WARZONE':'Warzone','TRADE EMBARGO':'Embargo','POLICE STATE':'Police'}[offered]
            rows=expect(p,'1. RETIRED','Hard+ / 20 pts')
            assert any(row.startswith(rank_label+' / Day ') for row in rows),rows
            snap(p,'challenge-ranking')
            press(p,'b');press(p,'b');setup(p)
            press(p,'up');press(p,'up');press(p,'up');press(p,'right');expect(p,'>RULE: Hard+')
            press(p,'right');expect(p,'>RULE: '+{'WARZONE':'Warzone','TRADE EMBARGO':'Trade Embargo','POLICE STATE':'Police State'}[offered])
            press(p,'a');expect(p,'CHALLENGE BRIEF',offered);press(p,'b');press(p,'left')
            press(p,'a');rows=expect(p,'HARD+ / NEW SCENARIO')
            assert rows[0]!=offered,rows
            print('PASS: actual Hard+ briefing, held START/cancel safety, immutable offer, saved scenario ranking, discovered choice and nonrepeating offer after cold reboot')
        finally:
            p.stop(save=False)


def smuggler(source, fixture):
    """Buy on a generated Anarchy world and verify the fitted hold after a cold boot."""
    from emulator_crew_test import select_shipyard
    # Make both slots valid old-format records, including their CRCs.
    # An obsolete preview cannot resume or lend its unlocks to a new start.
    from binascii import crc_hqx
    raw=bytearray(fixture.read_bytes())
    size=stride(raw)
    for start in (0,size):
        raw[start+4:start+6]=(0xaa19).to_bytes(2,'little')
        crc=crc_hqx(raw[start+4:start+12]+raw[start+14:start+size],0xffff)
        raw[start+12:start+14]=crc.to_bytes(2,'little')
    with TemporaryDirectory(prefix='ng-old-save-') as tmp:
        rom=Path(tmp)/'old.gbc'
        shutil.copyfile(source,rom)
        Path(f'{rom}.ram').write_bytes(raw)
        p=boot(rom)
        try:
            before=cartridge(p)
            setup(p)
            expect(p,'Allocate 20 points','Used: 20/20 Left: 0')
            assert cartridge(p)==before
        finally:
            p.stop(save=False)

    # Simulate a torn commit to resume the preceding patrol encounter.
    # Both records were written by the real GBDK codec.
    raw=bytearray(fixture.read_bytes())
    offset=2*BANK
    size=stride(raw[offset:])
    index,_=newest(raw[offset:],size)
    raw[offset+index*size]=0
    with TemporaryDirectory(prefix='ng-patrol-') as tmp:
        rom=Path(tmp)/'patrol.gbc'
        shutil.copyfile(source,rom)
        Path(f'{rom}.ram').write_bytes(raw)
        p=boot(rom)
        try:
            select_bank(p,0,2)
            press(p,'a',settle=1200)
            expect(p,'POLICE PATROL','Inspection requested')
            before=cartridge(p)
            press(p,'a')
            rows=expect(p,'95% hide cargo','Fine if caught')
            assert rows[11].startswith('Fine '),rows
            snap(p,'hold-inspect')
            press(p,'b')
            expect(p,'Inspection requested')
            assert cartridge(p)==before
            press(p,'a');press(p,'a',settle=8)
            # This wealthy captain also qualifies for the one-use pod.
            # Postpone its landing card, then check the inspection notice.
            p.tick(240)
            expect(p,'ESCAPE POD  2000 cr')
            press(p,'b',settle=8)
            wait_port_notice(p,'Inspection cleared')
            assert cartridge(p)!=before
            # A shortcut during the notice still acts on its first press.
            press(p,'select',settle=40)
            expect(p,'PORT REPORT')
            press(p,'b',settle=40)
            expect(p,'SELECT: PORT INFO')
            check_port_notice(p)
        finally:
            p.stop(save=False)

    with TemporaryDirectory(prefix='ng-hold-') as tmp:
        rom=Path(tmp)/'hold.gbc'
        shutil.copyfile(source,rom)
        Path(f'{rom}.ram').write_bytes(fixture.read_bytes())
        p=boot(rom)
        try:
            select_bank(p,0,2)
            press(p,'a',settle=1200)
            open_hub_option(p,'SHIPYARD')
            select_shipyard(p,'BUY EQUIPMENT')
            before=cartridge(p)
            press(p,'left')
            expect(p,'5 extra cargo bays')
            press(p,'up')
            rows=expect(p,"Smuggler's hold",'Hide 1-2 units: 95%','Review purchase')
            assert rows[3].endswith('6/6') and rows[6].endswith('19000'),rows
            snap(p,'hold')
            press(p,'a');expect(p,'Confirm purchase?')
            press(p,'b');expect(p,'Review purchase')
            assert cartridge(p)==before
            press(p,'a');press(p,'a',settle=600)
            rows=expect(p,'ALREADY INSTALLED')
            assert rows[10].endswith('31000'),rows
            after=cartridge(p)
            assert after!=before and after[:2*BANK]==before[:2*BANK] and after[3*BANK:]==before[3*BANK:]
            p.stop()
            p=boot(rom)
            press(p,'a',settle=1200)
            open_hub_option(p,'SHIPYARD')
            select_shipyard(p,'SELL EQUIPMENT')
            press(p,'left')
            rows=expect(p,"Smuggler's hold",'Review sale')
            assert rows[11].endswith('15000'),rows
            snap(p,'hold-reload')
            print('PASS: NG+ hold shop, cancellation, price, single purchase and cold reload')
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
            expect(p,'NG+ 22 points max','Used: 20/22 Left: 2','RULE: Standard')
            untouched=cartridge(p)
            press(p,'up');press(p,'up');press(p,'up');press(p,'right');expect(p,'>RULE: Hard+')
            press(p,'right');expect(p,'>RULE: Impossible+','LEVEL: IMPOSSIBLE')
            expect_footer(p,'Review','Back');snap(p,'impossible-plus-setup')
            press(p,'down');press(p,'left')
            expect(p,'>LEVEL: IMPOSSIBLE','Fixed by challenge')
            press(p,'a');expect(p,'CHALLENGE BRIEF','IMPOSSIBLE+','IMPOSSIBLE NG+ RANKS')
            mural(p,9)
            expect_footer(p,'Continue','Edit');snap(p,'impossible-plus-brief')
            press(p,'a');rows=expect(p,'UNUSED SKILL POINTS','Used: 20/22','2 points unused','Bonus points stay')
            assert 'THE PURIST' not in rows,rows
            press(p,'b');expect(p,'NEW COMMANDER','Used: 20/22 Left: 2')
            assert cartridge(p)==untouched,'cancelled Impossible+ changed SRAM'
            # Spend both optional points; no unused-points dialog should follow.
            press(p,'down');press(p,'down');press(p,'right');press(p,'right')
            expect(p,'Used: 22/22 Left: 0','FRONTIER: Off')
            expect_footer(p,'Review','Back');snap(p,'impossible-plus-full')
            press(p,'a');expect(p,'CHALLENGE BRIEF','IMPOSSIBLE+')
            press(p,'a');expect(p,'START A NEW CAREER','career in slot 3?')
            press(p,'a',settle=6000);expect(p,'Credits: 1000','SELECT: PORT INFO')
            p.stop();p=boot(rom)
            press(p,'a',settle=1200);expect(p,'Credits: 1000','SELECT: PORT INFO')
            scenario_report(p,'IMPOSSIBLE+')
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


def moon_prompt(p):
    press(p,'a',settle=1200)
    expect(p,'Utopia')
    press(p,'select');press(p,'a')
    expect(p,'Settle at Utopia','and end your career.')


def check_fifth_moon(p, won):
    """Read the NG+ board, Living Legend details and setup from one cold boot."""
    assert title_state(p)==('result' if won else 'active'),screen_lines(p)
    rankings(p)
    if won:
        expect(p,'1. MOON VICTORY','ORBITAL E','Beginner / 24 pts','2. EMPTY')
    else:
        expect(p,'1. EMPTY')
    press(p,'b')
    classic=expect(p,'CAREER RANKINGS')
    press(p,'select')
    for _ in range(4):
        press(p,'down')
    # Victories wraps from the first entry to Starport Legend, then Living Legend.
    press(p,'a');press(p,'up');press(p,'up');press(p,'a')
    rows=achievement_rows(p)
    assert 'Living Legend' in rows,rows
    assert ('EARNED' if won else 'NOT YET EARNED') in rows,rows
    assert ('Completed' if won else '4/5') in rows,rows
    for _ in range(4):
        press(p,'b')
    setup(p)
    cap=25 if won else 24
    expect(p,f'NG+ {cap} points max',f'Used: 20/{cap} Left: {cap-20}')
    press(p,'b');press(p,'b')
    return classic


def full_budget(rom, raw, classic):
    """Spend the fifth point, cold resume, retire and verify both NG+ rows."""
    Path(f'{rom}.ram').write_bytes(raw)
    p=boot(rom)
    try:
        setup(p)
        press(p,'a');expect(p,'UNUSED SKILL POINTS','5 points unused')
        press(p,'b');expect(p,'NEW COMMANDER','Used: 20/25 Left: 5')
        for i in range(5):
            press(p,'right')
            expect(p,f'Used: {21+i}/25 Left: {4-i}',f'>PILOT: {6+i}')
        # Free a point so the skill ceiling and total ceiling are tested separately.
        press(p,'down');press(p,'left');press(p,'up');press(p,'right')
        expect(p,'Used: 24/25 Left: 1','>PILOT: 10','FIGHTER: 4')
        press(p,'down');press(p,'down');press(p,'right');press(p,'right')
        expect(p,'Used: 25/25 Left: 0','PILOT: 10','FIGHTER: 4','>TRADER: 6')
        press(p,'a');expect(p,'START A NEW CAREER','career in slot 4?')
        assert cartridge(p)==raw,'setup changed the victory before confirmation'
        press(p,'a',settle=6000);expect(p,'Credits: 1000','SELECT: PORT INFO')
        p.stop();p=boot(rom)
        press(p,'a',settle=1200);expect(p,'Credits: 1000','SELECT: PORT INFO')
        open_hub_option(p,'CAREER');press(p,'a');expect(p,'CONFIRM RETIREMENT')
        press(p,'a',settle=1200);expect(p,'CAREER COMPLETE')
        p.stop();p=boot(rom);rankings(p)
        expect(p,'1. MOON VICTORY','Beginner / 24 pts','2. RETIRED','Normal / 25 pts','3. EMPTY')
        press(p,'b')
        assert screen_lines(p)==classic,'retirement changed Classic rankings'
        assert cartridge(p)[:3*BANK]==raw[:3*BANK],'25-point career changed another profile'
        print('PASS: 10 per skill, 25 total, redistribution, saved start, cold resume and separate retirement score')
    finally:
        p.stop(save=False)


def combat_notices(source, fixture):
    """Resume a seeded pirate encounter and actually escape at low hull."""
    with TemporaryDirectory(prefix='award-flight-') as tmp:
        rom=Path(tmp)/'flight.gbc'
        shutil.copyfile(source,rom)
        shutil.copyfile(fixture,Path(f'{rom}.ram'))
        p=boot(rom)
        try:
            select_bank(p,0,1)
            before=cartridge(p)
            size=stride(bank(p,1))
            prev,seq=newest(bank(p,1),size)
            press(p,'a',settle=600)
            expect(p,'SPACE ENCOUNTER','PIRATE SHIP','Hostile contact')
            snap(p,'combat-deferred')
            for _ in range(60):
                p.tick(4)
                assert not port_notice(p), 'pending award covered combat'
            assert cartridge(p)==before
            p.button_press('b')
            wait_port_notice(p,'Escaped')
            assert not port_notice(p)
            assert newest(bank(p,1),size)==(1-prev,seq+1)
            landed=cartridge(p)
            snap(p,'escaped')
            lower=visible_map(p,3,18)
            p.button_release('b')
            for _ in range(100):
                p.tick(1)
                if port_notice(p):break
            assert port_notice(p),screen_lines(p)
            p.tick(8)
            assert read_console_span(p,1).strip()=='Flight School'
            assert read_console_span(p,2).strip()=='Close Call',screen_lines(p)
            assert visible_map(p,3,18)==lower
            snap(p,'combat-grouped')
            # The encounter receipt expires independently of the award
            # above it. Both the map and attributes must be restored.
            p.tick(165)
            check_port_notice(p)
            assert cartridge(p)==landed
            p.tick(555)
            assert not port_notice(p)
            check_port_notice(p)
            snap(p,'escaped-restored')
            saved=cartridge(p)
            assert newest(bank(p,1),size)==(prev,seq+2)
            assert saved[:BANK]==before[:BANK] and saved[2*BANK:]==before[2*BANK:]
            p.stop();p=boot(rom)
            press(p,'a',settle=5)
            for _ in range(180):
                p.tick(4)
                assert not port_notice(p), 'grouped award replayed'
            expect(p,'SELECT: PORT INFO')
            assert cartridge(p)==saved
            print('PASS: deferred pending award during combat, real Close Call, held B, one grouped notice and cold acknowledgment')
        finally:
            p.stop(save=False)


def result_notices(rom, raw, classic):
    """Only Living Legend is new after four identical earlier moon wins."""
    Path(f'{rom}.ram').write_bytes(raw)
    p=boot(rom)

    def showing():
        return p.memory[0,0x9800]==123 and p.memory[1,0x9800]==0

    def wait_award():
        for frame in range(120):
            p.tick(1)
            if showing():
                assert frame>=28, 'missing quiet period'
                p.tick(6)
                expect(p,'Living Legend','MOON CLAIMED','A: Rankings B: Title')
                assert visible_map(p,3,18)==below, 'overlay changed stats, footer or scene'
                return
        raise AssertionError(('missing result award',screen_lines(p)))

    try:
        p.button_press('a')
        p.tick(600)
        expect(p,'MOON CLAIMED','A: Rankings B: Title')
        assert not showing(), 'held input showed a banner'
        original=visible_map(p,0,18)
        below=visible_map(p,3,18)
        p.button_release('a')
        wait_award()
        snap(p,'result-unlock')
        # B must still go straight to the title without acknowledging.
        press(p,'b',settle=360)
        assert title_state(p)=='result' and cartridge(p)==raw,screen_lines(p)
        p.stop();p=boot(rom)
        p.button_press('a');p.tick(600);p.button_release('a')
        wait_award()
        p.tick(155)
        assert showing(), 'result banner ended early'
        p.tick(50)
        restored=visible_map(p,0,18)
        assert restored==original, [(i,a,b) for i,(a,b) in enumerate(zip(original,restored)) if a!=b]
        snap(p,'result-restored')
        assert cartridge(p)==raw, 'idle result wrote SRAM'
        press(p,'a',settle=600)
        assert expect(p,'CAREER RANKINGS')==classic
        saved=cartridge(p)
        assert saved[:3*BANK]==raw[:3*BANK]
        size=stride(raw[3*BANK:])
        prev,seq=newest(raw[3*BANK:],size)
        assert newest(saved[3*BANK:],size)==(1-prev,seq+1)
        p.stop();p=boot(rom)
        assert check_fifth_moon(p,True)==classic
        open_title_menu(p)
        press(p,'a',settle=5)
        for _ in range(180):
            p.tick(4)
            assert not showing(), 'acknowledged result replayed'
        expect(p,'MOON CLAIMED')
        press(p,'b',settle=360)
        assert cartridge(p)==saved, 'repeat result wrote another record'
        print('PASS: held input, interrupted Living Legend, cold replay, exact restoration, one isolated acknowledgment and no repeat')
    finally:
        p.stop(save=False)


def fifth_moon(source, fixture):
    """Four seeded victories. Claim the fifth and reboot at real save boundaries."""
    with TemporaryDirectory(prefix='ng-fifth-') as tmp:
        rom=Path(tmp)/'fifth.gbc'
        shutil.copyfile(source,rom)
        ram=Path(f'{rom}.ram')
        shutil.copyfile(fixture,ram)
        p=boot(rom)
        try:
            select_bank(p,0,3)
            moon_prompt(p)
            cuts,_,count=capture(p,'a',stride(bank(p,3)),'Fifth moon',career=3,all_cuts=True,
                                 invalidated=symbols(source.with_suffix('.noi'))['st_save_invalidated'])
            assert len(cuts)==count+2  # all interruptions plus the two complete states
            expect(p,'MOON CLAIMED','Start: New Game+')
            press(p,'start');expect(p,'> NEW GAME+','CLASSIC')
            press(p,'b');expect(p,'MOON CLAIMED')
        finally:
            p.stop(save=False)
        classic=None
        for name,raw in cuts.items():
            ram.write_bytes(raw)
            p=boot(rom)
            try:
                board=check_fifth_moon(p,name=='committed')
                if name=='before':
                    classic=board
                assert board==classic,(name,'bonus-point victory changed Classic rankings')
                assert cartridge(p)==raw,(name,'read-only checks changed SRAM')
                if name!='committed':
                    open_title_menu(p)
                    moon_prompt(p)
                    press(p,'a',settle=1200)
                    expect(p,'MOON CLAIMED')
                    assert cartridge(p)==cuts['committed'],(name,'retry diverged from uninterrupted victory')
            finally:
                p.stop(save=False)
        result_notices(rom,cuts['committed'],classic)
        full_budget(rom,cuts['committed'],classic)
        print(f'PASS: fifth moon, Living Legend, NG+ score and 25-point unlock across {len(cuts)} cold boots and retry')


if __name__=='__main__':
    smuggler(Path(sys.argv[1]),Path(sys.argv[2]))
    combat_notices(Path(sys.argv[1]),Path(sys.argv[2]))
    gallery(Path(sys.argv[1]),Path(sys.argv[2]))
    main(Path(sys.argv[1]),Path(sys.argv[2]))
    challenge(Path(sys.argv[1]),Path(sys.argv[2]))
    impossible_plus(Path(sys.argv[1]),Path(sys.argv[2]))
    fifth_moon(Path(sys.argv[1]),Path(sys.argv[2]))
