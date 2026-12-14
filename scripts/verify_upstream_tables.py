#!/usr/bin/env python3
"""Check source table numbers against original Palm 1.2.2, allowing two renamed goods."""
from pathlib import Path
import re
import sys
root=Path(sys.argv[1]); source=(root/"Src/Global.c").read_text(errors="replace")
header=(root/"Src/spacetrader.h").read_text(errors="replace")
adapted=Path("src/original_market.c").read_text()
ship_data=Path("src/ship_catalog.c").read_text()
macros=dict((k,int(v)) for k,v in re.findall(r"^\s*#define\s+(\w+)\s+(-?\d+)\b",header,re.M))
macros.update({"true":1,"false":0})
def num(s):
 s=s.strip().lstrip("+")
 return int(s) if re.fullmatch(r"-?\d+",s) else macros[s]
def table(text,typ,name):
 pattern=r"const\s+"+re.escape(typ)+r"\s+"+re.escape(name)+r"\[[^]]+\]\s*=\s*\{(.*?)\n\};"
 m=re.search(pattern,text,re.S)
 assert m, f"table missing: {name}"
 return [(n,[num(x) for x in xs.split(",") if x.strip()]) for n,xs in
   re.findall(r'\{\s*"([^"]+)"\s*,([^{}]+)\}',m.group(1))]
for before_type,before_name,after_type,after_name,count in (
 ("TRADEITEM","Tradeitem","STGood","st_goods",10),
 ("POLITICS","Politics","STPolitics","st_politics",17),
 ("SHIPTYPE","Shiptype","STShipType","st_shiptypes",15),
 ("WEAPON","Weapontype","STWeaponType","st_weapons",4),
 ("SHIELD","Shieldtype","STShieldType","st_shields",3),
 ("GADGET","Gadgettype","STGadgetType","st_gadgets",6)):
 a=table(source,before_type,before_name);b=table(adapted if before_type in ("TRADEITEM","POLITICS") else ship_data,after_type,after_name)
 if before_type=="GADGET":
  # NG+ equipment follows all six original, save-stable IDs.
  assert b[count:]==[("Smuggler's hold",[20000,5,0]),("Survey array",[800,0,0]),
                      ("Rescue cradle",[900,0,0]),("Salvage rig",[1200,0,0])]
  b=b[:count]
 assert len(a)==len(b)==count
 for (name,original),(new_name,new) in zip(a,b):
  expected={"Firearms":"Blasters","Narcotics":"Alien Crystals"}.get(name,name)
  assert new_name==expected and new==original,(name,new_name,original,new)
print("PASS: original numeric data match 10 goods, 17 governments, 15 ships, 4 weapons, 3 shields, 6 gadgets")
