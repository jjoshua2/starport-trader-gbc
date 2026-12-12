#!/usr/bin/env python3
"""Run paired merchant opening policies against the same production-engine seeds."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from collections import Counter
from pathlib import Path
from statistics import median
import subprocess

from summarize_playthrough import wilson
from summarize_recovery_policy import load

BUILDS = (
    ("hard", 3, (7, 2, 8, 3), "classic"),
    ("impossible", 4, (7, 2, 8, 3), "classic"),
    ("pilot20", 4, (10, 1, 5, 4), "classic"),
    ("engineer22", 4, (10, 1, 5, 6), "impossible-plus-v2"),
    ("engineer25", 4, (10, 1, 5, 9), "impossible-plus-v2"),
    ("trader25", 4, (10, 1, 10, 4), "impossible-plus-v2"),
)


PLUS20 = ("engineer20", 4, (10, 1, 5, 4), "impossible-plus-v2")


def run_block(args, build, first, count, mask):
    name, difficulty, skills, profile = build
    path = args.output / f"{name}-{first}-{mask}.jsonl"
    command = [str(args.runner), "--competitive", "--diagnose-stalls",
               "--policy", "merchant", "--difficulty", str(difficulty),
               "--skills", ",".join(map(str, skills)), "--skill-budget", str(sum(skills)),
               "--focus-growth", str(mask), "--seed", str(first), "--seeds", str(count),
               "--max-voyages", "1000", "--max-days", "1500", "--max-commands", "100000",
               "--save-every", "0", "--corrupt-every", "0"]
    if profile != "classic":
        command += ["--challenge", profile]
    with path.open("x") as stream:
        subprocess.run(command, stdout=stream, check=True)
    rows = load(path)
    expected = {(seed, "merchant", difficulty, skills, sum(skills), profile, 0)
                for seed in range(first, first + count)}
    if rows.keys() != expected:
        raise ValueError(f"{path}: unexpected seed or build matrix")
    for key, row in rows.items():
        if (row["focus_mask"] != mask or row["policy_revision"] != 7 or
                row["ending"] not in (0, 3, 4) or row["voyages"] > 1000):
            raise ValueError(f"{path}: unexpected mode or ending for {key}")
    return rows


def report(name, old, new, masks):
    for mask, rows in zip(masks, (old, new)):
        wins = [r["voyages"] for r in rows.values() if r["ending"] == 4]
        stops = Counter(r["stop"] for r in rows.values())
        print(f"{name} mask {mask}: {len(wins)}/{len(rows)} {wilson(len(wins), len(rows))}"
              f" median winning voyages={median(wins) if wins else '-'} stops={dict(stops)}")
    for cap in (300, 600, 1000):
        left, right = ({k for k, r in rows.items() if r["ending"] == 4 and r["voyages"] <= cap}
                       for rows in (old, new))
        print(f"  by {cap} voyages: {len(left)} -> {len(right)},"
              f" gained={len(right-left)} lost={len(left-right)}")
    delta = [new[k]["voyages"] - old[k]["voyages"] for k in old
             if old[k]["ending"] == new[k]["ending"] == 4]
    if delta:
        print(f"  mutual wins={len(delta)}, median paired voyage change={median(delta)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory for the raw paired samples")
    parser.add_argument("--runner", type=Path, default=Path("build/test_playthrough-lab"))
    parser.add_argument("--seed", type=int, default=13900000)
    parser.add_argument("--seeds", type=int, default=500)
    parser.add_argument("--compare-loops", action="store_true",
                        help="compare masks 19, 83 and 211 and include 20-point Impossible+ v2")
    args = parser.parse_args()
    masks = (19, 83, 211) if args.compare_loops else (19, 83)
    if args.seed < 0 or args.seeds < 1 or args.seed + args.seeds > 2**32:
        parser.error("invalid seed interval")
    args.output.mkdir(parents=True)
    builds = BUILDS + (PLUS20,) if args.compare_loops else BUILDS
    for build in builds:
        results = {mask: {} for mask in masks}
        for offset in range(0, args.seeds, 50):
            first, count = args.seed + offset, min(50, args.seeds - offset)
            for mask, rows in results.items():
                rows.update(run_block(args, build, first, count, mask))
        for before, after in zip(masks, masks[1:]):
            report(build[0], results[before], results[after], (before, after))


if __name__ == "__main__":
    main()
