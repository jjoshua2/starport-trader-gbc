#!/usr/bin/env python3
"""Read-only current shipping audit; fixtures use existing production codecs."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib,json,os,shutil,subprocess,sys
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'scripts'))
os.environ.setdefault('ST_LOCAL_RESIDENT_FONT_TEST','1')
from emulator_quest_offers_review import configure
configure(10,True)
from emulator_defeat_test import boot,press,screen_lines,read_console_span,open_title_menu,open_hub_option
from emulator_interrupted_save import cartridge
from PIL import Image,ImageDraw
OUT=Path(__file__).parent
ROM=ROOT/'build/controls-integrated.gbc'
ORD=ROOT.parent/'starport-trader-gbc/build/controls-ordinary.gbc'
PLANNER=ROOT/'build/achievement-quest-planner'
ORDPLANNER=ROOT.parent/'starport-trader-gbc/build/career-replay-planner'

def snap(p,name):
    p.tick(1,render=True)
    path=OUT/(name+'.png');path.parent.mkdir(parents=True,exist_ok=True)
    p.screen.image.save(path)
    path.with_suffix('.json').write_text(json.dumps(screen_lines(p),indent=2)+'\n')
    return p.screen.image.copy()

def contact(names,dest):
    sheet=Image.new('RGB',(max(2,len(names))*176,174),(230,230,230))
    d=ImageDraw.Draw(sheet)
    for i,(label,path) in enumerate(names):
        d.text((8+i*176,5),label,fill=(0,0,0))
        sheet.paste(Image.open(OUT/(path+'.png')).convert('RGB'),(8+i*176,22))
    sheet.save(OUT/(dest+'.png'))

def opening():
    results=[]
    for profile,source in [('ordinary',ORD),('integrated',ROM)]:
        with TemporaryDirectory(prefix='quality-editor-') as tmp:
            local=Path(tmp)/'audit.gbc';shutil.copyfile(source,local)
            p=boot(local)
            try:
                before=cartridge(p)
                snap(p,f'opening/{profile}-title')
                open_title_menu(p);snap(p,f'opening/{profile}-menu')
                press(p,'right');press(p,'start');snap(p,f'opening/{profile}-credits')
                press(p,'b');press(p,'b');press(p,'select')
                snap(p,f'opening/{profile}-setup')
                press(p,'left');snap(p,f'opening/{profile}-setup-unspent');press(p,'right')
                press(p,'select');snap(p,f'opening/{profile}-picker')
                press(p,'select');snap(p,f'opening/{profile}-custom')
                alphabet=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-'"
                initial=read_console_span(p,7,0,20)
                keys=[]
                for col in range(20):
                    c=read_console_span(p,7,col,1)
                    idx=alphabet.index(c)
                    key='down' if idx<=len(alphabet)//2 else 'up'
                    for _ in range(min(idx,len(alphabet)-idx)):
                        press(p,key,settle=12);keys.append(key)
                    assert read_console_span(p,7,col,1)==' '
                    press(p,'right',settle=12);keys.append('right')
                assert read_console_span(p,7,0,20)==' '*20
                empty=snap(p,f'opening/{profile}-empty-before-a').tobytes()
                press(p,'a',settle=60)
                after=snap(p,f'opening/{profile}-empty-after-a').tobytes()
                assert empty==after,'empty A feedback changed; inspect it'
                assert cartridge(p)==before
                press(p,'up',settle=20);snap(p,f'opening/{profile}-one-letter')
                press(p,'a',settle=60);snap(p,f'opening/{profile}-one-letter-accepted')
                assert 'NEW COMMANDER' in screen_lines(p)
                assert cartridge(p)==before
                results.append({'profile':profile,'initial':initial,'empty_a_identical_pixels':True,
                                'sram_unchanged':True,'keys_to_clear':keys})
                contact([('Empty: before A',f'opening/{profile}-empty-before-a'),
                         ('After A: no feedback',f'opening/{profile}-empty-after-a'),
                         ('One letter: enabled',f'opening/{profile}-one-letter')],
                        f'opening/{profile}-empty-name-comparison')
            finally:p.stop(save=False)
    (OUT/'opening/summary.json').write_text(json.dumps(results,indent=2)+'\n')
    print('PASS: ordinary and integrated empty-name behavior, genuine controller, unchanged SRAM',flush=True)

def career():
    for profile,source,planner in [('ordinary',ORD,ORDPLANNER),('integrated',ROM,PLANNER)]:
        with TemporaryDirectory(prefix='quality-career-') as tmp:
            local=Path(tmp)/'audit.gbc';shutil.copyfile(source,local)
            data=subprocess.check_output([str(planner),'--ui-layout-extremes' if profile=='ordinary' else '--ship-quote-clean'])
            local.with_suffix('.gbc.ram').write_bytes(data[:8192]*4)
            p=boot(local)
            try:
                initial=cartridge(p)
                open_title_menu(p);press(p,'down')
                snap(p,f'career/{profile}-rankings')
                press(p,'b');press(p,'up');snap(p,f'career/{profile}-slots')
                press(p,'b');press(p,'a',settle=1200)
                open_hub_option(p,'CAREER');snap(p,f'career/{profile}-dossier')
                press(p,'a');snap(p,f'career/{profile}-retire-confirm');press(p,'b')
                press(p,'right');snap(p,f'career/{profile}-stats')
                press(p,'right');snap(p,f'career/{profile}-lifetime')
                press(p,'b');press(p,'b');press(p,'b')
                press(p,'select');press(p,'up');snap(p,f'career/{profile}-flight-options')
                for i in range(1,12):
                    press(p,'down');snap(p,f'career/{profile}-flight-options-{i}')
                assert cartridge(p)==initial
                print('PASS:',profile,'career/rankings/stats/lifetime/flight-options, unchanged SRAM',flush=True)
            finally:p.stop(save=False)

def achievements():
    import emulator_achievement_integrated as suite
    suite.OUT=OUT/'achievements';suite.OUT.mkdir(parents=True,exist_ok=True)
    suite.main(ROM,OUT/'achievement-profile.ram')
    with TemporaryDirectory(prefix='quality-achievements-') as tmp:
        local=Path(tmp)/'audit.gbc';shutil.copyfile(ROM,local)
        shutil.copyfile(OUT/'achievement-profile.ram',local.with_suffix('.gbc.ram'))
        p=boot(local)
        try:
            suite.browser(p,2);before=cartridge(p)
            for category in range(7):
                snap(p,f'achievements/category-{category}')
                press(p,'a');snap(p,f'achievements/list-{category}-first')
                press(p,'a');snap(p,f'achievements/detail-{category}-first');press(p,'b')
                press(p,'right');snap(p,f'achievements/list-{category}-next')
                press(p,'a');snap(p,f'achievements/detail-{category}-next');press(p,'b')
                press(p,'b');press(p,'down')
            assert cartridge(p)==before
        finally:p.stop(save=False)
    print('PASS: all seven achievement categories and pagination/details passive',flush=True)

def ng():
    import emulator_achievement_ng as suite
    suite.OUT=OUT/'ng';suite.OUT.mkdir(parents=True,exist_ok=True)
    for fn in (suite.main,suite.challenge,suite.gallery,suite.impossible_plus):
        fn(ROM,OUT/'legacy-fixture.ram')

def legacy():
    import emulator_achievement_legacy as suite
    import emulator_achievement_integrated as integrated
    suite.OUT=OUT/'legacy';suite.OUT.mkdir(parents=True,exist_ok=True)
    integrated.OUT=suite.OUT
    suite.main(ROM,OUT/'legacy-fixture.ram')
    suite.courier(ROM,OUT/'legacy-fixture.ram')

def motion():
    os.environ['MOON_FINALE_OUT']=str(OUT/'motion')
    import emulator_moon_finale_review as moon
    moon.OUT.mkdir(parents=True,exist_ok=True)
    baseline=moon.play(ORD,ORDPLANNER,True,capture=True)
    baseline[2].save(moon.OUT/'moon-summary.png')
    for key in ('a','b','start'):
        assert moon.play(ORD,ORDPLANNER,True,skip=key)[:2]==baseline[:2]
    assert moon.play(ORD,ORDPLANNER,True,cold=True)[:2]==baseline[:2]
    assert moon.play(ORD,ORDPLANNER,True,hold=True)[:2]==baseline[:2]
    reduced=moon.play(ORD,ORDPLANNER,True,reduced=True)
    assert reduced[1:]==baseline[1:]
    reduced[2].save(moon.OUT/'moon-reduced-motion.png')
    from emulator_terminal_save import Run,ENDINGS
    from profile_startup import symbols
    records=[]
    names=symbols(ORD.with_suffix('.noi'))
    for case in ('retirement','defeat'):
        for skip in (None,'a','b','start'):
            with TemporaryDirectory(prefix='quality-ending-') as tmp:
                local=Path(tmp)/'audit.gbc';shutil.copyfile(ORD,local)
                raw=subprocess.check_output([str(ORDPLANNER),'--terminal-'+case])
                local.with_suffix('.gbc.ram').write_bytes(raw)
                run=Run(local,ORDPLANNER,names,moon.OUT,case,'reference')
                p=run.p
                try:
                    p.button_press('a');p.tick(2);p.button_release('a')
                    start=None;frames=[];positions=[];saved=None
                    for elapsed in range(600):
                        p.tick(1,render=True)
                        if run.value('final_frames') and all(9<=a<=13 for a in p.memory[1,0x9800:0x9814]):
                            start=elapsed;break
                    assert start is not None
                    saved=cartridge(p)
                    snap(p,f'motion/{case}-intro')
                    frames.append(p.screen.image.copy());positions.append(bytes(p.memory[0xfe00:0xfea0]))
                    p.tick(12,render=True)
                    if skip:p.button_press(skip)
                    for elapsed in range(1,160):
                        p.tick(1,render=True)
                        if elapsed%4==0:
                            frames.append(p.screen.image.copy());positions.append(bytes(p.memory[0xfe00:0xfea0]))
                        if not run.value('final_frames') and ENDINGS[case][2] in screen_lines(p):break
                    else:raise AssertionError((case,'summary missing'))
                    if skip:p.button_release(skip)
                    p.tick(2,render=True)
                    assert ENDINGS[case][2] in screen_lines(p)
                    assert cartridge(p)==saved
                    snap(p,f'motion/{case}-summary')
                    if not skip:
                        frames.append(p.screen.image.copy())
                        frames[0].save(moon.OUT/f'{case}.gif',save_all=True,append_images=frames[1:],duration=67,loop=0)
                    records.append({'ending':case,'skip':skip,'accept_to_full_intro_frames':start+2,
                                    'after_12f_intro_to_summary_frames':elapsed,'oam_states':len(set(positions)),
                                    'animation_and_skip_sram_unchanged':True})
                finally:p.stop(save=False)
    (moon.OUT/'summary.json').write_text(json.dumps(records,indent=2)+'\n')
    print('PASS: native moon/retirement/defeat motion, skip/cold/held/reduced behavior and committed SRAM',flush=True)

def generation():
    records=[]
    for profile,source in [('ordinary',ORD),('integrated',ROM)]:
        with TemporaryDirectory(prefix='quality-generation-') as tmp:
            local=Path(tmp)/'audit.gbc';shutil.copyfile(source,local)
            p=boot(local)
            try:
                p.button_press('start');p.tick(2);p.button_release('start')
                begin=None
                for elapsed in range(6001):
                    p.tick(1,render=True)
                    rows=screen_lines(p)
                    if begin is None and rows[15]=='Creating galaxy...':
                        begin=elapsed;snap(p,f'opening/{profile}-generation')
                    if rows[17]=='SELECT: PORT INFO':break
                assert begin is not None and elapsed<6000
                snap(p,f'opening/{profile}-first-port')
                records.append({'profile':profile,'accept_to_generation_frames':begin+2,'accept_to_port_frames':elapsed+3})
            finally:p.stop(save=False)
    (OUT/'opening/generation.json').write_text(json.dumps(records,indent=2)+'\n')
    print('PASS: generated real new career in each shipping profile',records,flush=True)

def achievement_context():
    from emulator_achievement_integrated import browser
    with TemporaryDirectory(prefix='quality-ach-context-') as tmp:
        local=Path(tmp)/'audit.gbc';shutil.copyfile(ROM,local)
        shutil.copyfile(OUT/'achievement-profile.ram',local.with_suffix('.gbc.ram'))
        p=boot(local)
        try:
            before=cartridge(p);open_title_menu(p)
            snap(p,'achievements/context-active-career-menu')
            browser(p,2);press(p,'down');press(p,'down');press(p,'a');press(p,'a')
            snap(p,'achievements/context-title-explorer')
            for _ in range(4):press(p,'b')
            press(p,'a',settle=1200);open_hub_option(p,'CAREER');press(p,'left')
            press(p,'down');press(p,'down');press(p,'a');press(p,'a')
            snap(p,'achievements/context-career-explorer')
            assert cartridge(p)==before
            contact([('Saved active career','achievements/context-active-career-menu'),
                     ('Records: no active','achievements/context-title-explorer'),
                     ('Career: current 1/30','achievements/context-career-explorer')],
                    'comparisons/achievement-context')
            print('PASS: same saved active career, two browser contexts, unchanged SRAM',flush=True)
        finally:p.stop(save=False)

def legacy_edges():
    from emulator_achievement_legacy import expect,close_log,open_log
    from emulator_encounter_actions import wait_encounter_or_hub,safe_handle
    def travel(p,target):
        open_hub_option(p,'GALAXY MAP')
        for _ in range(120):
            if screen_lines(p)[14]==target:break
            press(p,'down',settle=20)
        else:raise AssertionError(('cannot select',target,screen_lines(p)))
        press(p,'a');expect(p,f'Target: {target}','Confirm voyage?')
        press(p,'a',settle=100)
        for _ in range(200):
            kind,detail=wait_encounter_or_hub(p)
            if kind=='hub':return
            assert kind=='encounter';safe_handle(p,detail)
        raise AssertionError('travel did not finish')
    for fixture,label in [(OUT/'achievement-profile.ram','none'),(OUT/'legacy-fixture.courier.ram','unread')]:
        with TemporaryDirectory(prefix='quality-legacy-edge-') as tmp:
            local=Path(tmp)/'audit.gbc';shutil.copyfile(ROM,local)
            shutil.copyfile(fixture,local.with_suffix('.gbc.ram'))
            p=boot(local)
            try:
                press(p,'a',settle=1200);press(p,'select');press(p,'right')
                before=cartridge(p);snap(p,f'legacy/{label}-quest-log')
                previous=p.screen.image.tobytes();press(p,'left')
                snap(p,f'legacy/{label}-left-no-dispatch')
                assert p.screen.image.tobytes()==previous and cartridge(p)==before
                if label=='none':continue
                press(p,'b');press(p,'select');press(p,'a',settle=1200);press(p,'select')
                expect(p,'Deliver manifest to','Limit: 3 jumps');rows=screen_lines(p)
                target,origin=rows[7],rows[10]
                press(p,'a');snap(p,'legacy/contract-accepted-travel');close_log_from_news=False
                for _ in range(3):press(p,'b')
                travel(p,target);open_log(p);snap(p,'legacy/contract-before-delivery')
                press(p,'a');snap(p,'legacy/contract-receipt');close_log(p)
                travel(p,origin);open_log(p);snap(p,'legacy/contract-before-payment');close_log(p)
                open_hub_option(p,'SHIPYARD');press(p,'a');press(p,'b')
                travel(p,target);open_log(p);expect(p,'Deadline missed','No payment due')
                snap(p,'legacy/contract-expired')
                before=cartridge(p);press(p,'a');assert cartridge(p)==before
                print('PASS: legacy no/unread gate, manifest, receipt, payment invitation and actual third-jump expiry',flush=True)
            finally:p.stop(save=False)

def ng_loss():
    results=[]
    for label in ('classic','ng'):
        with TemporaryDirectory(prefix='quality-rank-loss-') as tmp:
            local=Path(tmp)/'audit.gbc';shutil.copyfile(ROM,local)
            raw=(OUT/'ng-defeat-fixture.ram').read_bytes() if label=='ng' else subprocess.check_output([str(PLANNER),'--terminal-defeat'])
            local.with_suffix('.gbc.ram').write_bytes(raw)
            p=boot(local)
            try:
                press(p,'a',settle=1200);press(p,'a',settle=1200)
                assert 'SHIP DESTROYED' in screen_lines(p)
                press(p,'a')
                if label=='ng':press(p,'right')
                assert any('1. SHIP LOST' in row for row in screen_lines(p))
                snap(p,f'ng/{label}-defeat-ranking')
                attrs=list(p.memory[1,0x9840:0x9854])
                results.append({'board':label,'outcome_row_attributes':attrs,'outcome':screen_lines(p)[2]})
            finally:p.stop(save=False)
    (OUT/'ng/defeat-ranking-summary.json').write_text(json.dumps(results,indent=2)+'\n')
    contact([('Classic loss: danger','ng/classic-defeat-ranking'),('NG+ loss: info','ng/ng-defeat-ranking')],
            'comparisons/ranking-loss')
    print('PASS: actual native lethal round and recorded Classic/NG+ loss',results,flush=True)

def result_notices():
    import emulator_achievement_ng as suite
    from emulator_interrupted_save import select_bank
    suite.OUT=OUT/'ng'
    with TemporaryDirectory(prefix='quality-result-notice-') as tmp:
        local=Path(tmp)/'audit.gbc';shutil.copyfile(ROM,local)
        shutil.copyfile(OUT/'legacy-fixture.ram',local.with_suffix('.gbc.ram'))
        p=boot(local)
        try:
            select_bank(p,0,3)
            press(p,'down');classic=screen_lines(p);press(p,'b')
            suite.moon_prompt(p);press(p,'a',settle=1200)
            assert 'MOON CLAIMED' in screen_lines(p)
            raw=cartridge(p)
        finally:p.stop(save=False)
        suite.result_notices(local,raw,classic)
    print('PASS: fresh actual fifth moon and result award interruption/restore/cold acknowledgment',flush=True)

def setup_extras():
    from emulator_achievement_ng import setup,expect
    with TemporaryDirectory(prefix='quality-setup-extra-') as tmp:
        local=Path(tmp)/'audit.gbc';shutil.copyfile(ROM,local)
        shutil.copyfile(OUT/'legacy-fixture.ram',local.with_suffix('.gbc.ram'))
        p=boot(local)
        try:
            before=cartridge(p);setup(p);press(p,'a')
            expect(p,'UNUSED SKILL POINTS','Bonus points stay')
            snap(p,'ng/ng-unused-confirm')
            press(p,'a');expect(p,'START A NEW CAREER')
            snap(p,'opening/integrated-replacement')
            press(p,'b');expect(p,'NEW COMMANDER');assert cartridge(p)==before
        finally:p.stop(save=False)
    with TemporaryDirectory(prefix='quality-replace-ordinary-') as tmp:
        local=Path(tmp)/'audit.gbc';shutil.copyfile(ORD,local)
        local.with_suffix('.gbc.ram').write_bytes(subprocess.check_output([str(ORDPLANNER),'--initial-active']))
        p=boot(local)
        try:
            before=cartridge(p);open_title_menu(p);press(p,'start')
            assert 'START A NEW CAREER' in screen_lines(p)
            snap(p,'opening/ordinary-replacement')
            press(p,'b');assert cartridge(p)==before
        finally:p.stop(save=False)
    print('PASS: default unused-points confirmation and both replacement/cancel pages',flush=True)

if __name__=='__main__':globals()[sys.argv[1]]()
