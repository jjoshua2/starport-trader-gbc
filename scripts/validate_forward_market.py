#!/usr/bin/env python3
"""Exact paired validation of forward-market forecasts versus risk-reserve reference."""
import argparse
from statistics import median
from summarize_recovery_policy import load, report

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("reference")
    p.add_argument("candidate")
    p.add_argument("--seed",type=int,required=True)
    p.add_argument("--seeds",type=int,required=True)
    p.add_argument("--skills",required=True)
    p.add_argument("--profile",choices=("classic","impossible-plus-v2"),required=True)
    a=p.parse_args()
    skills=tuple(map(int,a.skills.split(",")))
    expected={(seed,"merchant",4,skills,sum(skills),a.profile,0)
              for seed in range(a.seed,a.seed+a.seeds)}
    tables=[load(a.reference),load(a.candidate)]
    for mask,data in zip((19,51),tables):
        assert set(data)==expected,"missing or unexpected seed/build/profile"
        assert all(r["policy_revision"]==7 and r["focus_mask"]==mask for r in data.values())
        assert all(r["voyages"]<=1000 or r["stop"]=="moon" for r in data.values())
        assert all(0<=r["risk_limited_legs"]<=r["voyages"] for r in data.values())
        assert all((r["risk_reserved"]>0)==(r["risk_limited_legs"]>0) for r in data.values())
        assert all(0<=r.get("forward_market_legs",0)<=r["voyages"] for r in data.values())
        if mask==19: assert all(not r.get("forward_market_legs",0) for r in data.values())
        report(data,f"mask {mask}")
    left,right=tables
    assert any(r["forward_market_legs"] for r in right.values()),"forward market policy never exercised"
    for cap in (250,500,750,1000):
        def won(r): return r["ending"]==4 and r["voyages"]<=cap
        gained=sum(not won(left[k]) and won(right[k]) for k in expected)
        lost=sum(won(left[k]) and not won(right[k]) for k in expected)
        print(f"cap={cap} gained={gained} lost={lost} net={gained-lost}")
    both=[k for k in expected if left[k]["ending"]==right[k]["ending"]==4]
    if both: print(f"both won={len(both)} median paired voyage change={median(right[k]['voyages']-left[k]['voyages'] for k in both)}")
    print("PASS: exact paired forward-market matrix")
if __name__=="__main__":
    main()
