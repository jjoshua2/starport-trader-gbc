# Raider, smuggler and quest runner benchmarks (#137)

All three captains start a new game with the ordinary Gnat and 1,000 credits.
They use the [merchant opening](MERCHANT_OPENING.md) to build working capital
and share the existing recovery policy. These options affect the host simulator
only. Each role has two goals, winning the moon ending and doing the work
that defines the role. A captain can succeed at one and miss the other.

## What the captains do

- `--competitive --policy pirate --raider` (v9) uses the
  [patrol refit](BOUNTY_HUNTER.md). It initiates raids only with
  room in the hold, cash above 35,000, a serviceable ship and a police
  score of at least −6. It takes cargo with the best estimated local bid,
  stops initiating raids after taking at least 12 units and can collect
  pirate bounties to rebuild its record. It skips restricted port purchases.
  `trader_loot` counts units transferred by plundering a boarded trader.
  Pirate salvage and empty boardings earn no credit.
- `--competitive --policy pirate --smuggler` (v10) avoids attacking traders.
  Once equipped and holding at least 35,000 credits, it gives profitable
  forecasts for Blasters and Alien Crystals a ranking bonus at destinations
  with low or moderate police presence. `controlled_sales` and
  `controlled_units` count port sales with a positive recorded cost basis.
  `controlled_margin` subtracts the released cost basis from actual sale
  proceeds. This measures gross margin on those sales. It excludes losses
  in transit, fines, bribes, operating costs and unsold cargo.
- `--competitive --policy explorer --quest-runner` (v11) seeks unvisited
  worlds for up to 400 voyages or three jobs and remembers offers seen
  in port. It can revisit deferred offers through voyage 449 and make
  room for Jarek. Before accepting the Gemulon or Daled assignment it
  requires a clear quest log and a route within six or ten jumps,
  respectively. The route assumes refueling at intermediate ports.
  Disruptions can still cost a deadline. It prioritizes urgent deliveries
  over moon shopping. It can pursue the Space Monster twice when prepared.
  `completed_jobs` counts accepted delivery, rescue and final mission events.
  Pickups, clues, failures and follow-up equipment rewards do not count.
  `missed_deadlines` records transitions to failure even without a return
  visit to acknowledge the failure.

Competitive captains use observed offers, public map data, forecasts, paid
news and remembered quotes. They search high-tech worlds for the artifact
buyer and check wormholes for the Scarab, remembering an actual encounter.
The previous competitive route planner could read both destinations directly.
Earlier results that exercised these branches are historical. The separate
coverage explorer still probes hidden offers to exercise rare branches.
The recovery self-test varies each hidden destination while holding public
clues fixed. It also tests jump limits and different cargo plans at the
same generated market. Fixtures are isolated from measured careers.

## Matched comparison

Each cell gives moon victories in 500 starts at 1,000 voyages, 1,500 days
and 100,000 commands. Seeds 15,200,000–15,200,499 were held out from
strategy development. The controls are competitive v2 and resilient v3.
Pirates start with 7/7/3/3 and explorers with 7/4/4/5 in pilot, fighter,
trader and engineer order. Impossible+ uses the experimental v2
profile.

| Level | Pirate v2 | Pirate v3 | Raider | Smuggler | Explorer v2 | Explorer v3 | Quest runner |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Beginner | 494 | 500 | 500 | 497 | 457 | 481 | 500 |
| Easy | 459 | 481 | 497 | 498 | 422 | 444 | 500 |
| Normal | 157 | 208 | 492 | 492 | 249 | 280 | 483 |
| Hard | 0 | 4 | 495 | 493 | 79 | 137 | 475 |
| Impossible | 0 | 0 | 486 | 482 | 21 | 90 | 469 |
| Impossible+ | 0 | 0 | 414 | 366 | 2 | 20 | 416 |

The next table requires **both** a moon victory and a role outcome.
Each denominator is all 500 starts. Smuggler wins require positive total
gross margin on restricted sales. The benchmark rejects any smuggler
boarding of a trader.

| Level | Loot taken | Positive margin | At least three jobs | Missed deadlines / timed jobs accepted |
| --- | ---: | ---: | ---: | ---: |
| Beginner | 489 | 488 | 483 | 0 / 781 |
| Easy | 494 | 488 | 468 | 0 / 773 |
| Normal | 492 | 489 | 445 | 0 / 893 |
| Hard | 494 | 490 | 435 | 2 / 914 |
| Impossible | 484 | 481 | 428 | 5 / 898 |
| Impossible+ | 414 | 364 | 395 | 7 / 857 |

On Impossible the median raider took 15 units and the median smuggler
realized 334,818 credits in restricted margin across all starts. All 469
quest winners finished at least one job. Across the 500 quest starts,
443 Gemulon and 450 Daled missions succeeded. The runner also delivered
466 medicine shipments, 246 passengers and 27 artifacts and collected
40 Monster rewards.

## How much time do they need?

These are three separate executions with the same 500 seeds per cell.
The day and command caps scale with voyage budget. A short run can stop
before a moon claim that would appear in a longer run's voyage counts.
Intervals are 95% Wilson intervals for the 1,000-voyage win rate. Medians
use winners only. Small differences such as four wins on Impossible give
little reason to prefer one strategy overall.

| Level | Strategy | 300 | 600 | 1,000 | Win rate (95% interval) | Median days |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Impossible | Raider | 143 | 462 | 486 | 97.2% (95.4–98.3) | 486.5 |
| Impossible | Smuggler | 347 | 467 | 482 | 96.4% (94.4–97.7) | 239 |
| Impossible | Quest runner | 174 | 461 | 469 | 93.8% (91.3–95.6) | 326 |
| Impossible+ | Raider | 19 | 247 | 414 | 82.8% (79.2–85.9) | 766.5 |
| Impossible+ | Smuggler | 89 | 276 | 366 | 73.2% (69.2–76.9) | 412 |
| Impossible+ | Quest runner | 19 | 318 | 416 | 83.2% (79.7–86.2) | 477 |

### Where careers stopped

At the longest budget, rescues can occur multiple times in one career.
The other columns count mutually exclusive endings or stops among the
500 starts. Time limits censor careers. There were no contact stalls,
command limits or voluntary retirements in these six groups.

| Level | Strategy | Defeats | Fuel or range | Fees or toll | Voyage cap | Day cap | Rescue events |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Impossible | Raider | 0 | 7 | 0 | 6 | 1 | 9 |
| Impossible | Smuggler | 0 | 7 | 0 | 11 | 0 | 11 |
| Impossible | Quest runner | 1 | 16 | 0 | 14 | 0 | 154 |
| Impossible+ | Raider | 0 | 10 | 2 | 59 | 15 | 30 |
| Impossible+ | Smuggler | 0 | 15 | 3 | 116 | 0 | 63 |
| Impossible+ | Quest runner | 5 | 27 | 1 | 50 | 1 | 608 |

On Impossible, 425 resilient pirate starts stalled at a port and 24
ended in defeat. Each new pirate strategy stalled seven times. Both
bundle economic recovery with role decisions, so the gains cannot be
attributed to piracy or restricted sales alone. On Impossible+ the
smuggler wins early but 116 careers hit the long voyage cap. Rescues
remain especially expensive for quest runners.

In a separate diagnostic on 200 Impossible seeds starting at 15,106,000,
allowing the quest runner to accept Dragonfly and Scarab offers under
the existing Explorer readiness checks lowered wins from 185 to 154,
raised rescues from 41 to 128 and reduced completed jobs from 661 to
645. The new runner skips these offers. The original Explorer and
coverage policies still exercise the hunts.

## Extra skill points on Impossible+ v2

This separate 15,000-career comparison holds the strategy, seeds and
longest limits fixed. Start at the role defaults above, 7/2/8/3 for
merchant (mask 211) and 7/7/2/4 for Navy. Add one point at each step in
the order pilot, trader, pilot, trader, pilot. Each entry is a win count
out of 500. The last column compares the individual seeds at 25 and
20 points. The 20-point specialist rows repeat the earlier Impossible+
starts exactly.

| Strategy | 20 | 21 | 22 | 23 | 24 | 25 | Wins gained / lost |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Merchant | 462 | 469 | 473 | 472 | 476 | 477 | 19 / 4 |
| Bounty hunter | 446 | 446 | 450 | 455 | 460 | 465 | 24 / 5 |
| Raider | 414 | 425 | 425 | 439 | 450 | 453 | 56 / 17 |
| Smuggler | 366 | 384 | 398 | 426 | 430 | 450 | 103 / 19 |
| Quest runner | 416 | 416 | 420 | 434 | 431 | 449 | 50 / 17 |

The smuggler gained 16.8 percentage points and the merchant gained 3.
These results describe one allocation path. The experiment does not
identify an optimal skill split or predict human success rates. Keep
balance decisions separate from the host benchmark.

## Reproduction

Run from the repository root with fresh output directories. The first
loop executes 21,000 careers at each of three budgets. The last command
runs the separate skill comparison. Add `--seeds 2` for a smoke test.

```sh
make -j4 build/test_playthrough build/test_playthrough-lab
build/test_playthrough --recovery-self-test
build/test_playthrough-lab --recovery-self-test
for cap in 300 600 1000; do
    python3 scripts/benchmark_specialists.py "build/roles-$cap" --voyages "$cap" --jobs 7
done
python3 scripts/benchmark_specialists.py build/roles-points --ladder --jobs 6
```

The runner uses 1.5 days and 100 commands per allowed voyage. It disables
forced retirement, coverage actions and periodic save injection. The
script checks the identity of every career, policy revision, skill allocation
and consistency of the role counters. It writes raw JSONL in 50-seed
blocks, prints Wilson intervals and counts paired wins gained and lost.
The printed `by300` and `by600` values describe wins within a single
execution. Use the separate capped runs for the time comparison above.
