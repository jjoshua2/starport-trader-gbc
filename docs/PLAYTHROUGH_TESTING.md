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

## Exact acceptance matrix

The extended workflows require the exact Cartesian product of requested seeds, policies and difficulties, including mode (coverage, baseline, competitive), classic challenge and 20-point skill budget. Equal row counts or two equally truncated runs are insufficient. Reports reject missing/unexpected/duplicate keys and incomplete directed graph runs. Run the single V1 software acceptance workflow from Actions on a selected candidate branch/tag to collect all eight checks against the same commit; it never publishes or freezes a release. Individual extended workflows remain available independently.
