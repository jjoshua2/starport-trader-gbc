#!/usr/bin/env python3
"""Summarize production-engine JSONL playtests, or compare deterministic runs."""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path

FIELDS = ("commands", "accepted", "rejected", "voyages", "contacts", "saves",
          "rollbacks", "torn_writes", "headlines", "stock_checks", "overflow_saves")
ARRAYS = ("operations", "refusals", "encounters", "actions", "outcomes", "offers", "quests")
PERSISTENCE = {"saves", "rollbacks", "torn_writes", "stock_checks", "overflow_saves",
               "peak_stock", "peak_countdown_worlds", "peak_overflow_worlds"}
ENDINGS = {0: "active", 1: "pending defeat", 2: "retired", 3: "defeat", 4: "moon"}


def load(paths):
    rows = {}
    for path in paths:
        with Path(path).open(encoding="utf-8") as stream:
            for number, line in enumerate(stream, 1):
                if not line.strip():
                    continue
                row = json.loads(line)
                key = (row["seed"], row["policy"], row["difficulty"])
                if key in rows:
                    raise ValueError(f"{path}:{number}: duplicate career {key}")
                if row["accepted"] + row["rejected"] != row["commands"]:
                    raise ValueError(f"{path}:{number}: command accounting mismatch")
                rows[key] = row
    if not rows:
        raise ValueError("No career results")
    return rows


def summarize(rows):
    grouped = defaultdict(list)
    for row in rows.values():
        grouped[row["policy"], row["difficulty"]].append(row)
    print("policy/difficulty    n    voyages    accepted   quests   retired defeat moon   stalls   peak cash")
    for (policy, difficulty), group in sorted(grouped.items()):
        total = lambda k: sum(r[k] for r in group)
        ends = Counter(r["ending"] for r in group)
        stalls = sum(r["stop"] in ("port_stalled", "contact_stalled", "contact_budget") for r in group)
        pct = 100 * total("accepted") / max(1, total("commands"))
        quests = sum(sum(r["quests"]) for r in group)
        print(f"{policy:10} {difficulty} {len(group):6} {total('voyages'):10} {pct:9.2f}%"
              f" {quests:8} {ends[2]:9} {ends[3]:6} {ends[4]:4} {stalls:8} {max(r['cash'] for r in group):11,}")
    print("\nTotals:", len(rows), "careers;", ", ".join(
        f"{sum(r.get(key, 0) for r in rows.values()):,} {key}" for key in FIELDS))
    print("Stock peaks:", ", ".join(f"{key}={max(r.get(key, 0) for r in rows.values())}"
                                    for key in ("peak_stock", "peak_countdown_worlds", "peak_overflow_worlds")))
    print("Endings:", dict(Counter(ENDINGS.get(r["ending"], str(r["ending"])) for r in rows.values())))
    print("Stops:", dict(Counter(r["stop"] for r in rows.values())))
    for field in ARRAYS:
        size = len(next(iter(rows.values()))[field])
        if any(len(r[field]) != size for r in rows.values()):
            raise ValueError(f"Incompatible enum sizes for {field}; use one build per report")
        counts = [sum(r[field][i] for r in rows.values()) for i in range(size)]
        # Report zeros rather than imply exhaustive quest/encounter coverage.
        print(f"{field}: " + " ".join(f"{i}={n}" for i, n in enumerate(counts) if n))
        print(f"  not reached: " + ", ".join(str(i) for i, n in enumerate(counts) if not n))


def compare(rows, reference):
    if rows.keys() != reference.keys():
        raise ValueError("Run matrices differ; compare identical seed/policy/difficulty sets")
    for key, actual in rows.items():
        other = reference[key]
        diff = [name for name in actual.keys() | other.keys()
                if name not in PERSISTENCE and actual.get(name) != other.get(name)]
        if diff:
            raise ValueError(f"Deterministic continuation diverged for {key}: {diff}")
    print(f"PASS: {len(rows)} careers produced identical gameplay telemetry")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="+", help="JSONL result files from one build")
    parser.add_argument("--compare", nargs="+", help="Compare same matrix, ignoring persistence counters")
    args = parser.parse_args()
    rows = load(args.paths)
    summarize(rows)
    if args.compare:
        compare(rows, load(args.compare))


if __name__ == "__main__":
    main()
