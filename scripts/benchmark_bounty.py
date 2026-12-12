#!/usr/bin/env python3
"""Compare legal Navy careers with identical seeds, skills and time limits."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from statistics import median
import subprocess

from summarize_playthrough import wilson
from summarize_recovery_policy import load

LEVELS = ("beginner", "easy", "normal", "hard", "impossible", "impossible-plus-v2")
STRATEGIES = {
    "classic": ("navy", 2, ()),
    "resilient": ("navy", 3, ("--resilient",)),
    "hunter": ("navy", 8, ("--bounty-hunter",)),
    "merchant": ("merchant", 7, ("--focus-growth", "211")),
}
SKILLS = (7, 7, 2, 4)


def run_block(args, level, strategy, first):
    role, revision, flags = STRATEGIES[strategy]
    count = min(50, args.seed + args.seeds - first)
    path = args.output / f"{level}-{strategy}-{first}.jsonl"
    difficulty = min(LEVELS.index(level), 4)
    profile = level if level == "impossible-plus-v2" else "classic"
    command = [str(args.runner), "--competitive", "--diagnose-stalls", "--policy", role,
               "--difficulty", str(difficulty), "--skills", ",".join(map(str, SKILLS)),
               "--seed", str(first), "--seeds", str(count), "--max-voyages", "1000",
               "--max-days", "1500", "--max-commands", "100000", "--save-every", "0",
               "--corrupt-every", "0", *flags]
    if profile != "classic":
        command += ["--challenge", profile]
    with path.open("x") as output:
        subprocess.run(command, stdout=output, check=True)
    rows = load(path)
    expected = {(s, role, difficulty, SKILLS, 20, profile, 0) for s in range(first, first + count)}
    if rows.keys() != expected:
        raise ValueError(f"{path}: wrong careers")
    for key, row in rows.items():
        count_paid, credits = row["bounties"], row["bounty_credits"]
        if (row["policy_revision"] != revision or row["ending"] not in (0, 3, 4)
                or row["voyages"] > 1000 or not 0 <= count_paid <= row["kills"]
                or not count_paid <= credits <= count_paid * 2500
                or row["focus_mask"] != (211 if revision >= 7 else 0)):
            raise ValueError(f"{path}: invalid policy, ending or payment for {key}")
    return {r["seed"]: r for r in rows.values()}


def report(level, results):
    reference = {s for s, r in results["resilient"].items() if r["ending"] == 4}
    for strategy, rows in results.items():
        winners = {s for s, r in rows.items() if r["ending"] == 4}
        paid = {s for s, r in rows.items() if r["bounties"]}
        wins = [rows[s]["voyages"] for s in winners]
        print(level, strategy, f"wins={len(wins)}/{len(rows)}", wilson(len(wins), len(rows)),
              f"by300={sum(v <= 300 for v in wins)} by600={sum(v <= 600 for v in wins)}",
              f"median_win_voyages={median(wins) if wins else '-'}",
              f"paid={len(paid)} paid_winners={len(winners & paid)}",
              f"median_bounties={median(r['bounties'] for r in rows.values())}",
              f"median_credits={median(r['bounty_credits'] for r in rows.values())}",
              f"vs_resilient=+{len(winners-reference)}/-{len(reference-winners)}",
              dict(Counter(r["stop"] for r in rows.values())), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory for raw careers")
    parser.add_argument("--runner", type=Path, default=Path("build/test_playthrough-lab"))
    parser.add_argument("--seed", type=int, default=14800000)
    parser.add_argument("--seeds", type=int, default=500)
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    if args.jobs < 1 or args.seeds < 1 or args.seed < 0 or args.seed + args.seeds > 2**32:
        parser.error("invalid job count or seed interval")
    args.output.mkdir(parents=True)
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for level in LEVELS:
            strategies = [s for s in STRATEGIES if s != "merchant" or LEVELS.index(level) >= 3]
            jobs = [(s, pool.submit(run_block, args, level, s, first)) for s in strategies
                    for first in range(args.seed, args.seed + args.seeds, 50)]
            results = {s: {} for s in strategies}
            for strategy, job in jobs:
                results[strategy].update(job.result())
            report(level, results)


if __name__ == "__main__":
    main()
