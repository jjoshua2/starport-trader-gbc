#!/usr/bin/env python3
"""Exact paired validation for the shortlisted policy and risk reserve."""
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
    for mask,data in zip((3,19),tables):
        assert set(data)==expected,"missing or unexpected seed/build/profile"
        assert all(r["policy_revision"]==7 and r["focus_mask"]==mask for r in data.values())
        assert all(r["voyages"]<=1000 or r["stop"]=="moon" for r in data.values())
        assert all(0<=r["risk_limited_legs"]<=r["voyages"] for r in data.values())
        assert all((r["risk_reserved"]>0)==(r["risk_limited_legs"]>0) for r in data.values())
        if mask==3: assert all(not r["risk_reserved"] for r in data.values())
        report(data,f"mask {mask}")
    left,right=tables
    assert any(r["risk_limited_legs"] for r in right.values()),"risk reserve never exercised"
    for cap in (250,500,750,1000):
        def won(r): return r["ending"]==4 and r["voyages"]<=cap
        gained=sum(not won(left[k]) and won(right[k]) for k in expected)
        lost=sum(won(left[k]) and not won(right[k]) for k in expected)
        print(f"cap={cap} gained={gained} lost={lost} net={gained-lost}")
    both=[k for k in expected if left[k]["ending"]==right[k]["ending"]==4]
    if both: print(f"both won={len(both)} median paired voyage change={median(right[k]['voyages']-left[k]['voyages'] for k in both)}")
    print("PASS: exact paired risk-budget matrix")
if __name__=="__main__":
    main()
