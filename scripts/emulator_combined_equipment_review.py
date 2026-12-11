#!/usr/bin/env python3
"""Compare the consolidated ROM with its exact equipment/loadout parent.
Both variants use the already-approved panel design; this is a strict
regression check, not another redesign. Real controller and SRAM checks
are inherited from the individual native capture helpers.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from pathlib import Path
from PIL import Image
from emulator_equipment_panel_review import capture as equipment
from emulator_loadout_review import capture as loadout

def identical(a,b,names):
    for name in names:
        with Image.open(a/name) as x, Image.open(b/name) as y:
            assert x.size==y.size==(160,144),name
            assert x.convert("RGB").tobytes()==y.convert("RGB").tobytes(),name

def compare(before,after,planner,out):
    a,b=out/"catalog-before",out/"catalog-after"
    old=equipment(before,planner,a,True)
    new=equipment(after,planner,b,True)
    assert old==new and old
    files=sorted(p.name for p in a.glob("*.png"))
    assert len(files)==len(old) and files==sorted(p.name for p in b.glob("*.png"))
    identical(a,b,files)
    print(f"PASS: {len(files)} native equipment screens pixel-identical after consolidation")
    a,b=out/"loadout-before",out/"loadout-after"
    old=loadout(before,planner,a,True)
    new=loadout(after,planner,b,True)
    # The fresh-career fixture generates its world from a title-input
    # sample, which may differ with code placement and sound timing.
    # Its complete slot/condition fields still have to match; the two
    # saved fixture screens must also have identical full native pixels.
    assert old==new and len(old)==3,(old,new)
    identical(a,b,("equipment-overview.png","equipment-sale-preview.png"))
    print("PASS: three loadout states preserve slot/condition values, two matched saved-fixture screens pixel-identical")

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    for name in ("before","after","planner","out"):parser.add_argument(name,type=Path)
    p=parser.parse_args()
    compare(p.before,p.after,p.planner,p.out)
