#!/usr/bin/env python3
"""Compare specialists against matched controls or vary starting skills on Impossible+."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from statistics import median
import subprocess

from benchmark_bounty import LEVELS
from summarize_playthrough import wilson
from summarize_recovery_policy import load

SKILLS = {"pirate": (7, 7, 3, 3), "explorer": (7, 4, 4, 5),
          "merchant": (7, 2, 8, 3), "navy": (7, 7, 2, 4)}
STRATEGIES = {
    "pirate": {"classic": 2, "resilient": 3, "raider": 9, "smuggler": 10},
    "explorer": {"classic": 2, "resilient": 3, "quest-runner": 11},
}
LADDER = {
    "merchant": {"trade-lane": 7},
    "navy": {"bounty-hunter": 8},
    "pirate": {"raider": 9, "smuggler": 10},
    "explorer": {"quest-runner": 11},
}
# Accepted campaign events. A pickup or intermediate clue earns no completion.
FINISHED = (7, 9, 11, 13, 17, 20, 26, 29, 32, 35)
# Indices into the runner's accepted operation and encounter outcome arrays.
SELL, PLUNDER, BOARDED = 1, 18, 12


def run_block(args, level, role, strategy, revision, budget, first):
    skills = list(SKILLS[role])
    # Preset order fixed across roles. Alternate pilot and trader starting with pilot.
    for i in range(budget - 20):
        skills[2 * (i % 2)] += 1
    prefix = f"{budget}-" if args.ladder else ""
    path = args.output / f"{prefix}{level}-{role}-{strategy}-{first}.jsonl"
    count = min(50, args.seed + args.seeds - first)
    difficulty = min(LEVELS.index(level), 4)
    profile = level if level == "impossible-plus-v2" else "classic"
    command = [str(args.runner), "--competitive", "--diagnose-stalls", "--policy", role,
               "--difficulty", str(difficulty), "--seed", str(first), "--seeds", str(count),
               "--max-voyages", str(args.voyages), "--max-days", str(args.voyages * 3 // 2),
               "--max-commands", str(args.voyages * 100),
               "--save-every", "0", "--corrupt-every", "0"]
    if args.ladder:
        command += ["--skill-budget", str(budget), "--skills", ",".join(map(str, skills))]
    if strategy == "trade-lane":
        command += ["--focus-growth", "211"]
    elif strategy != "classic":
        command.append("--" + strategy)
    if profile != "classic":
        command += ["--challenge", profile]
    with path.open("x") as out:
        subprocess.run(command, stdout=out, check=True)
    rows = load(path)
    expected = {(s, role, difficulty, tuple(skills), budget, profile, 0) for s in range(first, first + count)}
    if rows.keys() != expected:
        raise ValueError(f"{path}: unexpected seed, role, profile or skills")
    expected_mask = 219 if strategy == "quest-runner" else 211 if revision >= 7 else 0
    for key, r in rows.items():
        if (r["policy_revision"] != revision or r["ending"] not in (0, 3, 4)
                or r["voyages"] > args.voyages
                or r["focus_mask"] != expected_mask
                or not 0 <= r["missed_deadlines"] <= r["quests"][12] + r["quests"][34]
                or r["completed_jobs"] != sum(r["quests"][i] for i in FINISHED)
                or not 0 <= r["bounties"] <= r["kills"]
                or r["trader_boards"] > r["outcomes"][BOARDED]
                or (r["trader_loot"] and not (r["trader_boards"] and r["operations"][PLUNDER]))
                or r["controlled_sales"] > r["operations"][SELL]
                or (strategy == "smuggler" and r["trader_boards"])
                or not 0 <= r["controlled_sales"] <= r["controlled_units"]):
            raise ValueError(f"{path}: invalid strategy or outcome for {key}")
    return {r["seed"]: r for r in rows.values()}


def report(level, role, results, reference):
    baseline = {s for s, r in results[reference].items() if r["ending"] == 4}
    for strategy, rows in results.items():
        winners = {s for s, r in rows.items() if r["ending"] == 4}
        voyages = [rows[s]["voyages"] for s in winners]
        rs = list(rows.values())
        print(level, role, strategy, f"wins={len(voyages)}/{len(rs)}", wilson(len(voyages), len(rs)),
              f"by300={sum(v <= 300 for v in voyages)} by600={sum(v <= 600 for v in voyages)}",
              f"median_win_voyages={median(voyages) if voyages else '-'}",
              f"vs_{reference}=+{len(winners-baseline)}/-{len(baseline-winners)}",
              dict(Counter(r["stop"] for r in rs)), flush=True)
        print("  rescues", sum(r["rescues"] for r in rs),
              "median_win_days", median(rows[s]["days"] for s in winners) if winners else "-",
              "stalls", dict(Counter(r["port_detail"] for r in rs if r["stop"] == "port_stalled")))
        metrics = {"pirate": ("trader_loot", "controlled_units", "controlled_margin"),
                   "explorer": ("completed_jobs",), "navy": ("bounties",), "merchant": ()}
        for metric in metrics[role]:
            print(" ", metric, f"median={median(r[metric] for r in rs)}",
                  f"positive={sum(r[metric] > 0 for r in rs)}",
                  f"positive_winners={sum(rows[s][metric] > 0 for s in winners)}")
        if role == "explorer":
            print("  three_or_more_winners", sum(rows[s]["completed_jobs"] >= 3 for s in winners),
                  "missed_deadlines", sum(r["missed_deadlines"] for r in rs),
                  "events", {i: sum(r["quests"][i] for r in rs) for i in (*FINISHED, 12, 25, 34)})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory for raw JSONL files")
    parser.add_argument("--runner", type=Path, default=Path("build/test_playthrough-lab"))
    parser.add_argument("--seed", type=int, default=15200000)
    parser.add_argument("--seeds", type=int, default=500)
    parser.add_argument("--ladder", action="store_true",
                        help="compare 20 to 25 points for five strategies on Impossible+ v2")
    parser.add_argument("--voyages", type=int, choices=(300, 600, 1000), default=1000,
                        help="also sets 1.5 days and 100 commands per voyage")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    if args.jobs < 1 or args.seeds < 1 or args.seed < 0 or args.seed + args.seeds > 2**32:
        parser.error("invalid job count or seed interval")
    args.output.mkdir(parents=True)
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        def compare(level, role, variants, reference):
            results = {key: {} for key in variants}
            jobs = [(key, pool.submit(run_block, args, level, role, *variant, first))
                    for key, variant in variants.items()
                    for first in range(args.seed, args.seed + args.seeds, 50)]
            for key, job in jobs:
                results[key].update(job.result())
            report(level, role, results, reference)

        if args.ladder:
            for role, strategies in LADDER.items():
                for name, revision in strategies.items():
                    variants = {f"{name}-{b}": (name, revision, b) for b in range(20, 26)}
                    compare("impossible-plus-v2", role, variants, f"{name}-20")
        else:
            for level in LEVELS:
                for role, strategies in STRATEGIES.items():
                    variants = {name: (name, rev, 20) for name, rev in strategies.items()}
                    compare(level, role, variants, "resilient")


if __name__ == "__main__":
    main()
