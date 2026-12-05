#!/usr/bin/env python3
"""Matched-seed modifier win rates and actual victory/achievement integrity."""
import json
import sys
from pathlib import Path
from collections import Counter
from summarize_playthrough import wilson

def has(mask, i):
    return bool(mask[i//8] & (1 << (i%8)))

def main():
    seeds = None
    for path in sorted(map(Path, sys.argv[1:])):
        rows = [json.loads(line) for line in path.read_text().splitlines() if line]
        assert rows
        keys = {r["seed"] for r in rows}
        assert len(keys) == len(rows)
        if seeds is None: seeds = keys
        assert keys == seeds
        wins = quick = 0
        masks = Counter()
        for r in rows:
            mode = r.get("challenge_mode", 0)
            mask = r.get("challenge_mask", 0)
            win = r["ending"] == 4
            wins += win
            masks[mask] += 1
            career = r["achievement_career"]
            assert has(career, 34) == win
            eligible_quick = win and mode in (0,1,2,3) and r["days"]<=200
            assert has(career,51) == eligible_quick
            quick += eligible_quick
            for d in range(5):
                assert has(career, 35+d) == (win and mode == 0 and d == r["difficulty"])
            for j in range(4):
                assert has(career, 42+j) == (win and mode in (1,2) and mask == (1<<j))
            assert not has(career,46) and not has(career,47)
            assert has(career, 41) == (win and mode == 2)
            assert has(career, 49) == (win and mode == 3)
            assert not has(career, 48)
            if mode == 2: assert mask and not mask & (mask-1)
        if path.stem == "hard-plus": assert set(masks) == {1,2,4}, masks
        stalls = sum(r["stop"] == "port_stalled" for r in rows)
        deaths = sum(r["ending"] == 3 for r in rows)
        unfinished = sum(r["ending"] not in (2,3,4) for r in rows)
        print(f"{path.stem:22} {wins:3}/{len(rows)} {wilson(wins,len(rows))} moonshot={quick} unfinished={unfinished} stalls={stalls} deaths={deaths} masks={dict(masks)}")
    print("PASS: matched seeds, actual modifier victories, no classic mastery contamination")
if __name__ == "__main__":
    main()
