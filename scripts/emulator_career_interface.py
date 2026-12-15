#!/usr/bin/env python3
"""Shipping career/name/profile screens, dense setup and full NG records.

ROM PLANNER --output DIR [--integrated] exercises actual controllers. History
and dispatch fixtures are produced by public current-codec APIs; no live game
or SRAM fields are injected. All passive paths compare all four save banks.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import (boot, press, screen_lines, read_console_span,
                                 open_title_menu, open_hub_option, glyph_address,
                                 font_preview_data)
from emulator_interrupted_save import cartridge, BANK
from emulator_menu_clear_latency import planes, pixels
from emulator_achievement_ng import expect_footer
from achievement_screen import achievement_rows

ROOT = Path(__file__).resolve().parents[1]
ALPHABET = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-'"
FULL_NAME = "FULLWIDTH CAPTAIN XX"


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Case:
    def __init__(self, args, name, p, raw):
        self.args, self.p, self.raw = args, p, raw
        self.out = args.output / name
        self.out.mkdir(parents=True, exist_ok=True)
        self.report = {"fixture_sha256": sha(raw), "captures": [], "metrics": {}}

    def tap(self, key, settle=24):
        press(self.p, key, settle=settle)
        assert_speed(self.p)

    def expect(self, *labels):
        rows = screen_lines(self.p)
        for label in labels:
            assert label in rows, (label, rows)
        return rows

    def wait_ready(self, *labels):
        """Wait for a complete return page before sending the next key."""
        for _ in range(60):
            rows = screen_lines(self.p)
            if all(label in rows for label in labels):
                self.p.tick(2)
                return rows
            self.p.tick(1)
        raise AssertionError(("Return page did not settle", labels, rows))

    def achievement_ready(self, *labels):
        """Wait for the expected static page and completed row publication."""
        previous = None
        stable = 0
        for _ in range(60):
            try:rows = achievement_rows(self.p)
            except AssertionError:rows = []
            current = planes(self.p)
            stable = stable+1 if current == previous and all(label in rows for label in labels) else 0
            if stable == 3:
                return rows
            previous = current
            self.p.tick(1)
        raise AssertionError(("Achievement page did not settle", labels, rows))

    def passive(self, raw=None):
        assert cartridge(self.p) == (self.raw if raw is None else raw), "Passive UI wrote SRAM"
        assert_speed(self.p)
        assert not self.p.memory[0xff4f] & 1, "VBK leaked"

    def snap(self, name):
        self.p.tick(1, render=True)
        path = self.out / (name + ".png")
        self.p.screen.image.save(path)
        assert self.p.screen.image.size == (160, 144)
        path.with_suffix(".json").write_text(json.dumps(screen_lines(self.p), indent=2) + "\n")
        self.report["captures"].append(str(path.relative_to(self.args.output)))

    def measure(self, key, name, budget):
        seen = [planes(self.p)]
        self.p.button_press(key)
        try:
            for frame in range(1, 41):
                self.p.tick(1, render=True)
                if frame == 2:
                    self.p.button_release(key)
                seen.append(planes(self.p))
        finally:
            self.p.button_release(key)
        assert seen[0] != seen[-1], (name, "No transition")
        elapsed = max(i+1 for i, value in enumerate(seen) if value != seen[-1])
        assert elapsed <= budget, (name, elapsed, budget)
        self.report["metrics"][name] = elapsed
        return elapsed

    def picture(self):
        self.p.tick(1, render=True)
        return planes(self.p), pixels(self.p)

    def name(self, text):
        """Edit the visible 20-cell draft using only its actual alphabet."""
        assert len(text) <= 20
        text = text.ljust(20)
        for col, wanted in enumerate(text):
            actual = read_console_span(self.p, 7, col, 1)
            delta = (ALPHABET.index(wanted)-ALPHABET.index(actual)) % len(ALPHABET)
            key = 'up' if delta <= len(ALPHABET)//2 else 'down'
            for _ in range(min(delta, len(ALPHABET)-delta)):
                self.tap(key, 12)
            assert read_console_span(self.p, 7, col, 1) == wanted
            self.tap('right', 12)
        assert read_console_span(self.p, 7, 0, 20) == text

    def art(self, prefix, header, caption=False):
        text = (ROOT / 'src' / header).read_text()
        def data(suffix):
            found = re.search(r'\b'+prefix+'_'+suffix+r'\[\d+u\]=\{(.*?)\};', text, re.S)
            assert found, suffix
            return bytes(map(int, re.findall(r'\d+', found[1])))
        tilemap, attrs = data('map'), data('attrs')
        for row in range(3):
            at = 0x9820 + 32*row
            first = 11 if caption and row == 1 else 0
            assert bytes(self.p.memory[0, at+first:at+20]) == tilemap[20*row+first:20*row+20]
            assert bytes(self.p.memory[1, at+first:at+20]) == attrs[20*row+first:20*row+20]
        # Signed BG patterns wrap from 0x97f0 to 0x8800 after tile127;
        # these compact panels use fewer than60 patterns, all below that edge.
        native = data('tiles');at = glyph_address(self.p, 0)
        assert bytes(self.p.memory[1, at:at+len(native)]) == native, "Panel/font ownership collision"
        assert len(self.p.screen.image.convert('RGB').crop((0,8,160,32)).getcolors()) >= 8

    def heading(self, row, x, text):
        _, medium = font_preview_data()
        for offset, char in enumerate(text):
            tile = 128+ord(char)-ord('A') if 'A' <= char <= 'Z' else ord(char)-32
            at = 0x9800+row*32+x+offset
            assert self.p.memory[0, at] == tile
            assert not self.p.memory[1, at] & 8
            if 'A' <= char <= 'Z':
                ptr = glyph_address(self.p, tile);index = ord(char)-ord('A')
                assert bytes(self.p.memory[0,ptr:ptr+16]) == medium[index*16:index*16+16]


@contextmanager
def session(args, name, flag=None):
    raw = subprocess.check_output([str(args.planner), flag]) if flag else None
    if raw is not None:
        assert len(raw) == 4*BANK
    with TemporaryDirectory(prefix='career-interface-') as tmp:
        rom = Path(tmp) / 'career.gbc'
        shutil.copyfile(args.rom, rom)
        if raw is not None:
            Path(str(rom)+'.ram').write_bytes(raw)
        p = boot(rom)
        try:
            case = Case(args, name, p, cartridge(p))
            yield case
            args.report['cases'][name] = case.report
            print('PASS:', name, case.report['metrics'], flush=True)
        finally:
            p.stop(save=False)


def naming(args):
    with session(args, 'name-validation') as c:
        p=c.p;open_title_menu(p);c.tap('select');c.tap('select');c.tap('select')
        c.expect('COMMANDER NAME');c.name('');c.snap('empty-draft')
        before=planes(p)
        c.measure('a','empty-feedback',8)
        c.expect('COMMANDER NAME','NAME REQUIRED');expect_footer(p,'Accept','Cancel')
        after=planes(p)
        for plane in range(2):
            assert before[plane][:14*32]+before[plane][14*32+20:] == after[plane][:14*32]+after[plane][14*32+20:]
        assert bytes(p.memory[1,0x99c0:0x99d4])==bytes([5])*20
        c.snap('name-required');c.passive()
        unchanged=c.picture();c.tap('a');assert c.picture()==unchanged
        c.measure('up','first-letter',6);c.expect('A');assert 'NAME REQUIRED' not in screen_lines(p)
        c.snap('valid-letter');c.tap('a');c.expect('NEW COMMANDER','A');c.passive()
        c.tap('select');c.tap('select');c.name('  CAPTAIN A')
        c.tap('a');c.expect('NEW COMMANDER','CAPTAIN A');c.passive()
        c.tap('select');c.tap('select');c.name(FULL_NAME);c.tap('a')
        c.expect('NEW COMMANDER',FULL_NAME);c.snap('full-name');c.passive()
        c.tap('select');c.tap('select');c.name('')
        c.tap('a');c.expect('NAME REQUIRED')
        p.button_press('a');p.button_press('b');p.tick(2)
        p.button_release('a');p.button_release('b');p.tick(24)
        c.expect('CHOOSE CAPTAIN');c.tap('b');c.expect('NEW COMMANDER',FULL_NAME)
        c.passive();c.report['checks']=['empty A feedback','one-letter acceptance','whitespace trim','20-cell name','Back chord','all-bank isolation']


def explorer(c, from_title=True):
    if from_title:
        open_title_menu(c.p);c.tap('down')
        # With three records the last row can still be printing at normal speed.
        c.wait_ready('CAREER RANKINGS','Right: NG+ B: Back')
        c.tap('select')
    # Initial font/icon publication takes 42 normal-clock frames in both
    # the baseline and candidate. Wait for the actual complete category
    # page before sending navigation; measured editor budgets stay strict.
    rows=c.achievement_ready('ACHIEVEMENTS','A Open B Back')
    assert any(row.startswith('> First Steps ') for row in rows),rows
    for _ in range(2):c.tap('down');c.achievement_ready('A Open B Back')
    c.tap('a');c.achievement_ready('A Info B Back')
    c.tap('a');rows=c.achievement_ready('ACHIEVEMENT','B Back')
    assert 'Explorer' in rows and 'Current career' in rows,rows
    return rows


def duplicate_name(args):
    with session(args,'retained-name-validation','--career-interface-full') as c:
        open_title_menu(c.p);c.tap('select');c.tap('up');c.tap('a');c.tap('select');c.tap('select')
        c.name('ABCDEFGHIJKLMNOPQRST');c.tap('a')
        c.expect('COMMANDER NAME','NAME ALREADY USED');c.snap('retained-name')
        c.name('');c.tap('a');c.expect('NAME REQUIRED')
        assert 'NAME ALREADY USED' not in screen_lines(c.p)
        c.tap('up');assert 'NAME REQUIRED' not in screen_lines(c.p)
        c.tap('a');c.expect('NEW COMMANDER','A');c.passive()


def profile_context(args, kind, flag):
    with session(args, 'profile-'+kind, flag) as c:
        rows=explorer(c)
        assert 'View from Career' in rows and 'No active career' not in rows,rows
        c.snap('profile-explorer');c.passive()
        c.tap('b');c.achievement_ready('A Info B Back')
        c.tap('b');c.achievement_ready('A Open B Back')
        for _ in range(3):c.tap('down');c.achievement_ready('A Open B Back')
        c.tap('a');c.achievement_ready('A Info B Back')
        for _ in range(6):c.tap('down');c.achievement_ready('A Info B Back')
        c.tap('a');rows=c.achievement_ready('ACHIEVEMENT','B Back')
        assert 'The Purist' in rows and 'View from Career' in rows,rows
        c.snap('profile-purist');c.passive()
        c.tap('b');c.achievement_ready('A Info B Back')
        c.tap('b');c.achievement_ready('A Open B Back');c.tap('b')
        c.wait_ready('CAREER RANKINGS','Right: NG+ B: Back');c.tap('b')
        c.expect('CAREER MENU');c.passive()
        if kind=='active':
            c.tap('a',1200);open_hub_option(c.p,'CAREER');c.tap('left')
            rows=explorer(c,False)
            assert any(re.fullmatch(r'\d+/30',row) for row in rows),rows
            assert 'View from Career' not in rows and 'No active career' not in rows
            c.snap('live-explorer');c.passive()
            c.tap('b');c.achievement_ready('A Info B Back')
            c.tap('b');c.achievement_ready('A Open B Back');c.tap('b')
            c.expect('COMMANDER CAREER');c.passive()


def setup(args):
    with session(args,'setup-25-points','--career-interface-history') as c:
        p=c.p;open_title_menu(p);c.measure('select','career-choice',24)
        c.expect('> NEW GAME+');c.measure('a','setup-entry',24)
        c.tap('left');c.tap('down')
        c.expect('NEW COMMANDER','NG+ 25 points max','Used: 20/25 Left: 5')
        c.art('commission','commission_tiles.h');c.heading(0,3,'NEW COMMANDER')
        c.snap('optional');initial=c.picture()
        c.measure('left','point-edit',8)
        c.expect('Used: 19/25 Left: 6','Assign at least 20');expect_footer(p,'','Back')
        blocked=c.picture();c.tap('a');assert c.picture()==blocked;c.snap('blocked')
        c.tap('right');assert c.picture()==initial
        c.measure('down','cursor',6);c.expect('>FIGHTER: 5','Laser hit chance')
        c.tap('up');assert c.picture()==initial
        c.tap('a');c.expect('UNUSED SKILL POINTS','5 points unused','Used: 20/25')
        expect_footer(p,'Continue','Edit');c.art('commission','commission_tiles.h')
        c.heading(0,0,'UNUSED SKILL POINTS');c.snap('unused-five')
        c.tap('b');assert c.picture()==initial
        c.tap('up');c.tap('up');c.tap('right');c.tap('right');c.expect('>LEVEL: IMPOSSIBLE')
        p.button_press('start');p.tick(120);p.button_release('start');p.tick(24)
        c.expect('UNUSED SKILL POINTS','THE PURIST','5 points unused')
        expect_footer(p,'Continue','Edit');c.snap('purist');c.tap('b')
        c.tap('down');c.tap('down');c.tap('select');c.tap('select');c.name(FULL_NAME);c.tap('a')
        for _ in range(5):c.tap('right')
        c.expect(FULL_NAME,'Used: 25/25 Left: 0','>PILOT: 10')
        assert read_console_span(p,4,0,20)==FULL_NAME
        assert bytes(p.memory[0,0x9800+7*32+14:0x9800+7*32+19])==bytes([238])*5
        c.art('commission','commission_tiles.h');expect_footer(p,'Confirm','Back')
        full=c.picture();c.tap('right');assert c.picture()==full
        c.tap('down');c.tap('left');c.tap('up');c.tap('right')
        c.expect('Used: 24/25 Left: 1','>PILOT: 10','FIGHTER: 4')
        c.tap('down');c.tap('down');c.tap('right');c.tap('right')
        c.expect('Used: 25/25 Left: 0','>TRADER: 6');c.snap('full-width-25')
        partial=c.picture();c.tap('b');c.tap('a');assert c.picture()==partial,'Full redraw differs from partial'
        c.tap('a');c.expect('START A NEW CAREER');c.tap('b');assert c.picture()==partial
        c.passive();c.report['checks']=['under20 blocked','optional5','Purist','held Start','25 total','10 per skill','redistribution','20-cell name','full/partial equality','all-bank isolation']


def rules(args):
    with session(args,'setup-all-rules','--career-interface-rules') as c:
        open_title_menu(c.p);c.tap('select')
        c.tap('a');c.tap('down')
        sequence=('>FIGHTER: 5','>TRADER: 5','>ENGINEER: 5','>RULE: Standard','>LEVEL: NORMAL','>FRONTIER: On','>PILOT: 5')
        for label in sequence:c.tap('down');c.expect(label)
        c.tap('up');c.tap('up');c.tap('up');c.expect('>RULE: Standard')
        for rule in ('Standard','Hard+','Impossible+','Warzone','Trade Embargo','Police State','Wormhole Net'):
            c.expect('>RULE: '+rule);assert len('>RULE: '+rule)<=20
            if rule in ('Hard+','Impossible+'):
                level='HARD' if rule=='Hard+' else 'IMPOSSIBLE'
                c.tap('down');c.expect('>LEVEL: '+level,'Fixed by challenge')
                fixed=c.picture();c.tap('left');c.tap('right');assert c.picture()==fixed
                c.tap('up')
            c.snap('rule-'+rule.lower().replace(' ','-').replace('+','-plus'))
            c.tap('right')
        c.expect('>RULE: Standard');c.passive()


def rankings(args, kind):
    flag='--career-interface-'+kind
    with session(args,'rank-'+kind,flag) as c:
        state=json.loads(subprocess.check_output([str(args.planner),'--career-interface-state'],input=c.raw[:BANK]))
        open_title_menu(c.p);c.tap('down');c.wait_ready('CAREER RANKINGS','Right: NG+ B: Back')
        classic=c.picture();c.measure('right','rank-entry',24)
        c.expect('NG+ RANKINGS','Selected player 1');c.heading(0,4,'NG+ RANKINGS')
        expect_footer(c.p,'','Back')
        for i,entry in enumerate(state['ng_scores']):
            row=2+5*i;name=bytes.fromhex(entry['name']).split(b'\0')[0].decode()
            if not name:c.expect(f'{i+1}. EMPTY');continue
            result=('SHIP LOST','RETIRED','MOON VICTORY')[entry['ending']]
            c.expect(f'{i+1}. {result}',name)
            assert read_console_span(c.p,row+1,0,20).strip()==name
            role=(5,2,4)[entry['ending']]
            assert bytes(c.p.memory[1,0x9800+32*row:0x9800+32*row+20])==bytes([role])*20
            level={0:('Beginner','Easy','Normal','Hard','Impossible')[entry['difficulty']],2:'Hard+',3:'Impossible+'}[entry['mode']]
            c.expect(f'{level} / {entry["budget"]} pts')
            scenario={0:'',1:'Warzone',2:'Embargo',4:'Police',8:'Network'}[entry['scenario']]
            c.expect((scenario+' / ' if scenario else '')+f'Day {entry["days"]}')
        c.snap('records');c.passive();c.tap('b');c.wait_ready('CAREER RANKINGS','Right: NG+ B: Back')
        assert c.picture()==classic
        c.passive();c.report['records']=state['ng_scores']


def legacy(args, expire):
    from emulator_encounter_actions import wait_encounter_or_hub,safe_handle,wait_hub
    with session(args,'legacy-expired' if expire else 'legacy-completed','--career-interface-legacy-full') as c:
        p=c.p;c.tap('a',1200);c.tap('select');c.tap('right')
        unseen=c.picture();c.tap('left');assert c.picture()==unseen;c.passive()
        c.tap('b');c.tap('select');c.tap('a',1200);c.tap('select')
        rows=c.expect('LEGACY DISPATCH','ABCDEFGHIJKLMNOPQRST','Merchant','Return receipt to','Limit: 3 jumps','Reward: 600 cr')
        target,origin=rows[8],rows[10];assert target and origin and target!=origin
        assert read_console_span(p,4,0,20)=='ABCDEFGHIJKLMNOPQRST'
        c.art('dispatch','legacy_dispatch_tiles.h',True);c.heading(0,2,'LEGACY DISPATCH')
        expect_footer(p,'Accept','Back');c.snap('offer')
        p.tick(360);unchanged=cartridge(p);before=c.picture()
        c.tap('b');c.tap('select');assert c.picture()==before;c.passive(unchanged)
        c.tap('a');c.expect('Awaiting delivery','Jumps left: 3');expect_footer(p,'','Back')
        c.snap('accepted')
        for _ in range(3):c.tap('b')
        def travel(name):
            open_hub_option(p,'GALAXY MAP')
            for _ in range(120):
                if screen_lines(p)[14]==name:break
                c.tap('down')
            else:raise AssertionError(('cannot select',name,screen_lines(p)))
            c.tap('a');c.expect('Target: '+name,'Confirm voyage?');c.tap('a',100)
            for _ in range(200):
                kind,detail=wait_encounter_or_hub(p)
                if kind=='hub':return
                assert kind=='encounter';safe_handle(p,detail)
            raise AssertionError('voyage did not settle')
        def open_log():
            c.tap('select');c.tap('right');c.tap('left');c.expect('LEGACY DISPATCH')
        def close_log():
            c.tap('b');c.expect('QUEST LOG');c.tap('b');c.tap('b')
        travel(target);open_log();c.expect('Hand over manifest','Jumps left: 2')
        expect_footer(p,'Confirm','Back');c.snap('delivery');c.tap('a')
        c.expect('Receipt ready','Return receipt to');c.snap('receipt');close_log()
        travel(origin);cash,_=wait_hub(p);open_log();c.expect('File for payment','Jumps left: 1')
        expect_footer(p,'Confirm','Back');c.snap('payment')
        if expire:
            close_log();open_hub_option(p,'SHIPYARD');c.tap('a');c.tap('b')
            travel(target);open_log();c.expect('Deadline missed','No payment due','Receipt station:')
            for row in (13,14):assert bytes(p.memory[1,0x9800+row*32:0x9800+row*32+20])==bytes([5])*20
            c.snap('expired')
        else:
            c.tap('a');c.expect('Last job finished!','Reward received','Receipt station:');c.snap('completed')
            close_log();assert wait_hub(p)[0]==cash+600;open_log()
        expect_footer(p,'','Back');p.tick(360);unchanged=cartridge(p);before=c.picture()
        c.tap('a');assert c.picture()==before;c.passive(unchanged)
        close_log();open_log();assert c.picture()==before;c.passive(unchanged)
        assert cartridge(p)[BANK:]==c.raw[BANK:],'Contract changed another profile'


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom',type=Path);parser.add_argument('planner',type=Path)
    parser.add_argument('--output',type=Path,required=True);parser.add_argument('--integrated',action='store_true')
    parser.add_argument('--case',choices=('name','profiles','setup','rules','rankings','legacy'))
    args=parser.parse_args()
    for name in ('rom','planner','output'):setattr(args,name,getattr(args,name).resolve())
    args.output.mkdir(parents=True,exist_ok=True)
    # Shipping layouts self-configure their decoders. Explicit diagnostic
    # overrides remain available; workflows need only the clock variable.
    from emulator_quest_offers_review import REVIEWS
    for key in ('ST_LOCAL_RESIDENT_FONT_TEST','STORY_FONT_REVIEW','STORY_WIDE_REVIEW','STORY_JAREK_REVIEW','STORY_EXPERIMENT_REVIEW',*REVIEWS.values()):
        os.environ.setdefault(key,'1')
    args.report={'rom_sha256':sha(args.rom.read_bytes()),'always_double_speed':EXPECT_FAST,'cases':{}}
    if not args.case or args.case=='name':naming(args)
    if args.integrated:
        if not args.case or args.case=='name':duplicate_name(args)
        if not args.case or args.case=='profiles':
            for kind,flag in (('empty',None),('active','--ship-quote-clean'),('completed','--career-interface-history')):
                profile_context(args,kind,flag)
        if not args.case or args.case=='setup':setup(args)
        if not args.case or args.case=='rules':rules(args)
        if not args.case or args.case=='rankings':
            for kind in ('history','partial','full'):rankings(args,kind)
        if not args.case or args.case=='legacy':
            legacy(args,False);legacy(args,True)
    args.report['case_count']=len(args.report['cases'])
    args.report['capture_count']=sum(len(c['captures']) for c in args.report['cases'].values())
    # Native images remain the primary evidence. The contact sheets paste
    # those exact pixels; enlargement uses nearest-neighbor only.
    from PIL import Image,ImageDraw
    choices=('name-validation/name-required.png','profile-active/profile-explorer.png',
             'setup-25-points/optional.png','setup-25-points/full-width-25.png',
             'setup-25-points/unused-five.png','setup-25-points/purist.png',
             'legacy-completed/offer.png','legacy-completed/completed.png',
             'legacy-expired/expired.png','rank-history/records.png',
             'rank-partial/records.png','rank-full/records.png')
    chosen=[name for name in choices if (args.output/name).exists()]
    if chosen:
        sheet=Image.new('RGB',(3*176,((len(chosen)+2)//3)*178),(232,232,232))
        draw=ImageDraw.Draw(sheet)
        for i,name in enumerate(chosen):
            x,y=(i%3)*176,(i//3)*178
            draw.text((x+8,y+4),name.split('/')[0],fill=(20,20,20))
            sheet.paste(Image.open(args.output/name).convert('RGB'),(x+8,y+24))
        sheet.save(args.output/'contact-native.png')
        sheet.resize((sheet.width*2,sheet.height*2),Image.Resampling.NEAREST).save(args.output/'contact-2x.png')
    (args.output/'report.json').write_text(json.dumps(args.report,indent=2)+'\n')
    print('PASS:',args.report['case_count'],'cases;',args.report['capture_count'],'native captures',flush=True)


if __name__=='__main__':main()
