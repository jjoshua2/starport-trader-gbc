#!/usr/bin/env python3
"""Verify exact matched-seed coverage and compare the two shortlisted policies."""
import argparse
from statistics import median
from summarize_recovery_policy import load, report

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("baseline")
    p.add_argument("news")
    p.add_argument("news_finance")
    p.add_argument("--seed", type=int, required=True)
    p.add_argument("--seeds", type=int, required=True)
    p.add_argument("--skills", required=True)
    p.add_argument("--profile", choices=("classic", "impossible-plus-v2"), required=True)
    a = p.parse_args()
    skills = tuple(map(int, a.skills.split(",")))
    expected = {(seed, "merchant", 4, skills, sum(skills), a.profile, 0)
                for seed in range(a.seed, a.seed+a.seeds)}
    tables = [load(path) for path in (a.baseline, a.news, a.news_finance)]
    labels = ("adaptive v5", "news only", "news + financing")
    for data, rev, mask, label in zip(tables, (5,7,7), (0,2,3), labels):
        assert set(data) == expected, (label, "missing/unexpected career keys")
        assert all(r["policy_revision"] == rev and r.get("focus_mask", 0)==mask
                   for r in data.values()), (label, "wrong variant")
        assert all(r["voyages"] <= 1000 or r["stop"]=="moon"
                   for r in data.values())
        report(data,label)
    for i,j in ((0,1),(0,2),(1,2)):
        left,right=tables[i],tables[j]
        print(f"{labels[i]} -> {labels[j]}")
        for cap in (250,500,750,1000):
            def won(r): return r["ending"]==4 and r["voyages"]<=cap
            gained=sum(not won(left[k]) and won(right[k]) for k in expected)
            lost=sum(won(left[k]) and not won(right[k]) for k in expected)
            print(f"  cap={cap} paired_gain={gained} paired_loss={lost} net={gained-lost}")
        both=[k for k in expected if left[k]["ending"]==right[k]["ending"]==4]
        if both:
            print(f"  both won={len(both)} median voyage change="
                  f"{median(right[k]['voyages']-left[k]['voyages'] for k in both)}")
    print("PASS: exact expected seed/build/profile/mask matrix")

if __name__ == "__main__":
    main()
