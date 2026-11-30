#!/usr/bin/env python3
"""Paired solvency/strategy comparisons; no claims about human win rates."""
import argparse
from collections import Counter
from pathlib import Path
from statistics import median
import json
from summarize_playthrough import wilson

def load(path):
    rows = {}
    for line in Path(path).read_text().splitlines():
        if not line.strip():
            continue
        r = json.loads(line)
        key = (r["seed"], r["policy"], r["difficulty"], tuple(r["skills"]),
               r["skill_budget"], r["challenge_profile"], r["flea_start"])
        assert key not in rows and r["competitive_mode"] == 1 and not r["coverage_mode"]
        assert r["accepted"] + r["rejected"] == r["commands"]
        rows[key] = r
    assert rows
    return rows

def report(rows, name):
    rs = list(rows.values())
    n = len(rs)
    wins = sum(r["ending"] == 4 for r in rs)
    deaths = sum(r["ending"] == 3 for r in rs)
    stalls = Counter(r["port_detail"] for r in rs if r["stop"] == "port_stalled")
    assert all(r["port_detail"] != "not_stalled" for r in rs if r["stop"] == "port_stalled")
    recovery = {k:sum(r[k] for r in rs) for k in
                ("recovery_sales","recovery_ships","recovery_loans","mixed_loads","unfiltered_departures")}
    stops = dict(Counter(r["stop"] for r in rs))
    fleet = sum(r["flea_start_applied"] for r in rs)
    print(f"{name}: {wins}/{n} wins {wilson(wins,n)} deaths={deaths} "
          f"port_stalls={sum(stalls.values())} peak_worth_median={median(r['peak_port_worth'] for r in rs):.0f} "
          f"flea_applied={fleet}")
    print(f"  stall_details={dict(stalls)} stops={stops} recovery={recovery}")
    return wins

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("baseline")
    p.add_argument("resilient")
    args = p.parse_args()
    a,b = load(args.baseline),load(args.resilient)
    assert a.keys() == b.keys()
    assert all(r["policy_revision"] == 2 for r in a.values())
    assert all(r["policy_revision"] == 3 for r in b.values())
    print(f"Matched {len(a)} careers: {next(iter(a))[1:]}")
    old=report(a,"v2")
    new=report(b,"v3")
    gained=sum(a[k]["ending"]!=4 and b[k]["ending"]==4 for k in a)
    lost=sum(a[k]["ending"]==4 and b[k]["ending"]!=4 for k in a)
    assert new-old==gained-lost
    print(f"Paired wins gained={gained} lost={lost} net={new-old}")
if __name__ == "__main__":
    main()
