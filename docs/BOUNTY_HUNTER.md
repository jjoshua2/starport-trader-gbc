# Navy bounty hunter benchmark (#137)

The opt-in `--competitive --policy navy --bounty-hunter` strategy uses the
[merchant opening](MERCHANT_OPENING.md) to finance patrols. It buys the moon
through normal commands. The host runner keeps the coverage bot and the
existing competitive Navy strategies available as controls.

## What the captain knows and does

- Use the public map, visited markets, paid news, current stock, actual
  shipyard quotes and the captain's own finances. The planner does not read
  remote stock, unrevealed offers, future random draws or enemy skills.
- Keep the starting Gnat on Beginner and Easy unless in financial distress.
  From Normal up, look for the early Flea trade. Start with the ordinary
  1,000 credits and reinvest trading profits.
- Move to a Hornet when an eligible yard can leave more than 150,000
  credits after trade-in. Keep reserves during refits, and keep special
  gear. Once equipped, favor routes with pirate activity until five
  payments have been earned. Existing mission targets still take priority.
- Consider an even estimated matchup against a pirate. Retain the checks
  for immediate danger, low hull and prolonged pursuit. Skip optional
  monster, Dragonfly and Scarab hunts. Existing Navy and explorer policies
  still exercise those quests.
- Count one bounty only when an ordinary pirate victory increases credits
  in that command. Count the credited amount, excluding salvage and quest
  rewards. A moon win counts regardless of earnings. A **paid win** also
  requires at least one bounty during the career.

## Final comparison

All rows use the same 500 fresh seeds, 14,800,000 through 14,800,499.
Every strategy has the Navy's 20 points (pilot 7, fighter 7, trader 2,
engineer 4). The 10,500 careers cover three Navy strategies at six
levels and the merchant control at the last three. The same maps are
reused across strategies. Earlier development and screening used different
seeds, including the 14,500,000 and 14,600,000 blocks.

Counts are moon wins within 1,000 voyages. The 95% Wilson interval applies
to the hunter's win rate. The last column counts hunter wins with payment.

| Level | Competitive v2 | Resilient v3 | Hunter v8 | Hunter win rate | Paid wins |
| --- | ---: | ---: | ---: | ---: | ---: |
| Beginner | 494 | 494 | 500 | 100% (99.2–100) | 500 |
| Easy | 457 | 469 | 499 | 99.8% (98.9–100) | 499 |
| Normal | 243 | 301 | 491 | 98.2% (96.6–99.1) | 491 |
| Hard | 79 | 144 | 486 | 97.2% (95.4–98.3) | 486 |
| Impossible | 20 | 80 | 484 | 96.8% (94.9–98.0) | 479 |
| Impossible+ v2 | 1 | 24 | 450 | 90.0% (87.1–92.3) | 441 |

The hunter gained 406 wins and lost two against resilient Navy on
Impossible. On Impossible+ it gained 427 and lost one. In the same order,
merchant mask 211 won 484 and 453, with no bounty payments in either set.
The strategies have similar final win rates. The median Impossible hunter
earned only 2,675 credits in bounties against a 500,000-credit moon price.
Trading still finances the career.

### Timing and failures

Medians for bounties and credits use all 500 starts per row. Winning time
uses winners only. No hunter ended in defeat. Rescues can occur earlier in
a career. A voyage cap is an unfinished run.

| Level | Wins by 300 | By 600 | Median winning voyages | Median bounties | Median payout total | Stalls | Voyage caps | Careers with rescues |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Beginner | 495 | 500 | 144 | 32 | 7,275 | 0 | 0 | 0 |
| Easy | 482 | 497 | 162 | 29 | 7,650 | 0 | 1 | 0 |
| Normal | 484 | 491 | 169 | 27 | 7,512.5 | 7 | 2 | 1 |
| Hard | 434 | 485 | 211 | 22 | 8,825 | 8 | 6 | 2 |
| Impossible | 345 | 481 | 257.5 | 8 | 2,675 | 10 | 6 | 3 |
| Impossible+ v2 | 99 | 390 | 398.5 | 8 | 3,475 | 10 | 40 | 18 |

All but one stall involved fuel or range. The remaining Normal stall
involved fees or a toll. The large difference between 300 and 1,000 voyages
on Impossible+ makes time limits especially important. These simulations
cannot establish human success rates or justify changing production rules.

### Two decisions that mattered

- In a separate 200-seed diagnostic starting at 14,505,000, re-enabling
  optional boss offers reduced Impossible wins from 197 to 146 and
  increased voyage caps from one to 46. This isolates the offer decision.
  A future quest-focused policy needs a separate measure of success.
- Replaying the earlier voluntary Flea opening on the final Easy seeds
  produced 478 wins and 22 port stalls. Keeping the Gnat gave 499 wins
  and zero stalls but increased median winning time from 132.5 to 162 voyages.

## Reproduction

Run these commands from the repository root. The output directory must be
new. Add `--seeds 3` to the Python command for a smoke test.

```sh
make -j4 build/test_playthrough build/test_playthrough-lab
build/test_playthrough --recovery-self-test
build/test_playthrough-lab --recovery-self-test
python3 scripts/benchmark_bounty.py build/bounty-samples
```

The benchmark checks exact seed, skills, profile, role, strategy revision
and payment bounds. It writes 50-seed JSONL partitions. It disables coverage
forcing, forced retirement and periodic save injection. All runs have
limits of 1,000 voyages, 1,500 days and 100,000 commands. The fixture for
refits and quest selection runs only in the separate recovery self-test.
