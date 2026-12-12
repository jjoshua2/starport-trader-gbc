# Automated long-career playtesting

This host-only runner complements (does not replace) test_state_stress, the
oracle-assisted career planner, the focused quest fixtures, and actual ROM
controller replays. It calls the production C API and starts each career with
the original 1,000 credits. It never injects live state, grants rewards, or
forces a win. The explorer may inspect hidden offer eligibility on a discarded
copy for coverage; other policies estimate bids from system descriptors and
remembered prices without looking at the game RNG or remote inventory.

## Running

- make -j4 test CC=gcc (includes the 20-career smoke matrix)
- make test-playthrough-smoke
- make test-playthrough-stress (50 consecutive seeds x five difficulties x
  four policies; up to 300 voyages each)
- make test-playthrough-sanitize CC=clang (separate ASan/UBSan binary)
- make test-playthrough-stress PLAYTHROUGH_ARGS='--seeds 5 --max-voyages 200'
- build/test_playthrough --seed 83837 --policy explorer --difficulty 2 --trace

Use a clean build when switching between ordinary GCC and Clang runs.
The sanitizer binary does not reuse ordinary host objects. For a larger run,
partition disjoint seed ranges across processes and redirect stdout to distinct
JSONL files. The same seed is evaluated across every selected policy and
difficulty. The default seed is 83837. There is no hardcoded win-rate target.

Options: --seed N, --seeds N, --policy merchant|pirate|navy|explorer|all,
--difficulty 0..4|all, --max-voyages N, --max-days N, --max-commands N,
--save-every N (commands; zero disables periodic saves), --corrupt-every N
(checkpoints; zero disables corruption injection), --trace, --retire-at-budget,
--coverage (deliberately exercise selected failure and relinquishment branches).
The extended CI matrix uses --coverage; ordinary smoke tests do not.
The no-argument smoke run also voluntarily retires living careers at their
stop point, exercising the actual result and ranking APIs. The stop reason is
reported separately from the ending; this is not counted as a moon victory.

## What the runner checks

- A fresh, legitimate career and repeated production port/travel/encounter calls.
- Merchant trading estimates, combat-oriented pirate and navy choices, and
  quest-oriented exploration. All four use independent deterministic policy
  randomness and the actual current encounter menu. Combat policies are initial
  heuristics, not optimized bots. Merchant/navy moon attempts are not guaranteed.
- Directed BFS to known quest targets using the current fuel on the first hop
  and full tank thereafter. A graph route does not prove affordability.
- Economy bounds, exact ordinary trade/loan accounting, rejected trade/warp
  atomicity, hull/fuel/crew/cargo limits, quest state validators and encounter
  hull consistency after each command.
- A twin continued from the most recent SRAM restore receives the same command
  as the uninterrupted game. Comparisons are within one executable's ABI;
  the codec losslessly restores the complete game payload. Rankings are
  compared field by field.
- Periodic save, restore, header/cargo/progress corruption rollback, other-bank
  byte isolation, previous rankings preservation and real ending progress
  counted once even on repeated result saves. One bank per policy is retained
  across careers in the matrix. This is host codec testing, not MBC5 hardware
  bank-selection testing.
- Bounded commands, voyages, days and encounter loops. A stalled or defeated
  bot is reported as such; not automatically a game defect.

## Results and replay

Stdout contains one JSON object per career; stderr contains a summary and
optional full command trace. The arrays use production numeric enums in
game.h, campaign.h, encounter_game.h and encounter_rules.h. The operations and
refusals arrays use the ordered Command enum in tests/test_playthrough.c.
Offers/quests represent seen/accepted event IDs, not exhaustive quest branch
coverage. Actions are attempted; outcomes are successful API result codes.
The JSON also reports seed, policy, difficulty, starting skills, stop reason,
actual ending, visits, cash/debt/worth, contacts, saves and rollbacks. On failure,
the runner prints the seed, policy, difficulty, command, RNG state and replay
arguments. For a bank-history failure rerun the whole original matrix. Record
the repository commit with the logs; seed mappings can change when RNG changes.

## Verified baseline (PR #92)

[Extended CI run 46348252530](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46348252530)
tested 50 consecutive seeds starting at 83837, every policy and difficulty,
up to 300 voyages per career, with retirement at the stopping point when legal.
The five partitions passed:

| Metric | Count |
| --- | ---: |
| Careers | 1,000 |
| Commands | 2,912,709 |
| Accepted commands | 2,908,349 |
| Refused commands (including deliberate rejection checks) | 4,360 |
| Voyages | 153,947 |
| Encounters | 711,617 |
| Saves | 57,454 |
| Corruption rollbacks | 18,816 |
| Interrupted-write simulations | 18,816 |
| Moon victories | 139 |
| Retirements | 549 |
| Defeats | 296 |
| Active, unfinished | 16 |

Moon victories out of 50 careers per cell:

| Policy | Beginner | Easy | Normal | Hard | Impossible |
| --- | ---: | ---: | ---: | ---: | ---: |
| Merchant | 47 | 46 | 11 | 1 | 0 |
| Pirate | 2 | 0 | 0 | 0 | 0 |
| Navy | 19 | 7 | 3 | 0 | 0 |
| Explorer | 1 | 2 | 0 | 0 | 0 |

All 14 nonzero encounter categories occurred. The runner accepted 2,034 quest
events and made 60 singularity jumps. It also exercised 221 named hires, 7,625
boardings, 1,862 escape-pod rescues, and 622 arrests. Six campaign event IDs
were not offered during this matrix (18, 29, 30, 32, 33, 36), nor was the
give-artifact encounter action or a voluntary mercenary dismissal. Existing
focused quest/mercenary tests cover the named campaign branches and dismissal;
the gaps above are gaps in natural long-career coverage.

ASan/UBSan ran 100 careers twice, with and without periodic persistence:
203,707 commands and 10,787 voyages per run, with identical gameplay telemetry
and no sanitizer diagnostics. Both GCC and Clang passed the smoke suite.
The 200-career partition executable steps reported roughly 1.7–2.7 seconds
each (not total CI wall time).

[Host checks at 46348716573](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46348716573)
also passed the dedicated test_live_profiles regression under both compilers:
four genuine simultaneously active careers, 56 trading voyages, five actual
retirements, repeated result saves, one replacement captain, and corruption
rollback while verifying the other banks remain unchanged. This test uses the
existing oracle-assisted trade planner specifically to obtain repeatable
successful voyages. It is not a hardware test.

The extended workflow runs on changes to its harness, summarizer or workflow,
and can also be dispatched manually. The short matrix and interleaved-profile
regression are part of ordinary host CI. Download its JSONL artifacts to
summarize coverage with scripts/summarize_playthrough.py or compare repeated
runs of the same matrix.

## Rebaseline after the RNG replacement

[CI run 46350380612](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46350380612)
passed the 1,000-career matrix again on the new RNG: 2,894,532 commands,
156,675 voyages, 712,283 contacts, 57,097 saves, 18,700 rollbacks/torn
writes, 121 moon wins. Identical same-build sanitized persistence replay
passed; the different random-number sequence is not a regression in itself.
PR #92 was merged after its full suite passed.

## Expanded coverage (PR #104)

[CI run 46351021031](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46351021031)
ran ten disjoint partitions, seeds 90000–90499, all four policies and all five
difficulties, up to 300 voyages per career. Each partition passed. The
executable steps took roughly 12.5–16.8 seconds per 1,000-career partition.

| Metric | Count |
| --- | ---: |
| Careers | 10,000 |
| Commands | 30,617,315 |
| Accepted commands | 30,584,119 |
| Voyages | 1,630,748 |
| Encounters | 7,500,594 |
| Saves | 602,489 |
| Rollbacks and torn writes (each) | 197,667 |
| Moon victories | 1,232 |
| Retirements | 5,848 |
| Defeats | 2,584 |
| Active, unfinished | 336 |

All 36 nonzero campaign event IDs were offered and accepted (the moon claim
uses the real ending API); all 14 encounter categories and all 17 encounter
actions were exercised. Not a claim of exhaustive cross-product state or
source branch coverage. The previously uncovered events now include 193
Dragonfly rewards and lightning shield upgrades each, 44 Scarab kill rewards
and hull upgrades each, 308 failed experiment acknowledgements and 12 Wild
departure events. Giving up the artifact succeeded 369 times; mercenary
dismissal succeeded 3,753 times, and 17,672 equipment sales succeeded.
The deliberate coverage decisions use normal production commands; no live
state injections or boss weakening. Gear planning accounts for shield
capacity and Scarab's restricted effective weapons. The separate 100-career
sanitized persistence A/B job also passed.

Moon victories out of 500 careers per cell:

| Policy | Beginner | Easy | Normal | Hard | Impossible |
| --- | ---: | ---: | ---: | ---: | ---: |
| Merchant | 456 | 389 | 147 | 2 | 0 |
| Pirate | 3 | 0 | 0 | 0 | 0 |
| Navy | 128 | 68 | 23 | 1 | 0 |
| Explorer | 12 | 3 | 0 | 0 | 0 |

The policies intentionally differ in goals, and coverage mode deliberately
selects some adverse outcomes. Neither these win counts nor the 2,250
port-stalled careers establish engine bugs or difficulty imbalance.

## Remaining work

Improve higher-difficulty budget/routing, combat disengagement and criminal
policy. Distinguish financial stranding from actual engine defects. Add a
directed-graph deadline feasibility audit, more cross-quest transition/reward
checks, sequence-wrap tests, and controller-only PyBoy replays of any newly
discovered defects. No reproducible production defect was established by
these matrices. Keep the original rules and balance unless a defect is
demonstrated against the Palm source. Rebaseline after RNG or game-rule
changes rather than requiring identical seed outcomes across builds.

## Win-oriented benchmark (#137)

The optional `--competitive` variant keeps the four existing roles and starting
skill allocations so comparisons isolate decision policy. It buys affordable
defensive gear, escape pods and survival gadgets; values fuel range, shields
and repair costs in ship purchases; uses risk-aware route scoring and a
second-leg estimated trade margin without future quotes or remote stock;
chooses surrender or bribes before an estimated lethal escape attempt; and
avoids speculative high-risk quests. Combat uses visible hull/class, own ship
state and estimated opponent gear/skills, not the actual hidden enemy loadout.
Competitive explorers do not probe hidden quest offers. These are still
heuristics, not a proven optimal policy; known quest state and own ship stats
are available through the engine. The legacy policies remain unchanged for
coverage and are not strictly screen-only players.

Run on a common commit, with identical seeds and budgets, no coverage or
forced retirement:

```sh
make -j4 build/test_playthrough CC=gcc
build/test_playthrough --seed 92000 --seeds 100 --max-voyages 600 --max-days 1000 --max-commands 60000 --save-every 0 --corrupt-every 0 > baseline.jsonl
build/test_playthrough --seed 92000 --seeds 100 --max-voyages 600 --max-days 1000 --max-commands 60000 --save-every 0 --corrupt-every 0 --competitive > competitive.jsonl
python3 scripts/summarize_playthrough.py competitive.jsonl --balance-compare baseline.jsonl
```

The stress workflow runs five such partitions, 500 careers per role/difficulty
per variant (20,000 careers total). The comparison reports Wilson intervals,
paired wins, defeats, stalls, budget stops, median days to win, peak port worth,
and fatal encounter kind. It is exploratory, not an acceptance win-rate gate;
reserve disjoint holdout seeds for tuned policies. Budget-stopped careers are
unfinished, not deaths. Peak worth is sampled at ports and the ending, not
at every command. No production rule or save-layout changes are needed.

### Competitive iteration 1: observed failure, not a balance result

[Run 46440097408](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46440097408), commit `4b9ab69`, completed all 20,000 paired careers. Wins per 500 careers (old / competitive), all without coverage or forced retirement:

| Role | Beginner | Easy | Normal | Hard | Impossible |
| --- | ---: | ---: | ---: | ---: | ---: |
| Merchant | 486 / 478 | 473 / 90 | 348 / 2 | 3 / 0 | 0 / 0 |
| Navy | 389 / 478 | 345 / 64 | 195 / 0 | 9 / 0 | 0 / 0 |
| Explorer | 178 / 462 | 101 / 78 | 28 / 0 | 1 / 0 | 0 / 0 |
| Pirate | 13 / 42 | 1 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |

Competitive policies recorded no defeats, but all Hard and Impossible careers
were port-stalled. The two-volley worst-case risk threshold prioritized costly
surrender too early. Empty-hold ransoms and lost trading capital are plausible
causes; the next revision reports the actual surrender/ransom counts and final
cash/debt. This is not an improvement in win rate on the harder levels.

### Competitive iteration 2

Prefer flight while the estimated next enemy volley is survivable; approximate
hit and escape probabilities from visible ship class and estimated skills.
Price cargo exposure into routes, allow low-risk profitable round trips, use
risk-weighted paths to known quest goals, avoid unnecessary bribes, keep a
cheap legal unit when repositioning through pirate space, reserve moon-trip
funds, and outfit a new hull after the purchase (ordinary gear is sold during
hull replacement). Last-resort liquidation uses actual market commands.

The paired benchmark reuses the exploratory seeds from iteration 1. It is
not an independent holdout. A separate Hard/Impossible exploratory run
compares legal 20-point skill presets and an optional Flea start (actual ship
purchase at the initial port, not injected cash or a new starting rule).
`--skills P,F,T,E` overrides the starting allocation with four 1..10 values
summing to 20. `--flea-start` is only allowed with competitive merchant mode.
Record those flags and the policy revision in replay/results. No new
production difficulty, NG+ skills or game-state modifications are introduced.

### Classic holdout for revision 2 (#137)

On `cce4d5d`, the two fixed policies played the same 500 seeds (13,700,000–13,700,499)
per role and difficulty. This block is separate from the earlier exploratory
runs. Treat these seeds as used for any future tuning. No coverage forcing,
retirement, skill overrides, Flea start or NG+ modifiers were active. Each
cell shows **baseline / competitive** moon victories out of 500 at 600 voyages.

| Role | Beginner | Easy | Normal | Hard | Impossible |
| --- | ---: | ---: | ---: | ---: | ---: |
| Merchant | 485 / 459 | 479 / 383 | 346 / 171 | 1 / 49 | 0 / 6 |
| Navy | 379 / 457 | 349 / 366 | 185 / 110 | 13 / 20 | 0 / 3 |
| Explorer | 150 / 397 | 85 / 302 | 25 / 121 | 0 / 24 | 0 / 3 |
| Pirate | 492 / 491 | 374 / 441 | 38 / 140 | 0 / 3 | 0 / 0 |

Merchant results depend on the horizon. We replayed the same Hard and
Impossible seeds with 1,000 voyages, 1,667 days and 100,000 commands.
All budget stops in these four competitive cells reached the voyage limit.
The intervals are 95% Wilson intervals for a win within the stated limit.

| Competitive merchant | Wins | Win rate (95% CI) | Defeats | Port stalls | Budget stops |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hard, 600 | 49 | 9.8% (7.5–12.7%) | 1 | 313 | 137 |
| Hard, 1,000 | 126 | 25.2% (21.6–29.2%) | 1 | 314 | 59 |
| Impossible, 600 | 6 | 1.2% (0.6–2.6%) | 1 | 420 | 73 |
| Impossible, 1,000 | 36 | 7.2% (5.2–9.8%) | 1 | 421 | 42 |

Of the 137 Hard careers cut short at 600 voyages, 77 won with the larger
budget. On Impossible, 30 of 73 did. In each group one more career stalled
at port. Baseline wins stayed at 1 and 0 respectively. The median cash
among competitive port stalls at 600 voyages was zero on both difficulties.
The median stall day was 24 on Hard and 19 on Impossible. Investigate early
financing and trade reserves before adjusting difficulty. A port stall means
the policy stopped progressing. It does not establish that the game offered
no legal way out. These estimates apply only to the tested bots and budgets.

Reproduce in Bash with a fresh output directory. The original run used
ten 50-seed partitions per variant. The summary validates every pair and
reports individual stop reasons. In the totals, `budget` is the command
limit and `contact_budget` is the encounter step limit. Both count as
censored runs along with day and voyage limits. A forced retirement in
either input invalidates the paired comparison.

```bash
set -e
make -j4 build/test_playthrough CC=gcc
out=$(mktemp -d)
compare_block() {
    local role=$1 level=$2 voyages=$3 days=$4 commands=$5 seed
    local dir="$out/$role-$level-$voyages"
    mkdir "$dir"
    for ((seed=13700000; seed<13700500; seed+=50)); do
        local args=(--policy "$role" --difficulty "$level" --seed "$seed" --seeds 50
                    --max-voyages "$voyages" --max-days "$days" --max-commands "$commands"
                    --save-every 0 --corrupt-every 0)
        build/test_playthrough "${args[@]}" > "$dir/base-$seed.jsonl"
        build/test_playthrough "${args[@]}" --competitive > "$dir/competitive-$seed.jsonl"
    done
    python3 scripts/summarize_playthrough.py "$dir"/competitive-*.jsonl \
        --balance-compare "$dir"/base-*.jsonl --expect-mode competitive \
        --expect-matrix 13700000 500 "$role" "$level"
}
compare_block all all 600 1000 60000
compare_block merchant 3 1000 1667 100000
compare_block merchant 4 1000 1667 100000
```

### Challenge lab (experimental, #135)

See [NG+ difficulty lab](NG_PLUS_DIFFICULTY_LAB.md) for separate host-only
rule profiles, 20–25-point starting allocations, and matched-seed tests of
Hard, Veteran, Elite, original Impossible and Impossible+. The v1 ROM
cannot enable these rules; the standard simulator and all five legacy
modes remain unchanged. The lab uses an ephemeral in-memory save and
ranking for the existing invariants, not a released NG+ save format.

## Revision 3 — liquidity and mixed cargo experiment (#137)

The opt-in `--competitive --resilient` policy is tested against unchanged
competitive revision 2. Both use ordinary game commands, the same RNG,
same shipyard/market accounting assertions, and real fresh careers.
The new policy cancels recurring costs earlier, uses visible refund and
trade-in quotes to sell ordinary gear or downgrade a distressed ship,
borrows only small legal shortfalls, and maintains adaptive liquidity.
A cautious merchant can keep the Flea longer on higher difficulties.
Use actual departure fees/toll and current fuel to distinguish a legal
warp from a projected refueling expense. Consider two greedy mixed-cargo
allocations (net gain per credit or per bay), including forecast margin
and public route risk. No hidden market prices, remote stock, RNG
lookahead or injected funds. These are hand-authored heuristics, not
human-equivalent agents, and the existing quest-target shortcuts remain.

Both revisions support `--diagnose-stalls` to report whether a final
port stall still has an immediately legal warp, or is blocked by
debt, insufficient fuel/range, fees/toll, or unarmed Wild. These are
current-state categories, not proof that no recovery is possible.
Report recovery equipment sales, ship downgrades, loans and mixed loads.
Default v2 output and policy stay unchanged when the new options are off.

The paired recovery benchmark compares the same policies, allocations,
Flea request and seeds at 20/22/25 points on Hard, Impossible and both
current ultimate candidates. Use distinct fresh blocks for exploratory
and confirmatory comparisons. Count actual Flea purchases, not merely
the request. The owner wants roughly 50% success for a highly skilled
25-point human on Impossible+; bot results alone cannot establish this.

## Revision 4 — capital-first experiment

`--competitive --capital-first` extends opt-in revision 3, which remains
available independently. Try an early legitimate Flea downgrade when a
merchant with little cash can actually buy one, retain it longer, delay
discretionary spending and reserve cash for a minimal onward hop using
visible geometry, fuel and tolls. Estimate ordinary pirate exposure
from public government strength, voyage ticks and the Flea's halved
roll. Use that estimate in route and mixed-cargo risk; favor surrender
of cheap cargo when expected flight repair cost is greater, and avoid
selling the last inexpensive cargo in a risky orbital encounter.
These are provisional heuristics, not guaranteed survival estimates.
No game-engine rules or default v2/v3 behavior changed.

Diagnostic output includes fuel/repair spending, quoted empty-hold
ransom charges, removed cargo acquisition basis, voluntary early Flea
purchases and cheap surrender decisions. At a stop it reports minimum
visible onward refueling/toll outlay, available bank loan, sum of
individual equipment refund quotes and largest compatible trade-in
credit. The refund sum is not a guarantee that every item can be sold
simultaneously; financing quotes are not proof of a recoverable career.
Do not confuse immediate onward cost with the total cost of surviving
the next voyage. Compare v3/v4 on seeds 101000–101149, same builds,
starting requests and four difficulty profiles; report actual results
before selecting another policy. Keep #137 and #135's human target
separate from the simulation.

## Revision 5 — adaptive growth (#137)

Opt in with `--competitive --adaptive-growth`. Retain v3 on Hard and
nonmerchant roles because v4 regressed in several of those cells. On
Impossible merchants, start with v4 capital preservation and legal
Flea conversion. Once shielded with adequate working capital, use the
less conservative v3 trading risk estimates; fall back if liquidity,
debt or defenses deteriorate. No rule changes or future RNG access.

Evaluate larger shield-capable merchant hulls using current visible
local stock, own price quotes, known geography and estimated destination
prices. Budget the ship, first shield, basic weapon and two plausible
cargo loads before buying, with at least 10k or 25% of cash remaining.
Require positive estimated incremental voyage profit and payback within
100 profitable legs. Prefer estimated improvement per invested credit,
not size alone. This is a deliberately approximate one-leg ROI model,
not guaranteed future revenue. Actual purchases must pass production
engine accounting and gear transfer checks. Avoid unnecessary expensive
weapons, favor an extra cargo bay and retain defense upgrades.

Record actual liquid gains/losses between departure and arrival at the
intended system (same hull, after actual cargo sales, less estimated
missing fuel/repair costs), using a bounded rolling mean. Reset the
route memory on growth purchases; redirected/rescued voyages with a
different hull do not become route samples. Use this alongside current
forecast and recent visits to escape bad trading loops without permanent
blacklists. No remote stock, copied RNG execution or fixture credits in
frequency samples.

Diagnostic outputs include first cash milestones (10/50/100/250/500k,
voyage index plus one; zero means never observed at a port), growth
upgrades, growth-phase voyages and observed route legs. Compare win
counts, winner median days/voyages, paired voyage deltas among mutual
wins and censored budget wealth. Winner medians are conditional on
winning and not a population time-to-win estimate.

CI uses 150 fresh seeds 102000–102149 for v3/v4/v5 across five builds
and three modes (6,750 executed careers), plus 300 careers at double
the voyage cap on the same 25-point ultimate A seeds as a censoring
diagnostic. This is not independent evidence or approval of a 2,000-
voyage grind. The owner's target remains approximately 50% win chance
for a highly skilled human at 25 points, not a mandatory bot threshold.

## Revision 6 — informed growth and moon financing

`--competitive --informed-growth` adds an isolated merchant experiment
on Impossible and ultimate candidates. Keep v5 available as before.
When sufficiently solvent, buy ordinary newspapers and remember only
published status reports, using the original 15% daily disappearance
chance to discount temporary 50% price increases. Old observed market
quotes also decay toward average price. Do not read unpublished remote
status, exact quotes or inventory, and do not sample live RNG.

**Historical routing note.** The artifact experiments below predate the
[clue-based route planner](SPECIALIST_STRATEGIES.md). The old competitive
runner could route directly to the hidden buyer. Replays with the current
runner search high-tech systems and can give different results.

Allow ROI evaluation of larger shielded weaponless cargo ships (Beetle).
Take offered artifact delivery contracts when a solvent captain has a
shield-capable hull; use the existing accepted-quest route policy and
original 20k reward. Artifact risk remains real. At an actual local moon
offer, a debt-free captain with at least 565k net worth but insufficient
cash may trade down to a compatible shield-capable hull using exact
quotes, budgeting moon price, ordinary basic defense and 15k onward
cash. Do not liquidate before reaching an actual offer. At that worth
threshold pursue advertised moon sellers or exploration and avoid
further discretionary upgrades. No new rules, quest rewards or schema.

Compare v5/v6 on Impossible and Impossible+ A at 20/22/25 points on
150 fresh seeds 103000–103149, and the predeclared replication block
104000–104149 for trader-heavy and engineer-heavy 25-point builds
(4,800 executed careers). Report wins by 250/500/750/1000 voyages,
conditional winner medians and paired voyage changes. Bot rates are
not human probabilities. The earlier extended budgets are diagnostic,
not targets for enjoyable play.

## Exact acceptance matrix

The extended workflows require the exact Cartesian product of requested seeds, policies and difficulties, including mode (coverage, baseline, competitive), classic challenge and 20-point skill budget. Equal row counts or two equally truncated runs are insufficient. Reports reject missing/unexpected/duplicate keys and incomplete directed graph runs. Run the single V1 software acceptance workflow from Actions on a selected candidate branch/tag to collect all eight checks against the same commit; it never publishes or freezes a release. Individual extended workflows remain available independently.


## Revision 7 — isolated informed-policy ablations

Revision 6 regressed all 16 matched build/mode comparisons at the 1000
voyage cap despite faster conditional wins and higher wealth among many
budget-limited careers. Keep v5 the reference. The focus-mask experiment
`--competitive --focus-growth N` uses v5 plus explicitly selected options:
1 = feasible moon financing, 2 = news/decaying quotes, 4 = shielded
weaponless cargo hulls, 8 = artifact contract. 15 combines all four.
V6 remains available as a separate historical control. Compare one
factor at a time rather than assuming the combined result identifies
which factor caused the regression.

For the finance option, remember actual advertised/encountered moon
sellers. Only pursue them before cash is sufficient when public
technology and conservative trade-in estimates allow a shielded
replacement, basic outfit, moon and onward reserve. Low-tech or
otherwise infeasible moon ports do not freeze the merchant's trading
plan. Exact local quote and actual campaign offer gate the trade-down.
Do not liquidate special equipment, committed cargo/passengers, or
replace a reactor ship. Budget a small token cargo on funded final
voyages rather than risking the entire moon fund. No new game rule,
quest reward, hidden market read or fixture funds in frequency samples.
Diagnostic counts record moon offer visits, blocked attempts and funded
travel. These hypotheses need matched results, not assumed improvements.

Compare v5 and each isolated focus option on two skill allocations at 25
points and a 22-point build, both classic Impossible and ultimate A,
150 fresh matched seeds per cell. The combined mask is a separate
exploratory condition. Repeat promising individual options on new
seeds before recommending a production calibration. Historical original
rules and schema remain unchanged; main's semantic save validation and
acceptance-matrix documentation are included in the branch.

## Shortlisted merchant validation

The 5,400-career isolated feature comparison on 105000–105149 found
news/price decay improved victory counts in all six cells. The revised
financing feature was near-neutral, weaponless cargo upgrades regressed,
and artifact contracts made little difference. Do not adopt the bundled
v6 or all-feature mask merely because some winners were faster.

Compare v5 against `--focus-growth 2` and `--focus-growth 3` (news,
and news plus corrected financing) on a new exact 200-seed block
106000–106199, with 107000–107199 predeclared replication for the two
main 25-point builds. Test a fixed pilot/trader/fighter allocation
with engineering increasing at 20/22/23/24/25 points, additional
25-point allocations and original Impossible control. Eleven jobs,
6,600 executed careers. No Beetle or artifact changes in the shortlist.
Validate exact expected seed/build/difficulty/profile/revision/mask,
not just equal paired counts. Compare cumulative actual wins at
250/500/750/1000 voyages and paired time among mutual wins. No change to
game rules, access requirements or the ~50% expert-human target.

## Shortlist result and candidate A reference

All 11 jobs in workflow 46539720824 passed on 0433189. In the
predeclared replication block (107000–107199), news plus corrected
financing won 96/200 trader-heavy and 98/200 engineer-heavy 25-point
Impossible+ A careers at the 1000-voyage cap. Original block:
79/200 and 88/200 respectively. Across the two blocks these are
175/400 (43.75%) and 186/400 (46.5%). The engineering ladder
(106000–106199) gave 67,85,83,90,88 wins at 20/22/23/24/25 points.
Do not overinterpret adjacent nonmonotonic rates. Classic controls
won 105 and 107 out of 200; quicker wins did not always improve
final classic win counts. Keep candidate A's rules as a provisional
human-playtest reference; no further increases or reductions on this
evidence alone. Preserve mask 3 as a confirmed stronger ultimate
merchant policy, and all historical variants. A 49% result in one
replication block is not a measured expert-human success rate.

## Bounded capital exposure experiment

Mask 16 is a single optional bot change; mask 19 combines it with
confirmed news + financing (mask 3). Reserve up to 35% of otherwise
tradable cash for vulnerable captains on pirate-exposed routes,
reduced for an energy shield and tapered at 15–30k cash. Exempt
routes with estimated pirate exposure <=30%, shields >=200, cash
>=30k, and funded final voyages. Estimates are public-data heuristics,
not true future encounter odds. Never change engine rules or force
a merchant to take an otherwise illegal trip. Record selected
risk-limited legs and reserved funds; these are decision budgets,
not realized losses avoided.

Compare reference and candidate on 200 new seeds per cell, 7 cells
(2,800 careers), including two predeclared 25-point replication cells,
22-point progression and classic Impossible control. Count actual
wins within 250/500/750/1000 voyages, port stalls and paired winning
times, not survival alone. Preserve the same lab engine baseline
for a clean comparison. Current main has moved significantly,
including overlapping galaxy/encounter/recovery/save files; reconcile
those changes separately and rerun balance validation before any
integration. No final cartridge rules, unlocks or migration in this
experiment.

## Corrected-engine balance revalidation

All 15 workflows on 29df7e9 passed. Re-running the shortlist on the
Palm-correct geometry yielded 182/400 (45.5%) engineer-heavy and
155/400 (38.75%) trader-heavy 25-point ultimate A wins with mask 3
on the earlier validation/replication blocks. The separate risk-budget
comparison (46680087986) improved all seven matched cells. Ultimate A
25-point engineer: 201/400 to 211/400 (50.25% to 52.75%); trader:
180/400 to 188/400 (45% to 47%). Balanced 25: 104/200 to 108/200;
22-point engineer: 95/200 to 99/200. Classic engineer control:
121/200 to 126/200. Across all seven matched cells wins 701 to 732,
port stalls 480 to 439. No deaths. The risk cap helps modestly,
not universally faster: conditional winning voyage medians vary and
median change among mutual winners is zero in each cell. These are
repeated builds/seed blocks, not independent human observations.
Keep mask 19 as a provisional stronger merchant reference, mask 3 as
control; stop tuning ultimate A's rules until real human feedback.
