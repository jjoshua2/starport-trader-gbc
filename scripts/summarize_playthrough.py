#!/usr/bin/env python3
"""Summarize production-engine JSONL playtests, or compare deterministic runs."""
import argparse
from collections import Counter, defaultdict
import json
from math import sqrt
from pathlib import Path
from statistics import median

FIELDS = ("commands", "accepted", "rejected", "voyages", "contacts", "saves",
          "rollbacks", "torn_writes", "headlines", "stock_checks", "overflow_saves")
ARRAYS = ("operations", "refusals", "encounters", "actions", "outcomes", "offers", "quests")
PERSISTENCE = {"saves", "rollbacks", "torn_writes", "stock_checks", "overflow_saves",
               "peak_stock", "peak_countdown_worlds", "peak_overflow_worlds"}
POLICIES = ("merchant", "pirate", "navy", "explorer")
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


def expected_matrix(rows, spec, mode=None):
    """Check the exact Cartesian product, not just equal row counts."""
    first, count, policy, difficulty = spec
    first, count = int(first), int(count)
    if not 0 <= first <= 0xffffffff or not 1 <= count <= 100000 or first + count > 2**32:
        raise ValueError("Invalid expected seed range")
    policies = POLICIES if policy == "all" else (policy,)
    difficulties = range(5) if difficulty == "all" else (int(difficulty),)
    if any(p not in POLICIES for p in policies) or any(d not in range(5) for d in difficulties):
        raise ValueError("Invalid expected policy/difficulty")
    wanted = {(seed, p, d) for seed in range(first, first+count)
              for p in policies for d in difficulties}
    missing = wanted - rows.keys()
    extra = rows.keys() - wanted
    if missing or extra:
        raise ValueError(f"Incomplete career matrix: missing {len(missing)} {sorted(missing)[:5]}, "
                         f"unexpected {len(extra)} {sorted(extra)[:5]}")
    if mode is not None:
        flags = {"coverage": (1, 0), "competitive": (0, 1), "baseline": (0, 0)}[mode]
        for key, row in rows.items():
            if (row.get("coverage_mode"), row.get("competitive_mode")) != flags:
                raise ValueError(f"Unexpected policy mode for {key}: expected {mode}")
            if row.get("challenge_profile") != "classic" or row.get("skill_budget") != 20:
                raise ValueError(f"Non-v1 challenge or skill budget in {key}")
    print(f"PASS: exact {len(wanted)}-career matrix ({mode or 'any mode'})")


def stop_counts(group):
    """Return port stalls, encounter stalls and exhausted simulation budgets."""
    stops = Counter(r["stop"] for r in group)
    budgets = sum(stops[k] for k in ("budget", "voyage_budget", "day_budget", "contact_budget"))
    return stops["port_stalled"], stops["contact_stalled"], budgets


def summarize(rows):
    grouped = defaultdict(list)
    for row in rows.values():
        grouped[row["policy"], row["difficulty"]].append(row)
    print("policy/difficulty    n    voyages    accepted   quests   retired defeat moon   port stalls   contact stalls   budget stops   max end cash")
    for (policy, difficulty), group in sorted(grouped.items()):
        total = lambda k: sum(r[k] for r in group)
        ends = Counter(r["ending"] for r in group)
        port, contact, budgets = stop_counts(group)
        pct = 100 * total("accepted") / max(1, total("commands"))
        quests = sum(sum(r["quests"]) for r in group)
        print(f"{policy:10} {difficulty} {len(group):6} {total('voyages'):10} {pct:9.2f}%"
              f" {quests:8} {ends[2]:9} {ends[3]:6} {ends[4]:4} {port:13} {contact:16}"
              f" {budgets:14} {max(r['cash'] for r in group):14,}")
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


def wilson(wins, n):
    if not n:
        raise ValueError("Empty comparison")
    p = wins / n
    z = 1.96
    center = (p + z*z/(2*n)) / (1+z*z/n)
    half = z*sqrt(p*(1-p)/n+z*z/(4*n*n))/(1+z*z/n)
    return f"{100*p:.1f}% [{100*max(0, center-half):.1f}, {100*min(1, center+half):.1f}]"


def balance_compare(rows, reference):
    """Compare paired, non-coverage games on one build; no pass-rate gate."""
    if rows.keys() != reference.keys():
        raise ValueError("Balance comparison requires identical seeds/policies/difficulties")
    if any(r.get("coverage_mode") or r.get("competitive_mode") != 1 for r in rows.values()):
        raise ValueError("Expected competitive non-coverage rows")
    if any(r.get("coverage_mode") or r.get("competitive_mode") != 0 for r in reference.values()):
        raise ValueError("Expected baseline non-coverage rows")
    groups = defaultdict(list)
    for key, row in rows.items():
        old = reference[key]
        if 2 in (old["ending"], row["ending"]):
            raise ValueError(f"Balance comparison excludes forced retirement: {key}")
        if old["skills"] != row["skills"]:
            raise ValueError("Paired policy comparison must keep starting skills fixed")
        groups[row["policy"], row["difficulty"]].append((old, row))
    print("Policy/difficulty | n | baseline moon [95% CI] | competitive moon [95% CI] | new-only / old-only wins | deaths old/new | port stalls old/new | contact stalls old/new | budget stops old/new | median days to win old/new")
    for (policy, difficulty), pairs in sorted(groups.items()):
        old, new = zip(*pairs)
        wins = lambda rs: sum(r["ending"] == 4 for r in rs)
        died = lambda rs: sum(r["ending"] == 3 for r in rs)
        old_port, old_contact, old_budget = stop_counts(old)
        new_port, new_contact, new_budget = stop_counts(new)
        days = lambda rs: median(r["days"] for r in rs if r["ending"] == 4) if wins(rs) else "-"
        better = sum(a["ending"] != 4 and b["ending"] == 4 for a,b in pairs)
        worse = sum(a["ending"] == 4 and b["ending"] != 4 for a,b in pairs)
        print(f"{policy:10} {difficulty} | {len(pairs)} | {wilson(wins(old),len(pairs))} | "
              f"{wilson(wins(new),len(pairs))} | {better}/{worse} | {died(old)}/{died(new)} | "
              f"{old_port}/{new_port} | {old_contact}/{new_contact} | "
              f"{old_budget}/{new_budget} | {days(old)}/{days(new)}")
        for name, rs in (("baseline",old),("competitive",new)):
            print(f"  {name}: stops={dict(Counter(r['stop'] for r in rs))}; "
                  f"median peak port worth={median(r['peak_port_worth'] for r in rs):,.0f}; "
                  f"defeat kinds={dict(Counter(r['defeat_kind'] for r in rs if r['ending']==3))}")
            if any("surrenders" in r for r in rs):
                print(f"    surrenders/ransoms/rescues={sum(r.get('surrenders',0) for r in rs)}/"
                      f"{sum(r.get('ransoms',0) for r in rs)}/{sum(r.get('rescues',0) for r in rs)}; "
                      f"median end cash/debt={median(r['cash'] for r in rs):,.0f}/{median(r['debt'] for r in rs):,.0f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="+", help="JSONL result files from one build")
    parser.add_argument("--compare", nargs="+", help="Compare same matrix, ignoring persistence counters")
    parser.add_argument("--balance-compare", nargs="+", help="Compare competitive rows with paired baseline rows")
    parser.add_argument("--expect-matrix", nargs=4, metavar=("FIRST", "COUNT", "POLICY", "DIFFICULTY"),
                        help="Require the exact seed × policy × difficulty matrix")
    parser.add_argument("--expect-mode", choices=("coverage", "competitive", "baseline"),
                        help="Require classic v1 rows and the selected policy mode")
    args = parser.parse_args()
    if args.expect_mode and not args.expect_matrix:
        parser.error("--expect-mode requires --expect-matrix")
    rows = load(args.paths)
    if args.expect_matrix:
        expected_matrix(rows, args.expect_matrix, args.expect_mode)
    if args.balance_compare:
        other = load(args.balance_compare)
        if args.expect_matrix:
            expected_matrix(other, args.expect_matrix, "baseline")
        balance_compare(rows, other)
        return
    summarize(rows)
    if args.compare:
        other = load(args.compare)
        if args.expect_matrix:
            expected_matrix(other, args.expect_matrix, args.expect_mode)
        compare(rows, other)


if __name__ == "__main__":
    main()
