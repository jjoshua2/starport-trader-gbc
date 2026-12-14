#!/usr/bin/env python3
"""Current-codec fixtures, real controller captures; never edit ROM/game RAM."""
import argparse, hashlib, json, shutil, subprocess, sys
from pathlib import Path
from tempfile import TemporaryDirectory
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'scripts'))
from emulator_quest_offers_review import configure
configure(10,True)
from emulator_defeat_test import boot,press,screen_lines,open_hub_option
from emulator_interrupted_save import cartridge
from profile_startup import symbols

cli=argparse.ArgumentParser();cli.add_argument('rom',type=Path);cli.add_argument('planner',type=Path)
cli.add_argument('out',type=Path);args=cli.parse_args()
args.rom=args.rom.resolve();args.planner=args.planner.resolve();args.out.mkdir(parents=True,exist_ok=True)
names=symbols(args.rom.with_suffix('.noi'));address=names['st_main_game'][1]
reports=[]
def digest(v):return hashlib.sha256(v).hexdigest()

def run(name,fixture,fn):
    out=args.out/name;out.mkdir(parents=True,exist_ok=True)
    raw=subprocess.check_output([str(args.planner),fixture])
    size=json.loads(subprocess.check_output([str(args.planner),'--initial-state'],input=raw[:8192]))['game_bytes']
    steps=[]
    with TemporaryDirectory(prefix='quality-finance-') as tmp:
        local=Path(tmp)/'audit.gbc';shutil.copyfile(args.rom,local);local.with_suffix('.gbc.ram').write_bytes(raw)
        p=boot(local)
        def snap(label):
            p.tick(1,render=True);p.screen.image.save(out/(label+'.png'))
            steps.append({'label':label,'rows':screen_lines(p),'sram_sha256':digest(cartridge(p)),
                          'game_sha256':digest(bytes(p.memory[address:address+size]))})
        def tap(key,label,settle=240):
            press(p,key,settle);snap(label)
        try:
            press(p,'a',1200)
            fn(p,snap,tap)
        except Exception:
            snap('failure');raise
        finally:
            p.stop(save=False)
            record={'name':name,'fixture':fixture,'steps':steps}
            (out/'record.json').write_text(json.dumps(record,indent=2)+'\n');reports.append(record)
    print('CAPTURED',name,flush=True)

def bank_zero(p,snap,tap):
    open_hub_option(p,'BANK');snap('01-bank-no-debt')
    tap('select','02-repay-with-no-debt')
    tap('down','03-edit-repay-with-no-debt')
    tap('a','04-borrow-500')
    tap('up','05-borrow-editor')
    tap('right','06-borrow-step')
    tap('select','07-borrow-maximum')
    tap('select','08-borrow-zero')
    tap('b','09-cancel-borrow')
    tap('down','10-repay-editor')
    tap('select','11-repay-maximum')
    tap('b','12-cancel-repay')
    tap('right','13-coverage-no-pod-poor')

def bank_limit(p,snap,tap):
    open_hub_option(p,'BANK');snap('01-bank')
    tap('a','02-refused-quick-loan')
    tap('up','03-refused-loan-editor')

def bank_no_cash(p,snap,tap):
    open_hub_option(p,'BANK');snap('01-bank-cash-and-debt')
    tap('select','02-partial-repayment')
    p.tick(700);snap('03-no-cash-still-debt')
    tap('select','04-repay-with-no-cash')
    tap('down','05-edit-repay-with-no-cash')

def coverage(p,snap,tap):
    open_hub_option(p,'BANK');tap('right','01-coverage-available')
    tap('a','02-installed-policy-off')
    tap('a','03-insured')
    tap('a','04-policy-ended')
    tap('b','05-back-bank')

def service(p,snap,tap):
    open_hub_option(p,'SERVICE SHIP');snap('01-service-both')
    tap('up','02-service-repair');tap('up','03-service-fuel')
    tap('down','04-service-repair');tap('down','05-service-both')
    tap('b','06-cancel-service')
    open_hub_option(p,'SHIPYARD');snap('07-shipyard')
    tap('down','08-shipyard-repair');tap('up','09-shipyard-fuel')
    tap('right','10-service-shortcut')
    tap('a','11-service-result',520)
    tap('a','12-service-repeat',520)
    tap('b','13-service-return')

run('bank-no-debt','--compact-stock',bank_zero)
run('bank-debt-limit','--bank-ledger-large',bank_limit)
run('bank-credit-cap','--service-rich',bank_limit)
run('bank-no-cash','--voyage-fee-blocked',bank_no_cash)
run('coverage-policy','--service-ui-pod-exact',coverage)
for label,fixture in [('partial','--quick-service'),('rich','--service-rich'),('full','--compact-stock'),('zero','--service-ui-hire-free')]:
    run('service-'+label,fixture,service)
(args.out/'summary.json').write_text(json.dumps({'source':'0cf671be0039e02a9bec41dffc7ac3752ef7e2e0',
 'rom_sha256':digest(args.rom.read_bytes()),'cases':reports},indent=2)+'\n')
