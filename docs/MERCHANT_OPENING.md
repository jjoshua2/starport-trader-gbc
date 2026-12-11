# Merchant opening experiment (#137)

The merchant's largest early loss was often the cargo. Mask 83 looks for a
pair of ports where the **loaded leg ends at a government with zero ordinary
pirate encounters**. Travel in the other direction may still be dangerous.
The merchant can bring cheap cargo to limit the cost of surrender.

## How the policy works

- Before the first voyage, rank two-way routes within the Flea's range by
  potential sale margin. Use published technology, government, planet size,
  trade restrictions, known resources and the usual price estimates. Exclude
  controlled goods. A hypothetical 18,000-credit trading budget limits how
  much an expensive commodity can dominate this ranking. The captain still
  starts with 1,000 credits.
- For the first 40 days, give a Gnat captain a reason to reach a shipyard
  that sells the Flea. Use the existing trade-in decision and transaction.
  A smaller ship frees capital and increases range.
- In the Flea, head toward the supplier. Check actual local stock,
  affordability and estimated margin before preferring the buyer. The
  ordinary planner chooses quantities, checks fees and can take a different
  route. Mission targets take precedence. Stop using this route after 140
  voyages, on a different hull or after buying the moon.
- Estimate full cargo loss on exposure to pirates while unshielded. During
  the capital-preservation phase, decline orbital purchases on exposed trips
  until a raid has already happened.

Bit 64 enables this experiment. Bit 32 stays unused here because #304 used it.
The comparison adds 64 to the previous finance, news and risk settings (19).
On Hard, it also enables the adaptive growth policy previously limited to
Impossible. The Hard results measure that combined change. No strategy is
selected by default. No prices, ship stats, encounter rules or saves change.

## Moving on from low-return routes

For the strongest tested merchant, use `--focus-growth 211` in competitive
mode. This adds bit 128 to mask 83. The opening still protects working
capital. Once the captain has a shielded ship, no debt and at least 12,000
credits, the planner gives new routes more of a chance.

After two samples of a leg, subtract 2,200 from its previous profit-based
score adjustment before clamping to the existing bounds (−2,000 to +1,000).
A trip back to a port visited in the last two voyages costs another 2,000
or 4,000 score units if the leg is untried or its observed return is at
most 2,000 credits. These are ranking penalties only. A lucrative run can
still win, and a captain with only one way out can still take it. The
return estimate uses actual proceeds after travel, including cargo losses,
debt changes, fuel and repairs. This policy never samples future RNG.

### Second holdout

After trying several penalties on development seeds in the 13,800,000
block, I compared all three policies on a fresh set of 500 seeds per row,
14,100,000 through 14,100,499. Each cell reads **previous (19) → opening
(83) → opening plus exploration (211)**. Intervals are 95% Wilson intervals
for the last policy at 1,000 voyages. Median voyages include winners only.

| Difficulty and skills | Wins by 300 | Wins by 600 | Wins by 1,000 | Median voyages | Final win rate |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hard 7/2/8/3 | 5 → 308 → 468 | 72 → 476 → 489 | 173 → 485 → 489 | 642 → 259 → 168 | 97.8% (96.1–98.8) |
| Impossible 7/2/8/3 | 53 → 165 → 407 | 214 → 444 → 486 | 254 → 474 → 487 | 414.5 → 353 → 223 | 97.4% (95.6–98.5) |
| Impossible 10/1/5/4 | 78 → 186 → 398 | 215 → 455 → 487 | 252 → 483 → 489 | 372.5 → 338 → 228 | 97.8% (96.1–98.8) |
| Impossible+ v2 10/1/5/4 | 13 → 61 → 199 | 96 → 310 → 442 | 171 → 419 → 460 | 571 → 460 → 318 | 92.0% (89.3–94.1) |
| Impossible+ v2 10/1/5/6 | 26 → 87 → 232 | 136 → 343 → 444 | 217 → 449 → 467 | 502 → 452 → 302 | 93.4% (90.9–95.3) |
| Impossible+ v2 10/1/5/9 | 24 → 82 → 224 | 146 → 361 → 448 | 237 → 447 → 469 | 518 → 439 → 309 | 93.8% (91.3–95.6) |
| Impossible+ v2 10/1/10/4 | 24 → 98 → 287 | 126 → 366 → 458 | 203 → 435 → 468 | 527 → 407 → 273 | 93.6% (91.1–95.4) |

On default Impossible, the full policy gained 236 wins and lost three
against the previous bot. Compared with the opening alone, it saved a
median of 122 voyages on the 473 seeds where both won. Port stalls fell
from 175 to eight with the opening and stayed at eight with exploration.
Five full-policy careers hit the cap and none died.

With mask 211 the seven rows above had 9, 8, 6, 11, 9, 10 and 8 port
stalls respectively, all classified as fuel or range. Every other
unfinished career reached the voyage cap. The same seeds recur across
builds. Treat the skill comparison as exploratory and keep balance
decisions separate from bot results.

## First holdout for the opening

The same 500 seeds, 13,900,000 through 13,900,499, were used in each row.
Exploration used a separate block starting at 13,800,000. Counts below
show mask 19 → mask 83. Skills are pilot, fighter, trader and engineer.
Intervals are 95% Wilson intervals for mask 83 at 1,000 voyages.

| Difficulty and skills | Wins by 300 | Wins by 600 | Wins by 1,000 | Win rate at 1,000 | Port stalls |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hard 7/2/8/3 | 4 → 299 | 90 → 480 | 168 → 489 | 97.8% (96.1–98.8) | 250 → 6 |
| Impossible 7/2/8/3 | 55 → 170 | 196 → 443 | 244 → 483 | 96.6% (94.6–97.9) | 191 → 3 |
| Impossible 10/1/5/4 | 54 → 185 | 207 → 455 | 238 → 482 | 96.4% (94.4–97.7) | 200 → 8 |
| Impossible+ v2 10/1/5/6 | 32 → 71 | 143 → 327 | 245 → 446 | 89.2% (86.2–91.6) | 183 → 12 |
| Impossible+ v2 10/1/5/9 | 23 → 72 | 134 → 359 | 225 → 458 | 91.6% (88.8–93.7) | 198 → 13 |
| Impossible+ v2 10/1/10/4 | 27 → 88 | 149 → 362 | 207 → 438 | 87.6% (84.4–90.2) | 184 → 15 |

For the default Impossible merchant, 242 seeds gained a win and three lost
one. Among seeds where both won, the median reduction was 62 voyages.
Three new-policy careers stalled, 14 reached the voyage cap and none died.
At 300 voyages, only 34% had won. The horizon matters for interpreting
difficulty. The bot can scan the entire public map and repeat a trade for
many trips, so human playtesting remains essential.

## Which change helped most?

A separate diagnostic used seeds 14,000,000 through 14,000,159. Each
variant disabled just one decision in an otherwise identical local build.
Removing the opening route had the largest effect in both groups.

| Variant | Impossible 7/2/8/3 wins | Impossible+ v2 10/1/5/9 wins |
| --- | ---: | ---: |
| Full opening | 155 | 143 |
| Skip the opening route | 98 | 92 |
| Remove the early shipyard preference | 135 | 136 |
| Restore the previous cargo risk estimate | 148 | 135 |
| Allow the previous orbital purchases | 154 | 140 |

These small samples help explain the result. The individual effects can
interact and should not be added together.

## Reproduction

Run from the repository root on the achievement lab branch with this change.
Choose a new output directory. The script saves every career and checks
the exact seed, profile, role, skill and policy combinations.

```sh
make -j4 build/test_playthrough build/test_playthrough-lab
build/test_playthrough --recovery-self-test
python3 scripts/benchmark_trade_lane.py build/merchant-holdout
python3 scripts/benchmark_trade_lane.py build/merchant-loops --compare-loops --seed 14100000
```

For a smoke test, add `--seeds 3`. The benchmark uses 50-seed partitions,
1,000 voyages, 1,500 days and 100,000 commands. Earlier win counts use the
winning voyage in each recorded career. Coverage forcing, automatic retirement
and periodic save injection are off. Both variants use the same engine.
The results above were measured on the policy added to `e8f6743`.
