# Experimental NG+ difficulty lab

Related: #135 (difficulty), #137 (bot calibration), #79 (legacy), #1 (v1 release).

Keep all five original modes and IDs forever. Original Impossible stays
Impossible in v1; "(Im)possible" is a possible later display alias only.
The candidate post-v1 order is Hard, Veteran, Elite, Impossible,
Impossible+. These names and ordering are provisional, not commitments.

## Initial knobs

| Profile | Base | Exact ship weights | Extra ship trials | Extra gear trials | Chance of filling one extra slot per gear category | Enemy pilot/fighter/engineer bonus |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Classic Hard | 3 | No | 0 | 0 | 0% | 0 |
| Fleet-only diagnostic | 3 | Yes | 0 | 0 | 0% | 0 |
| Veteran | 3 | No | 0 | 1 | 0% | 0 |
| Elite | 3 | Yes | 1 | 1 | 25% | 0 |
| Classic Impossible | 4 | No | 0 | 0 | 0% | 0 |
| Impossible+ | 4 | Yes | 1 | 1 | 0% (already full) | 1 |

"Exact" changes only the candidate ship draw from the Palm inclusive
boundary (Flea 3%, Wasp 1%) to exclusive (Flea 2%, Wasp 2%).
Ship eligibility remains in force. Extra draws are added before the
existing clamp; slot fill is bounded by the ship catalog. The lab changes
ordinary pirate/police generation, including customs that reuse it, but
not traders, the Mantis or fixed quest ships. A bonus also changes bounty
and enemy skill comparisons; stronger does not guarantee lower player win
rates. The fleet-only row isolates the original #134 distribution choice.
No added economic penalty or arbitrary HP inflation yet. Veteran and Elite
are deliberately provisional and may cross in actual win rate.

## Host-only isolation

The separate target compiles the actual engine with ST_CHALLENGE_LAB
and links tests/challenge_lab.c. That macro is never used by the ROM,
and its header rejects SDCC. No new difficulty ID, UI menu entry,
rank category, save format or unlock flag is created. Ordinary classic
builds use the unchanged 20-point validation and formulas. Lab classic
with 20 points must produce identical gameplay telemetry on matched seeds.
The lab reuses the existing harness's private in-memory CRC save/rank
checks; **never treat these as persistent NG+ careers or import them into
a cartridge.** Configuration is fixed for the process and not serialized.
Scores are classic test bookkeeping, not valid cross-profile leaderboards.

```sh
make -j4 test-challenge-lab build/test_playthrough-lab
build/test_playthrough-lab --competitive --policy merchant --challenge impossible-plus --skill-budget 25 --skills 10,1,10,4 --seed 94000 --seeds 200 --max-voyages 1000 --max-days 1500 --max-commands 100000 --save-every 0 --corrupt-every 0 > plus.jsonl
```

Every starting skill is 1..10 and the total must match the explicit
budget (20..25). The player still gets a Gnat, pulse laser and 1,000
credits. Extra skills are an experimental surrogate for future #79
progression, not an actual moon-unlock implementation. `--flea-start`
is the legal initial shipyard purchase from revision 2, recorded both
as a requested strategy and whether it actually executed.

## First exploration

CI compares six profiles on the same 200 new seeds (94000–94199),
1000-voyage budget, fixed policy and skill build per job. Twelve jobs
cover merchant 20/21/23/25 points, matched Gnat/Flea at 20 and 25, and
navy/pirate/explorer at 20 and 25 (14,400 total careers). The summarizer
rejects differing seed sets or incorrect skill budgets and separates
wins, deaths, stalls and time limits. These are exploration seeds,
not a final holdout. Reserve disjoint seeds after tuning. Compare
within a build; 20 vs 25 also changes the allocation intentionally.
The current bots still struggle with financial recovery and piracy.
A profile that wins less is not automatically fair or appropriately
balanced. Validate on several policy families and human playtests.

## Distinct modifiers and randomized Hard+ (experimental)

The older Veteran/Elite presets remain diagnostics, not menu tiers. Six
independent knobs now exist: Warzone uses Elite fleet and equipment rules;
Trade War adds three percentage points to port purchase spread (not sale
quotes or RNG); Police State halves the ordinary inspection roll range
(still at most once per voyage, respecting cloak); Hostile Frontier adds
two pirate-strength points only in systems already having pirates;
Scarce Resources increases paid fuel and hull repair unit prices by
25%, rounded up (nominal resale/insurance valuation unchanged);
High Stakes raises escape-pod Flea recovery cost from 500 to 1500 credits.
All values are exploratory. Hard+ selects exactly one of six using an
independent seed mix before galaxy initialization. A native custom mode
accepts a bitmask 1..63 on Hard or Impossible. The old Impossible+ combat
candidate remains reproducible; `impossible-plus-mix` tests a curated
Warzone/Trade War/High Stakes combination on Impossible with stronger
crew. Never change original Impossible. Combined achievement-lab binaries
persist the selected challenge metadata for the career and verify
challenge completion awards, not classic clears. The engine still uses
process-local experiment configuration; these are not portable resume
files or real NG+ unlocks. The CLI and benchmarks deliberately permit
fresh experimental runs for calibration.

## Simplified scenarios and ultimate candidates (latest experiment)

The previous six-knob product proposal is superseded. The legacy profiles
remain selectable by explicit diagnostic names (including warzone-legacy,
trade-war, police-state-legacy, hostile-frontier, scarce-resources,
high-stakes, hard-plus-six, impossible-plus and impossible-plus-mix).
These are not player-facing options or achievement modes.

- Warzone: dangerous governments (original pirate strength >=4) get one
  extra pirate-strength point and stronger ordinary pirate fleets/equipment;
  quieter systems are unchanged. Police are not made stronger by Warzone.
- Police State: halve ordinary pirate strength, raise existing police
  strength by two up to seven, double the usual inspection chances.
  Lawful traders may benefit. No police introduced into original zero-police
  governments; existing cloak and once-per-voyage rules remain.
- Trade Embargo: the western half of the map cannot export Robots; the
  eastern half cannot export Machines. Existing imports, prices, stock,
  orbital trade and quest cargo are not changed. The market shows unavailable
  purchases; future UI must label the public regional rules, not expose hidden
  prices. Other goods and routes remain viable in principle; measure them.
- Bonus Wormhole Network: the original directed six-world ring gains its
  reverse edges, adding route choices with ordinary fuel tax and encounters.
  Unlock via Time and Space (successful singularity experiment), separate
  from the Hard+ core draw; ordinary wormhole use is insufficient.

Hard+ discovery is a profile-level unlock on confirmed creation, not a win.
The strict access model uses actual committed moon victories: one for NG+,
Hard+ and original Impossible in the post-v1 menu, two for Impossible+.
The 25-point cap remains. No repeat draws among undiscovered core scenarios;
when all three are discovered, Hard+ draws from all three so it remains replayable.

Impossible+ v2 and v3 are experimental standalone presets on original
Impossible: tougher enemy gear/crew, increased pirate presence in already
dangerous systems and regional embargo rules. v3 adds another opponent ship
trial. Neither is a final balance commitment. Compare 20/22/25-point merchant
builds and 20/25-point navy builds plus explorer25 on 200 fresh matched seeds.
Measure stalls separately from defeat. The bot now estimates public scenario
route risks and export restrictions; do not compare directly to old six-knob
rates without matching the policy. No automatic stacking or arbitrary fuel,
repair or escape-pod cost inflation in the intended preset. A genuinely harder
but solvable ultimate mode with a useful skill-budget benefit is still the goal.

The owner's expert-human Impossible+ design target is about 50% moon wins
with 25 starting points. Native bot win rates are not human estimates; use
solvency and strategy diagnostics before tuning candidate rules further.

## Live career-local rule implementation

The achievement review engine now uses the immutable scenario byte in its own STGalaxy, not the experimental process-global profile. Classic starts have rule zero. The selected-profile constructor authorizes the budget, mode and discovered scenario using committed moon victories; random Hard+ draws undiscovered core scenarios first, then retries among all three indefinitely. Scenario and achievement metadata must agree in the actual review save writer and recovery decoder. The ordinary game's build is unchanged. The unpublished A917 layout is replaced by AA17 (one additional serialized byte on SDCC, no migration).

Warzone applies the documented extra pirate strength in already dangerous governments plus extra ship/gear trials, exclusive ship weights and a chance of filling one spare slot. Police State halves pirate strength, raises existing police presence and halves inspection roll ranges. Trade Embargo blocks the documented regional exports without changing imports, stock or quote RNG, including a defensive check at purchase. Wormhole Network adds reverse edges to travel validation, navigator cursor and bitset, range count, regional newspaper scan and departure-reserve calculation. Impossible+ provisionally implements the v2 candidate (one extra ship and gear trial, stronger ordinary pirate/police crew, regional embargo and increased piracy in dangerous governments); human balance is not established. The separate host diagnostic profiles remain reproducible.

GCC and Clang passed actual selected-player constructor/save, achievement, save-integrity and challenge-lab suites. New fixture tests cover four consecutive Hard+ starts, locked modes, mismatched rule/save rejection, all 120 worlds' quotes and RNG parity, stale-quote rejection, reverse map edges, scenario ranking/ending award separation and family-profile isolation. The moon-endings and experiment achievement used to unlock the test modes are explicitly fixtures. Native GBDK link/resource budgets, controller selection and explicit in-game rule explanations remain to be verified; the existing game menu still selects classic mode only. Do not advertise challenge availability in the ordinary cartridge until these are implemented and accepted.

### Commander setup candidate

The review build now exposes unlocked Rules on a sixth setup row between Engineer and Level. Classic retains the existing difficulty/point controls. Hard+ forces Hard and presents the actual offered core modifier before the unused-points and replacement confirmations; Impossible+ forces Impossible. Discovered individual modifiers remain selectable with the original difficulty control. The preview is read-only and the same setup seed/offer survives cancellation and reopening within that session; confirmed creation or a family-slot switch clears it. The constructor independently validates the offer, access and budget. No persistent bytes or ordinary-build changes. NG+ rankings identify the mode and modifier. Native CI still must validate the controller, ROM banking, cold resume and visual acceptance; the Impossible+ balance remains provisional.


### Exploration / Cartographer candidate

In the achievement review build, SELECT cycles the galactic Route, Tech and Explore views (preserving the available singularity shortcut). Explore displays exact visited/remaining world counts and solid/hollow markers, brighter for in-range worlds. Overlapping projected cells prefer reachable, then unseen worlds; the current/selected markers have final priority. Left/Right cycles only reachable unvisited worlds; Up/Down still cycles all reachable worlds. The ordinary local chart and the existing two classic-build views retain their controls. The renderer uses a separate bank-77 scratch frame, no new saved fields, and never changes travel eligibility or discovers hidden resources.

GCC and Clang each passed 65,536 exact coordinate projections, 3,872 chart/target cases, both directions including reverse wormholes, immutable game state and the all-visited no-op. A fixed, funded beginner fixture with 100,000 starting credits and the safe-contact preferences used real travel, encounter, maintenance and save commands to visit all 120 worlds in 171 voyages. Cartographer is absent until the last visit, then persists through cold restore without leaking to another profile. The BFS is test-only; no route solver, grants or changed achievement threshold are added to the game. This establishes functional attainability, not the economics of an ordinary career. Native GBDK link, 160×144 captures and controller/latency acceptance remain pending; no physical-hardware claim.

### Targeted rare-captain and bottle acceptance

A deterministic, funded beginner career (generated seed 98903; 500,000 starting credits) travels to a naturally reachable T7 port, purchases a Hornet, two military lasers and a reflective shield, then chooses long reachable ordinary flights. Original encounter eligibility and random rolls are untouched. GCC and Clang both observe all three captains and both bottles in 164 further voyages: Ahab 11, Conrad 31, Huie 164, old bottle 60, good bottle 51. The live wrapper is compared byte-for-byte with the uninstrumented engine for every reward; inappropriate actions are rejected without changing game state or awards. The test verifies the consumed gift, skill gain, tonic skill-total effect, no award before the accepted action, no repeat eligibility, active-contact save/reload, durable awards and other-profile isolation. This proves naturally rolled encounter availability and accepted reward wiring under an eligible setup, not the time or money required for ordinary careers. No probability, reward, threshold or save-schema changes. Native controller acceptance and broader encounter-rate calibration remain separate.

### Production-clock review cartridge distribution

The `Experimental achievement lab` integrated-native job now tests both
loading-only and production double-speed clock policies, explicitly checking
KEY1 on title, after career creation and after cold restore. Keep the ordinary
ROM on its independent schema 18 until full review acceptance. The double-speed
job publishes `starport-trader-achievement-review-tested-gbc` only after its
real controller, notification/audio, legacy and NG+ tests pass and the ROM
SHA-256 still matches the binary compiled before testing. The review artifact
contains a distinctly named 4 MiB ROM, exact tracked GPL source and license,
SHA-256 manifest, tested commit, ROM bank budget, CRC-validated review SRAM
layout summary and rebuild instructions. It does not contain any test SRAM.
Use a separate emulator save or a backed-up disposable compatible cartridge;
review schema 0xaa19 is incompatible with the ordinary pre-release format.
The package is an experimental review build, not v1 software or physical
acceptance. Actual double-speed native results, visual polish and hardware
inspection remain required.
