#!/usr/bin/env python3
"""Check grouped quest assets in the linked cartridge, not merely source alignment."""
import argparse
import json
from pathlib import Path
import re
from report_rom_banks import bank_budget

ROOT=Path(__file__).resolve().parents[1]

def payloads(scene):
    name=scene["id"]+"_offer"
    source=(ROOT/"src"/(name+"_tiles.h")).read_text()
    for suffix in ("tiles","map","attrs"):
        m=re.search(r"\b"+name+"_"+suffix+r"\[(\d+)u\]=\{([^}]+)\}",source)
        assert m,(name,suffix)
        data=bytes(map(int,re.findall(r"\d+",m[2])))
        assert len(data)==int(m[1]) and len(data)%16==0,(name,suffix,len(data))
        yield name+"_"+suffix,data

def verify(rom_path,map_path,bank):
    rom=rom_path.read_bytes()
    assert len(rom)%16384==0
    rows=bank_budget(map_path.read_text(),len(rom)//16384)
    budget=rows[bank]
    scenes=[s for s in json.loads((ROOT/"scripts/quest_scenes.json").read_text()) if s["bank"]==bank]
    assert len(scenes)>1
    data=rom[bank*16384:bank*16384+budget["code_bytes"]]
    spans=[]
    for scene in scenes:
        for name,payload in payloads(scene):
            # DMA requires a 16-byte aligned source entirely inside its
            # mapped ROM bank. Reject ambiguous/overlapping placements.
            locations=[i for i in range(0,len(data)-len(payload)+1,16) if data.startswith(payload,i)]
            assert len(locations)==1,(bank,name,locations)
            start=locations[0];end=start+len(payload)
            assert all(end<=lo or start>=hi for lo,hi,_ in spans),(name,spans)
            spans.append((start,end,name))
            print(f"Bank {bank}, {name}: {0x4000+start:#06x}, {len(payload)} bytes")
    raw=sum(hi-lo for lo,hi,_ in spans)
    assert raw<=12288
    assert budget["code_bytes"]<=16384
    print(f"PASS: bank {bank} packs {len(scenes)} scenes; {raw} aligned asset bytes, "
          f"{budget['code_bytes']} total linked bytes, {budget['free_tail_bytes']} free")

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("rom",type=Path);p.add_argument("map",type=Path);p.add_argument("bank",type=int)
    args=p.parse_args()
    verify(args.rom,args.map,args.bank)
