# Original Space Trader 1.2.2 bug corrections

Starport Trader aims for the original game design, not identical reproduction of
mistakes in the Palm implementation. Keep prices, rewards, deadlines, ship
statistics and the difficulty model unless a specific defect requires a change.
Every correction should name its source and have a regression test. New balance
changes and optional content are deferred until playtesting.

## Recovered Android reference

Russell Wolf (Brucelet)'s original Java source and public commit history survive
in [this archive](https://github.com/inferno986return/Brucelet-Space-Trader-archive).
Its [1.3.5 commit](https://github.com/inferno986return/Brucelet-Space-Trader-archive/commit/31fa4ad4c44583c1044a848c580e0c9823b161af)
matches the [F-Droid build metadata](https://gitlab.com/fdroid/fdroiddata/-/blob/master/metadata/com.brucelet.spacetrader.yml).
The Java sources explicitly annotate many original bugs. Use them as corroboration
of independently implemented corrections to the GPL-2.0-or-later Palm rules,
not as code to transplant from the GPL-3.0-or-later Android implementation.

Palm source: [archived C source](https://github.com/videogamepreservation/spacetrader/tree/master/Src).
Android source links below refer to 1.3.5's
[GameState.java](https://github.com/inferno986return/Brucelet-Space-Trader-archive/blob/31fa4ad4c44583c1044a848c580e0c9823b161af/app/src/main/java/com/brucelet/spacetrader/datatypes/GameState.java)
and its neighboring classes.

## Implemented corrections

| ID | Original defect | Corrected behavior / regression |
|---|---|---|
| OB-01 | SystemInfoEvent.c:654 recognizes heroes only at exactly 75, contrary to the 1.2.2 release notes. Also fixed in Android GameState.java:7777. | Hero stories at 75 and above; test_news. |
| OB-02 | SystemInfoEvent.c:698 gates moon/tribble buyer ads on regional disruptions; Android GameState.java:7813 explicitly corrects it. | Nearby peaceful markets can advertise quests; no change to disruption probability or price predictions. test_news. |
| OB-03 | Traveler.c:400 indexes a solar system using the commodity index when scaling stocks; Android SolarSystem.java:152 confirms. | The local system's size controls initial stocks and restocks. test_advance_worlds. No change to price or production tables; saved stocks are not retroactively changed. |
| OB-04 | Android CrewMember.java:105 documents a missed last-mercenary check that charged Zeethibal despite the intended free reward. | Zeethibal costs zero per voyage after Wild's delivery. Ordinary wages are unchanged. test_wild and ROM roster replay. |
| OB-05 | Traveler.c:890 tests villain before psychopath, making the five-candidate tier unreachable for ordinary psychopaths. The original preceding comment specifies stronger ships for psychopaths. Android retained the defect. | Check the stricter tier first; unchanged original roll counts and difficulty adjustments. test_opponent. |

| OB-06 | Traveler.c:468 / Skill.c:373 repeatedly truncate criminal record price transitions. | Preserve the exact pre-penalty price using ten bits (two SRAM bytes per slot). The 10% penalty and trader premium are unchanged; 100 cycles, save/reload, CRC rollback and v13 migration tested. |

| OB-07 | Palm Encounter.c:964 hides pirate bounty dialog for criminals but :1005 still pays them; Android GameState.java:5739 fixes the mismatch. | Only records >= -5 earn the ordinary pirate bounty; kills still improve the record. Test boundary before kill. Mantis unchanged. |
| OB-08 | Palm Traveler.c's gear selection advances while the roll is below the cumulative weight; ship selection uses an inclusive boundary for a zero-based roll. | Draw each original percentage bucket exactly. Single-draw weapon chances become 50/35/15 rather than 50/0/50; ship, shield and gadget draws match their source tables. Better-of-many progression, equipment strengths and all constants unchanged. Exhaustively test 400 draws. |

## Already protected in Starport Trader

- Event placement excludes occupied worlds and reserves fixed quest destinations
  (Palm Traveler.c:1500–1555 contains several incorrect conditions/indices).
  Scarab chooses an unoccupied wormhole exit or omits the quest when none is available; test_scarab covers collision exhaustion and routing.
- Total ship berth validation counts both passengers and hired crew, preventing
  the invalid downgrade described by Android GameState.java:1602 and :1623.
- Ship purchases account for retained rare equipment in the final price and
  reject unaffordable purchases atomically (GameState.java:1742).
- Insurance discount calculations are capped at 90 percent, including when the
  no-claim count exceeds 90 (GameState.java:1184 describes the original UI bug).

## Next verified candidates

- Dragonfly/Scarab headlines are now hidden when the quest offer is ineligible (GameState.java:7553–7555); test_boss_quests and test_scarab cover the gates.
- Implement the attack-fleeing option using its actual option state (GameState.java:5957) when that feature is ported.
- Marie Celeste follow-up customs should be canceled when illicit cargo has been
  discarded; see GameState.java:3475, :3661, :4635. Implement with that quest.

## Intentional unchanged mechanics

Moon advertisements are allowed before the commander can afford a moon (400k
net worth gate, 500k purchase), tribbles eat cargo, and reactor/invasion deadlines
remain consequential. These are gameplay, not bugs. Do not add sure-profit
price predictions to the newspaper.

## Antidote retry correction

The Palm code consumed the Japori pickup event when accepting the quest, even though escape-pod rescue resets the medicine status and tells the player the antidote can be collected again. Android `GameState.java:7261` documents this fix; the arrest path intentionally cancels the mission instead. Preserve the pickup while active (hidden until a rescue resets status), consume it only after delivery or arrest, and allow one successful delivery reward. If an old v8–v13 active save has already forgotten the location, rescue deterministically chooses a free non-reserved port without moving other quest events or changing market RNG. Tested in `test_campaign` including active SRAM reload, rescue, retry and no double reward.

Additional confirmed Android annotations: Ship.java:341 (fuel compactor valuation: already uses effective tank capacity here); GameState.java:7695/7713 (newspaper masthead should reflect current port: already true); GameState.java:5381/10016 (orbital trader free space: current bridge checks this; verify future plunder/boarding paths). These are not claims that every advertised Android bug has been recovered.

- Cargo.c `SellCargo` uses `ToSpend()/5*(Difficulty+1)` when dumping, inconsistent with the dialog's `ToSpend()/(5*(Difficulty+1))` and actual per-unit fee. The port uses the dialog's affordable-quantity formula for both UI and execution, with regression coverage at all five difficulties.

## Port regression: good standing decay

Palm `Traveler.c:581–585` decreases a positive police record toward clean every third voyage day. The port erroneously increased it, allowing a player to become a hero simply by repeatedly warping. Restore the original decrement, without changing the negative-record recovery cadence or market generation. `test_game` checks all five difficulties, the zero floor, and a rejected voyage's atomicity. This is a port parity repair, not an original Palm defect.

## Experiment/singularity safeguards

Palm WarpFormEvent.c consumes the singularity before DoWarp's debt/crew/insurance/tax checks. The port consumes it only once preflight succeeds. Traveler.c decrements a byte-valued rip probability by the entire imprisonment term without clamping, and calculates the intended destination's prices before a rip redirects the ship. Clamp the probability to zero, and calculate market quotes for the actual destination. Keep the original 25% initial probability (first rip forced), one percentage point decay per day, and one-use free warp. The final legal experiment day (status 11) remains visible in the quest log. `test_experiment` covers these boundaries, migration, CRC and the exact no-charge/no-day rule.

## Rare encounters

The original old tonic retries indefinitely when every skill is at maximum (Skill.c); the port preserves the original randomized skill adjustment and bounds, but skips the impossible retry when all skills are maxed. On Hard/Impossible it retains the original two +1 changes and one -3 change unless all skills are capped. Older save validation assumed skills never fall below the starting total 20, so v20 explicitly permits 19 after the old tonic. Captain exchanges atomically remove the exact donated reflective shield or military laser, compact matching strength slots, and only then award training. Marie customs are scheduled only after actual loot and canceled if no crystals remain, following Brucelet's original fix. Recovered cargo is selectable one unit at a time in the GBC encounter menu. The original one-time six-event bitmap and 5/1000 eligible-roll probability are preserved. `test_rare_encounters` verifies these cases and original captain attack/reputation consequences.

- `Encounter.c` warns that a reactor found in an inspection leads to arrest, but the actual `Submit` path only confiscates the reactor unless Wild is aboard. The port follows the executable rule for a normal inspection, and the general arrest rule for hostile surrender.

## Review triage: preserve the original mechanics

- Palm `Encounter.c:1895–1960` evaluates Jonathan Wild's departure after both pirate ransom and cargo-plunder branches. Restore this rule in the port: he leaves only if the pirate hull has more than one crew berth, even when the player's commodity hold is empty. Ransom, cargo capacity, and mission reward formulas remain unchanged. `test_wild` covers empty/nonempty holds and both berth cases.
- Palm `Traveler.c:549–551,1825–1827` explicitly treats a portable singularity as a wormhole arrival and uses that flag for the first-click Scarab encounter. Retain this behavior; `test_scarab` covers a singularity from a non-partner system. Do not reinterpret the narrative as a new quest restriction.
- The escape formulas retain Palm's comparisons and die ranges. The order of the two draws within a comparison is unspecified in the original C expressions, and the port deliberately does not promise identical Palm RNG streams. Keep the established deterministic port order; do not churn seeded replays for an equivalent distribution.
- Treat full or over-capacity cargo space as zero before subtracting, including with reserved quest space. This is defensive arithmetic, not a change in cargo capacities. `test_game` verifies no mutation on rejected buys and that sales can clear an over-capacity state.
