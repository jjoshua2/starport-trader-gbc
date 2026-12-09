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
    pattern=r'^ST_ACH\((\d+), (\w+), "([^"]+)", "[^"]+", (\d), (\d)\)$'
    defs=[(int(m[1]),m[3]) for line in (Path(__file__).resolve().parents[1]/"tests/achievement_catalog.def").read_text().splitlines() if (m:=re.match(pattern,line))]
    assert [idx for idx,_ in defs]==list(range(64))
    counts=Counter()
    profiles={}
    for row in rows:
        profiles[row["policy"]]=row["achievement_profile"]
        mask=row["achievement_career"]
        assert len(mask)==8
        # Independent literal contract: classic speed victory includes day 200.
        assert bool(mask[51//8] & (1 << (51%8))) == (row["ending"]==4 and row["days"]<=200)
        assert sum(row["skills"])==20
        assert row["achievement_destroyed_opponents"]>=row["outcomes"][3]
        assert bool(mask[46//8] & (1 << (46%8))) == (row["ending"]==4 and not row["kills"] and not row["achievement_destroyed_opponents"])
        assert bool(mask[47//8] & (1 << (47%8))) == (row["ending"]==4 and row["difficulty"]==4)
        for idx,title in defs:
            if mask[idx//8]&(1<<(idx%8)):
                counts[idx]+=1
    print(f"{len(rows)} careers; {len(defs)} implemented achievements")
    for idx,title in defs:
        if idx in (0,13,40,48,50,63):
            earned=sum(bool(mask[idx//8]&(1<<(idx%8))) for mask in profiles.values())
            print(f"{title:20} {earned}/{len(profiles)} simulated profiles (aggregate)")
        else:print(f"{title:20} {counts[idx]:5}/{len(rows)} ({100*counts[idx]/len(rows):5.1f}%)")

if __name__=="__main__":
    main()
