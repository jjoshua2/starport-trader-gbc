#!/usr/bin/env python3
"""Compare generated galaxy distributions, not individual seed outcomes."""
import argparse
import json
import math
import sys
from pathlib import Path

def read(path):
    lines = Path(path).read_text().splitlines()
    for line in lines:
        if not line.startswith("GALAXY_STATS "):
            print(line)
    records = [line[13:] for line in lines if line.startswith("GALAXY_STATS ")]
    if len(records) != 1:
        raise ValueError(f"{path}: expected exactly one galaxy summary, got {len(records)}")
    return json.loads(records[0])

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--require-graphs", type=int)
    parser.add_argument("paths", nargs="+")
    args = parser.parse_args()
    if len(args.paths) not in (1, 2):
        parser.error("Supply one route-audit log or a reference/candidate pair")
    if len(args.paths) == 1 and args.require_graphs is None:
        parser.error("A single log requires --require-graphs")
    old = read(args.paths[0])
    new = read(args.paths[1]) if len(args.paths) == 2 else old
    if args.require_graphs is not None:
        for stats in (old, new):
            if stats["graphs"] != args.require_graphs or stats["worlds"] != args.require_graphs * 120:
                raise ValueError(f"Incomplete graph audit: {stats['graphs']} graphs, {stats['worlds']} worlds")
        print(f"PASS: expected {args.require_graphs} complete galaxies per input")
    if len(args.paths) == 1:
        return
    assert old["graphs"] == new["graphs"]
    graphs, worlds = old["graphs"], old["worlds"]
    assert worlds == new["worlds"]
    print(f"Compared {graphs} galaxies per generator.")
    # These are proposed balance guardrails, not original-game hard rules.
    # Large enough ensembles distinguish material changes from seed noise.
    for i,label in enumerate(("8–12 (incl. truncated 7)", "13–14", "15–17", "18–20")):
        a,b = (2 * x["bands"][i] / worlds for x in (old,new))
        print(f"{label} parsec neighbors/world: {a:.3f} -> {b:.3f}")
        assert abs(b-a) <= 0.08 * a, ("distance band drift >8%",label,a,b)
    for i,tank in enumerate((14,17,18,20)):
        a,b = (x["hop_sum"][i] / (worlds-graphs) for x in (old,new))
        print(f"Mean starting port shortest path, tank {tank}: {a:.3f} -> {b:.3f} jumps")
        assert abs(b-a) <= 0.08 * a, ("hop distribution drift >8%",tank,a,b)
    for key in ("start_direct_sum","start_route_sum"):
        a,b = (x[key]/graphs for x in (old,new))
        print(f"{key}/career: {a:.3f} -> {b:.3f}")
        assert abs(b-a) <= 0.08*a
    print(f"Minimum direct starting choices: {old['min_start_direct']} -> {new['min_start_direct']}")
    print(f"Worlds with <=1 direct Gnat neighbor: {old['degree_one_or_less']} -> {new['degree_one_or_less']}")
    # There are 500 distinct seeds in a 2500-graph audit: difficulty
    # changes stock values but repeats the geometry/market draw stream.
    # Do not treat all 300,000 observations as independent. Check aggregate
    # distribution drift and marginals, and compare each candidate cell
    # against the actual uniform target, not another noisy individual cell.
    a,b = old["market_pairs"],new["market_pairs"]
    assert sum(a)==sum(b)==worlds
    support=[i for i,n in enumerate(a) if n]
    assert all((b[i]>0)==(a[i]>0) for i in range(len(a)))
    k=len(support)
    assert k==81,k
    expected=worlds/k
    def tv(x,y):
        return sum(abs(v-w) for v,w in zip(x,y))/(2*worlds)
    ideal=[expected if n else 0 for n in a]
    joint=tv(a,b)
    before,after=tv(a,ideal),tv(b,ideal)
    print(f"Market joint distribution TV distance: {joint:.2%}; reference vs uniform {before:.2%}; candidate vs uniform {after:.2%}")
    assert joint<=0.04 and after<=0.03,(joint,after)
    independent_expected=expected/5
    # Five-sigma cell deviation allowance covers the many simultaneous
    # comparisons at the actual distinct-seed sample size. This is a
    # practical guardrail, not a formal independent-sampling claim.
    tolerance=max(0.15,5*math.sqrt((1-1/k)/independent_expected))
    worst=max(abs(b[i]-expected)/expected for i in support)
    print(f"Largest candidate pair deviation from uniform: {worst:.2%} (limit {tolerance:.2%})")
    assert worst<=tolerance,(worst,tolerance)
    for label,n,group in (("tech",8,lambda i:i%8),("government",17,lambda i:i//8)):
        old_m=[sum(v for i,v in enumerate(a) if group(i)==j) for j in range(n)]
        new_m=[sum(v for i,v in enumerate(b) if group(i)==j) for j in range(n)]
        delta=tv(old_m,new_m)
        print(f"{label} marginal TV distance: {delta:.2%}")
        assert delta<=0.02,(label,delta)
    for i,(a,b) in enumerate(zip(old["timed"],new["timed"])):
        print(f"Timed quest {i}: {a} -> {b}")
        for field in ("within_gnat","within_catalog","within_compactor","late_even_upgrade"):
            # Preserve the chance of meeting the deadline; old generation
            # itself may occasionally produce impossible timed quests.
            assert abs(a[field]-b[field]) <= 0.04*graphs, ("deadline rate drift >4pp",i,field,a,b)
    print("PASS: comparable range mix, starting options, upgrade shortcuts, market distribution and timed quest feasibility")

if __name__ == "__main__":
    main()
