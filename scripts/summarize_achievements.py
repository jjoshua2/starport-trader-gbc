#!/usr/bin/env python3
"""Measure proposed achievement frequency on real-command classic careers."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("path")
    p.add_argument("--compare", help="Non-instrumented run with identical seeds")
    args=p.parse_args()
    rows=[json.loads(x) for x in Path(args.path).read_text().splitlines() if x.strip()]
    assert rows
    if args.compare:
        baseline=[json.loads(x) for x in Path(args.compare).read_text().splitlines() if x.strip()]
        assert baseline==[{k:v for k,v in row.items() if not k.startswith("achievement_")} for row in rows], "observer changed gameplay"
        print(f"PASS: {len(rows)} instrumented careers produced identical gameplay telemetry")
    pattern=r'^ST_ACH\((\d+), (\w+), "([^"]+)", "[^"]+", (\d), (\d), (\d)\)$'
    defs=[(int(m[1]),m[3],int(m[4])) for line in (Path(__file__).resolve().parents[1]/"tests/achievement_catalog.def").read_text().splitlines() if (m:=re.match(pattern,line))]
    assert len(defs)==64
    counts=Counter()
    profiles={}
    for row in rows:
        profiles[row["policy"]]=row["achievement_profile"]
        mask=row["achievement_career"]
        assert len(mask)==16
        # Independent literal contract: classic speed victory includes day 200.
        assert bool(mask[51//8] & (1 << (51%8))) == (row["ending"]==4 and row["days"]<=200)
        for idx,title,active in defs:
            if mask[idx//8]&(1<<(idx%8)):
                assert active
                counts[idx]+=1
    print(f"{len(rows)} careers; {sum(x[2] for x in defs)} implemented achievements")
    for idx,title,active in defs:
        if not active:continue
        if idx in (0,13,40,48,50,63):
            earned=sum(bool(mask[idx//8]&(1<<(idx%8))) for mask in profiles.values())
            print(f"{title:20} {earned}/{len(profiles)} simulated profiles (aggregate)")
        else:print(f"{title:20} {counts[idx]:5}/{len(rows)} ({100*counts[idx]/len(rows):5.1f}%)")

if __name__=="__main__":
    main()
