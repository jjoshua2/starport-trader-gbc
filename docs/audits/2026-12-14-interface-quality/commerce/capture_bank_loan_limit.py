#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
import hashlib,json,shutil,subprocess,sys
from tempfile import TemporaryDirectory
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'scripts'))
from emulator_quest_offers_review import configure
configure(10,True)
from emulator_defeat_test import boot,press,screen_lines,open_hub_option
from emulator_interrupted_save import cartridge
from profile_startup import symbols
rom=Path(sys.argv[1]).resolve();planner=Path(sys.argv[2]).resolve();out=Path(sys.argv[3]);out.mkdir(parents=True,exist_ok=True)
raw=subprocess.check_output([str(planner),'--departure-debt'])
game=subprocess.check_output([str(planner),'--departure-game'],input=raw[:8192])
meta=json.loads(subprocess.check_output([str(planner),'--departure-state'],input=game));assert meta['credits']==20000 and meta['debt']==100501 and meta['loan']==0,meta
addr=symbols(rom.with_suffix('.noi'))['st_main_game'][1]
steps=[]
with TemporaryDirectory() as tmp:
 local=Path(tmp)/'loan.gbc';shutil.copyfile(rom,local);local.with_suffix('.gbc.ram').write_bytes(raw);p=boot(local)
 try:
  press(p,'a',1200);open_hub_option(p,'BANK')
  for label,key in [('01-entry',None),('02-quick-loan','a'),('03-loan-editor','up')]:
   if key:press(p,key,240)
   p.tick(1,render=True);p.screen.image.save(out/(label+'.png'))
   steps.append({'label':label,'rows':screen_lines(p),'sram_sha256':hashlib.sha256(cartridge(p)).hexdigest(),'game_sha256':hashlib.sha256(bytes(p.memory[addr:addr+meta['game_bytes']])).hexdigest()})
 finally:p.stop(save=False)
assert len({x['sram_sha256'] for x in steps})==len({x['game_sha256'] for x in steps})==1
(out/'record.json').write_text(json.dumps({'fixture':'--departure-debt','state':meta,'steps':steps},indent=2)+'\n')
print('CAPTURED isolated loan-limit: cash20000/debt100501/loan0; game and full SRAM unchanged')
