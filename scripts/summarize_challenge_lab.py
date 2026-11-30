#!/usr/bin/env python3
"""Compare explicit challenge profiles on identical seed/build/budget sets."""
import argparse
from collections import Counter, defaultdict
import json
from statistics import median
from summarize_playthrough import wilson


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="+")
    args = parser.parse_args()
    groups = defaultdict(dict)
    for path in args.paths:
        with open(path, encoding="utf-8") as stream:
            for line in stream:
                row = json.loads(line)
                if row["coverage_mode"] or not row["competitive_mode"] or row["ending"] == 2:
                    raise ValueError("Expected win-oriented non-coverage careers without forced retirement")
                if sum(row["skills"]) != row["skill_budget"]:
                    raise ValueError("Incorrect starting skill budget")
                profile = row["challenge_profile"]
                if profile == "classic":
                    profile = {3: "hard", 4: "impossible"}[row["difficulty"]]
                group = (profile, row["difficulty"], tuple(row["skills"]),
                         row["policy"], row["flea_start"], row["skill_budget"])
                if row["seed"] in groups[group]:
                    raise ValueError(f"Duplicate seed for {group}")
                groups[group][row["seed"]] = row
    if not groups:
        raise ValueError("No careers")
    expected = {"hard", "fleet-only", "veteran", "elite", "impossible", "impossible-plus"}
    builds = defaultdict(dict)
    for (profile, difficulty, skills, policy, flea, budget), rows in groups.items():
        base = 4 if profile in ("impossible", "impossible-plus") else 3
        if profile not in expected or difficulty != base:
            raise ValueError("Unexpected profile/base pair")
        builds[(skills, policy, flea, budget)][profile] = rows
    for (skills, policy, flea, budget), profiles in sorted(builds.items()):
        if profiles.keys() != expected or len({frozenset(v) for v in profiles.values()}) != 1:
            raise ValueError("Profiles must use identical seed sets")
        print(f"Build: {policy} skills={skills} budget={budget} flea-requested={flea}")
        for profile in ("hard", "fleet-only", "veteran", "elite", "impossible", "impossible-plus"):
            rows = list(profiles[profile].values())
            wins = [r for r in rows if r["ending"] == 4]
            deaths = sum(r["ending"] == 3 for r in rows)
            stops = Counter(r["stop"] for r in rows)
            days = median(r["days"] for r in wins) if wins else "-"
            actual_fleas = sum(r["flea_start_applied"] for r in rows)
            print(f"{profile:16} {len(wins)}/{len(rows)} {wilson(len(wins),len(rows))} "
                  f"deaths={deaths} stalls={stops['port_stalled']} days={days} "
                  f"flea-applied={actual_fleas} stops={dict(stops)}")


if __name__ == "__main__":
    main()
