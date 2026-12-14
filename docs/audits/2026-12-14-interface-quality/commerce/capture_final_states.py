#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Fill audit ledger gaps using current planner SRAM and real controls."""
import argparse, hashlib, json, shutil, subprocess, sys
from pathlib import Path
from tempfile import TemporaryDirectory
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'scripts'))
from emulator_quest_offers_review import configure
configure(10,True)
from emulator_defeat_test import boot,press,screen_lines,open_hub_option
from emulator_interrupted_save import cartridge
from emulator_crew_test import select_shipyard,assert_contract_panel
cli=argparse.ArgumentParser();cli.add_argument('rom',type=Path);cli.add_argument('planner',type=Path);cli.add_argument('out',type=Path);args=cli.parse_args()
args.rom=args.rom.resolve();args.planner=args.planner.resolve();args.out.mkdir(parents=True,exist_ok=True)
records=[]
def run(name,fixture,action):
 out=args.out/name;out.mkdir(exist_ok=True);steps=[]
 raw=subprocess.check_output([str(args.planner),fixture])
 with TemporaryDirectory() as tmp:
  local=Path(tmp)/'audit.gbc';shutil.copyfile(args.rom,local);local.with_suffix('.gbc.ram').write_bytes(raw);p=boot(local)
  def snap(label):
   p.tick(1,render=True);p.screen.image.save(out/(label+'.png'));steps.append({'label':label,'rows':screen_lines(p),'sram_sha256':hashlib.sha256(cartridge(p)).hexdigest()})
  try:
   press(p,'a',1200);action(p,snap)
  finally:p.stop(save=False)
 records.append({'name':name,'fixture':fixture,'steps':steps});print('CAPTURED',name,flush=True)
def contracts(p,s):
 open_hub_option(p,'SHIPYARD');s('01-entry');select_shipyard(p,'CREW');assert_contract_panel(p,0,[7,5,5,5],{0});s('02-occupied')
 before=cartridge(p)
 for i in range(3):press(p,'down');s('03-vacant-'+str(i))
 press(p,'a');s('04-vacant-refused');assert cartridge(p)==before
 press(p,'down');press(p,'a',520);s('05-dismissed')
def market(p,s):
 open_hub_option(p,'MARKET');s('01-buy');press(p,'right');s('02-sell');press(p,'select');s('03-dump');press(p,'select');s('04-dump-max');press(p,'b');s('05-cancel')
 for _ in range(9):press(p,'down')
 s('06-unquoted');press(p,'a');s('07-unquoted-refused')
def average(p,s):
 press(p,'right');press(p,'a');s('01-route');press(p,'select');s('02-average');press(p,'a');s('03-compare');press(p,'a');s('04-average-restored');press(p,'b');s('05-route-restored')
run('contracts','--preview-crew',contracts)
run('market','--market-profit-terminal',market)
run('average','--average-browse-route',average)
(args.out/'summary.json').write_text(json.dumps({'rom_sha256':hashlib.sha256(args.rom.read_bytes()).hexdigest(),'cases':records},indent=2)+'\n')
