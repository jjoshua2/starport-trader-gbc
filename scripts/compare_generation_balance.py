#!/usr/bin/env python3
"""Compare generated galaxy distributions, not individual seed outcomes."""
import json
import sys
from pathlib import Path

def read(path):
    lines = Path(path).read_text().splitlines()
    for line in lines:
        if not line.startswith("GALAXY_STATS "):
            print(line)
    return json.loads(next(line[13:] for line in lines if line.startswith("GALAXY_STATS ")))

def main():
    print("REFERENCE:")
    old = read(sys.argv[1])
    print("CANDIDATE:")
    new = read(sys.argv[2])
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
    # Check the conditional joint distribution of tech/government, not
    # only the marginal tech histogram. All valid pairs have equal weight.
    for i,(a,b) in enumerate(zip(old["market_pairs"],new["market_pairs"])):
        if not a:
            assert b == 0, ("new invalid market",i,b)
        else:
            assert abs(a-b) <= 0.12*a, ("market pair drift >12%",i,a,b)
    for i,(a,b) in enumerate(zip(old["timed"],new["timed"])):
        print(f"Timed quest {i}: {a} -> {b}")
        for field in ("within_gnat","within_catalog","within_compactor","late_even_upgrade"):
            # Preserve the chance of meeting the deadline; old generation
            # itself may occasionally produce impossible timed quests.
            assert abs(a[field]-b[field]) <= 0.04*graphs, ("deadline rate drift >4pp",i,field,a,b)
    print("PASS: comparable range mix, starting options, upgrade shortcuts, market distribution and timed quest feasibility")

if __name__ == "__main__":
    main()
