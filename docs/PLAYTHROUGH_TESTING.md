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
(checkpoints; zero disables corruption injection), --trace, --retire-at-budget.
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
  the codec intentionally stores the complete raw game payload. Rankings are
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

## Remaining work

Improve natural coverage of Dragonfly rewards, Scarab rewards, experiment
failure, Wild departure, giving the artifact, and crew dismissal. Improve
higher-difficulty budget/route planning, combat disengagement and criminal
policy, and distinguish financial stranding from actual engine defects.
Add per-quest transition/reward coverage, additional sequence-wrap tests,
and representative controller-only PyBoy replays of newly discovered defects.
No reproducible production defect was established by these runs. Keep original
rules and balance unchanged unless a reproducible defect is demonstrated
against the Palm source. Re-run this baseline after RNG changes; do not
require identical seed outcomes across different production commits.
