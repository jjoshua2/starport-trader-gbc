#!/usr/bin/env python3
"""Paired solvency/strategy comparisons; no claims about human win rates."""
import argparse
from collections import Counter
from pathlib import Path
from statistics import median
import json
from summarize_playthrough import wilson

def load(path):
    rows = {}
    for line in Path(path).read_text().splitlines():
        if not line.strip():
            continue
        r = json.loads(line)
        key = (r["seed"], r["policy"], r["difficulty"], tuple(r["skills"]),
               r["skill_budget"], r["challenge_profile"], r["flea_start"])
        assert key not in rows and r["competitive_mode"] == 1 and not r["coverage_mode"]
        assert r["accepted"] + r["rejected"] == r["commands"]
        rows[key] = r
    assert rows
    return rows

def report(rows, name):
    rs = list(rows.values())
    n = len(rs)
    wins = sum(r["ending"] == 4 for r in rs)
    deaths = sum(r["ending"] == 3 for r in rs)
    stalls = Counter(r["port_detail"] for r in rs if r["stop"] == "port_stalled")
    assert all(r["port_detail"] != "not_stalled" for r in rs if r["stop"] == "port_stalled")
    recovery = {k:sum(r[k] for r in rs) for k in
                ("recovery_sales","recovery_ships","recovery_loans","mixed_loads","unfiltered_departures")}
    stops = dict(Counter(r["stop"] for r in rs))
    fleet = sum(r["flea_start_applied"] for r in rs)
    print(f"{name}: {wins}/{n} wins {wilson(wins,n)} deaths={deaths} "
          f"port_stalls={sum(stalls.values())} peak_worth_median={median(r['peak_port_worth'] for r in rs):.0f} "
          f"flea_applied={fleet}")
    print(f"  stall_details={dict(stalls)} stops={stops} recovery={recovery}")
    if "min_onward_cost" in rs[0]:
        costs={k:sum(r[k] for r in rs) for k in
               ("fuel_spend","repair_spend","ransom_quotes","surrender_basis","planned_flea","cheap_surrenders")}
        stalled=[r for r in rs if r["stop"]=="port_stalled"]
        cash_refuel=sum(r["min_onward_cost"]<2**32 and r["cash"]>=r["min_onward_cost"] for r in stalled)
        any_quote=sum(bool(r["equipment_refund_sum"] or r["largest_ship_credit"] or r["available_loan"]) for r in stalled)
        print(f"  spending/loss={costs} stalled_cash_can_cover_min_onward={cash_refuel} stalled_has_any_financing_quote={any_quote}")
    won=[r for r in rs if r["ending"]==4]
    print("  wins_by_voyage="+str({cap:sum(r["voyages"]<=cap for r in won) for cap in (250,500,750,1000)}))
    if won:
        print(f"  winner_median_voyages={median(r['voyages'] for r in won):.0f} "
              f"winner_median_days={median(r['days'] for r in won):.0f}")
    if "cash_milestone_voyages_plus_one" in rs[0]:
        targets=(10000,50000,100000,250000,500000)
        for i,target in enumerate(targets):
            reached=[r["cash_milestone_voyages_plus_one"][i]-1 for r in rs
                     if r["cash_milestone_voyages_plus_one"][i]]
            print(f"  cash={target} reached={len(reached)}/{n} median_first_voyage="
                  f"{median(reached) if reached else 'n/a'}")
        print("  growth="+str({k:sum(r.get(k,0) for r in rs) for k in ("growth_upgrades","growth_legs","observed_legs","market_news","moon_trade_downs","artifact_contracts","moon_offer_visits","moon_offer_blocked","moon_finance_legs","risk_limited_legs","risk_reserved")}))
        budget=[r for r in rs if r["stop"] in ("voyage_budget","day_budget","budget")]
        if budget:
            print(f"  budget_stops={len(budget)} median_cash={median(r['cash'] for r in budget):.0f} "
                  f"median_peak_worth={median(r['peak_port_worth'] for r in budget):.0f}")
    return wins

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("baseline")
    p.add_argument("resilient")
    p.add_argument("--revisions", nargs=2, type=int, default=(2,3))
    p.add_argument("--focus-mask", type=int)
    args = p.parse_args()
    a,b = load(args.baseline),load(args.resilient)
    assert a.keys() == b.keys()
    assert all(r["policy_revision"] == args.revisions[0] for r in a.values())
    assert all(r["policy_revision"] == args.revisions[1] for r in b.values())
    if args.focus_mask is not None:
        assert all(r.get("focus_mask")==args.focus_mask for r in b.values())
    print(f"Matched {len(a)} careers: {next(iter(a))[1:]}")
    old=report(a,f"v{args.revisions[0]}")
    new=report(b,f"v{args.revisions[1]}")
    gained=sum(a[k]["ending"]!=4 and b[k]["ending"]==4 for k in a)
    lost=sum(a[k]["ending"]==4 and b[k]["ending"]!=4 for k in a)
    assert new-old==gained-lost
    print(f"Paired wins gained={gained} lost={lost} net={new-old}")
    both=[k for k in a if a[k]["ending"]==4 and b[k]["ending"]==4]
    if both:
        print(f"Both won n={len(both)} median_paired_voyage_delta={median(b[k]['voyages']-a[k]['voyages'] for k in both)}")
if __name__ == "__main__":
    main()
