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
| OB-08 | Palm Traveler.c's gear selection advances while the roll is below the cumulative weight, skipping intermediate equipment. | Correct equipment draws to match their source tables: single-draw weapon chances become 50/35/15 rather than 50/0/50. Retain Palm/Android inclusive ship boundaries (Flea 3%, Wasp 1%, other ships unchanged) on all five v1 difficulties; #134 restores this balance after the shared-helper refactor. Better-of-many progression, equipment strengths and all constants unchanged. Exhaustively test 400 draws, including each ship roll against the original loop. Optional harder ship weights are deferred to NG+ (#135). |

## Rare-equipment transfer arbitrage

Palm `BuyShipEvent.c` charges 33,333/30,000/20,000 credits to retain Morgan's laser, Lightning Shield, and Fuel Compactor, while crediting 37,500/33,750/22,500 respectively in `ShipPrice.c`. For example, a Trader-3 Gnat carrying Morgan's laser and a compactor pays 10,083 credits to switch to a Firefly, then receives 15,717 to switch back: 5,634 credits created per cycle without trading or travel. Keep the port's existing retention fee equal to the ordinary 3/4 trade-in credit, making the same cycle cost 7,700. Restore the Palm choice to transfer or sell each compatible item, and allow purchases that sell incompatible gear. `test_shipyard` covers the cycle, optional sale, incompatible requests and exact-zero base ship price. No equipment list price, reward, or ship stat is changed.

## Partial rare-equipment transfers

Repeated Og rewards can legitimately fill more than one shield slot with
Lightning Shields. The port incorrectly disabled KEEP for the whole category
when the destination had fewer slots, forcing every copy to be sold. Palm
[`BuyShipEvent.c`](https://github.com/videogamepreservation/spacetrader/blob/64aec5d376679c0a9d1ca50f19af2951d33ea87c/Src/BuyShipEvent.c)
offers a Lightning Shield transfer whenever the destination has a shield slot;
its confirmation installs one copy. Preserve the port's existing retention of
multiple copies when they fit, and retain only the fitting copies when they do
not. Copies retain their slot order and remaining charge. Excess copies stay
in the trade-in, and the existing anti-arbitrage fee cancels the sale value of
each retained copy (33,750 credits per Lightning Shield).

The confirmation shows `KEEP 1/2` or `KEEP 2/3` and warns that some gear is
sold. SELL still sells the category. The all-gear-fits predicate remains
separate from the availability of a partial transfer. Host regressions cover
repeatable rewards, slot limits, exact quotes, refund caps, debt, insurance,
atomic refusals and nonprofitable hull cycles. Native tests use both actual
save codecs, verify KEEP/SELL and cancellation, and cold-resume the purchased
hull with the expected shield charges and credits.

## Review #2: preserve intended mechanics

- `Encounter.c:134–157,171–182` permits bribes during inspections, not after a patrol attacks. Restore that distinction in both the options and action paths; test_live_encounter covers an atomic rejection, ordinary inspections and surrender. This is a port regression repair.
- `Traveler.c:484–501` places Wild's refusal in warp preflight, not the port event selector. Keep the existing confirmed-dismissal warp flow; selling the last beam laser no longer hides local quests. test_wild covers delivery while unarmed and atomic warp rejection/dismissal.
- `SystemInfoEvent.c:577–579` checks the initial GEMULONRESCUED special when displaying the devastation story; `Traveler.c:1713` changes it to GEMULONINVADED on actual failure. Show devastation only after failure (including before acknowledgment), and not on peaceful or rescued visits. test_news covers the states. No change to invasion deadlines or rewards.
- Retain the debt gate on the actual net payment (including retained equipment), not the intermediate Palm ShipPrice. A Gnat with Morgan's laser can make the base delta to a Firefly negative while still owing 16,750 credits to keep the laser. Preventing that paid upgrade while in debt is consistent with the existing rare-transfer arbitrage correction and ordinary equipment debt restrictions. Genuine net-credit trade-downs remain allowed; test_shipyard checks both.
- Keep effective fuel capacity for valuation and refilling replacement ships, consistent with the Android Ship.java:341 valuation correction and a full-fuel purchase. The rare compactor still has 18 tanks; do not reintroduce the Palm order-of-installation quirk. Existing test_shipyard checks a full retained-compactor purchase.

- Keep automatic resource discovery when a voyage commits its destination, rather than requiring the player to open the Port Report as in Palm `SystemInfoEvent.c:377`. Unknown systems still use resource-neutral estimates; no forecast or RNG change. This is an intentional controller convenience, not exact information-discovery parity.
- Keep the existing 99,999,999-credit/debt ceiling (`ST_MAX_CREDITS`), rather than relying on the Palm signed-long range. It is a defensive numeric limit far above the 500,000-credit moon goal, not a difficulty modifier. The existing sale-preview regression verifies saturation rather than promising proceeds above the limit.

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

## Later audit disposition

- Dragonfly/Scarab headlines are hidden when the quest offer is ineligible (GameState.java:7553–7555); test_boss_quests and test_scarab cover the gates.
- Palm AppHandleEvent.c sets and Merchant.c saves AttackFleeing, but Encounter.c:1175–1181 tests AutoAttack instead of the option. Android GameState.java:5957 explicitly identifies this defect. Keep the owner-approved GBC auto-combat posture stop (#147/#154/#160): fleeing or surrendering ends repetition even with Right held. Manual attack remains available when offered. The original broken checkbox is not exposed; restoring an opt-in pursuit override would require an explicit change to the approved safety policy, not an automatic parity fix. test_live_encounter covers the default posture stop.
- Marie Celeste customs are canceled when the last salvaged crystals leave the hold. Orbital sales had left the flag set, so a later purchase in the same flight could trigger customs for unrelated cargo. `test_marie_orbit_sale` in `test_rare_encounters.c` plays both a partial and a complete sale followed by a fresh purchase.

## Shipyard and bank quotes

Palm `BuyShipEvent.c` checks the quote against `ToSpend()` before the swap. In `Traveler.c`, that function uses the current ship's insurance, but the next departure charges the new premium. With Reserve Fees enabled, an insured Trader 5 Gnat could spend 14,750 of 14,772 credits on a Firefly and leave 22 credits against a 46-credit bill. Paid hull and equipment offers now use the resulting insured value, including retained gear, existing no-claim discount and crew wages. Keep the original prices, insurance rounding, trade-down rules and option to disable the reserve.

The GBC credit ceiling also limited what the bank and shipyard could actually pay. Apply that limit to the displayed loan and final trade-in refund, after deciding which equipment to keep. `test_shipyard.c`, `test_bank_integration.c` and `emulator_service_test.py` exercise these boundaries and verify that a rejected purchase leaves the career untouched.

## Intentional unchanged mechanics

Moon advertisements are allowed before the commander can afford a moon (400k
net worth gate, 500k purchase), tribbles eat cargo, and reactor/invasion deadlines
remain consequential. These are gameplay, not bugs. Do not add sure-profit
price predictions to the newspaper.

## Antidote retry correction

The Palm code consumed the Japori pickup event when accepting the quest, even though escape-pod rescue resets the medicine status and tells the player the antidote can be collected again. Android `GameState.java:7261` documents this fix; the arrest path intentionally cancels the mission instead. Preserve the pickup while active (hidden until a rescue resets status), consume it only after delivery or arrest, and allow one successful delivery reward. Obsolete previews are not supported by the current codec. An active mission missing its pickup is therefore invalid; recover the previous complete record rather than inventing a new quest location. Tested in `test_campaign` including active SRAM reload, CRC-valid semantic rollback, rescue at the exact original pickup, retry and no double reward.

Additional confirmed Android annotations: Ship.java:341 (fuel compactor valuation: already uses effective tank capacity here); GameState.java:7695/7713 (newspaper masthead should reflect current port: already true); GameState.java:5381/10016 (orbital trader free space: current bridge checks this; verify future plunder/boarding paths). These are not claims that every advertised Android bug has been recovered.

- Cargo.c `SellCargo` uses `ToSpend()/5*(Difficulty+1)` when dumping, inconsistent with the dialog's `ToSpend()/(5*(Difficulty+1))` and actual per-unit fee. The port uses the dialog's affordable-quantity formula for both UI and execution, with regression coverage at all five difficulties.

## Port regression: good standing decay

Palm `Traveler.c:581–585` decreases a positive police record toward clean every third voyage day. The port erroneously increased it, allowing a player to become a hero simply by repeatedly warping. Restore the original decrement, without changing the negative-record recovery cadence or market generation. `test_game` checks all five difficulties, the zero floor, and a rejected voyage's atomicity. This is a port parity repair, not an original Palm defect.

## Rescue across the Gemulon deadline

Palm `Encounter.c:585–655` calls `Arrival()` before `IncDays(3)` in `EscapeWithPod`; `Traveler.c` generates the market's quotes in `Arrival()` but changes Gemulon's technology and government in `IncDays` when the invasion succeeds. The same ordering left stale high-tech prices after rescue in the port. Refresh local quotes only when the rescue actually changes Gemulon's market, after crew and police-record updates. No extra market restock or reroll at unaffected ports. `test_recovery` reproduces the pre-fix stale purchase quote and verifies tech-zero quotes, failed robot purchase, exact SRAM persistence, and unchanged RNG/quotes for rescue elsewhere. No change to the deadline or the insurance payout.

## Arrest safeguards

Palm `Encounter.c:666` calculates the fine from signed net worth and police record. Either negative net worth or a positive record (for example, a clean commander arrested with Wild) can yield a negative fine, creating credits. Preserve the existing port's nonnegative inputs, 500-credit minimum, and Wild's original 5% surcharge. `test_wild` covers both cases. For an unaffordable fine, Palm `Encounter.c:746` uses `CurrentShipPrice(true)`; retain the insured hull value despite tribbles and include remaining legal cargo. This is a port parity repair. Palm `Arrival()` only updates the destination market (`Traveler.c:2434`); do not add `Travel()`'s separate normal-arrival maintenance or tribble growth to arrests. Regression coverage distinguishes these paths.

## Patrol and artifact decisions

Palm `Encounter.c:1814–1837,1849–1890,2042–2131` asks before losing the artifact, surrendering to police or admitting a risky inspection. The port could commit these decisions on the first press. Use one warning with the actual fine and jail term when applicable. Include the first active reactor day because Palm's inspection prompt checks for a status above one while the confiscation code starts at one. Also confirm a routine Marie Celeste surrender because it removes both controlled lots and can lower the police record. An ordinary patrol takes the reactor without an arrest. Giving it up at customs leads to jail.

`test_quest_interactions` checks when confirmation is required. `test_live_encounter` compares previews with the charges, including an inspection followed by Wild's arrest. `emulator_encounter_actions.py` and `emulator_campaign_test.py` exercise the controls, compare all four SRAM banks on cancellation and check the accepted outcomes after a restart.

## Experiment/singularity safeguards

Palm WarpFormEvent.c consumes the singularity before DoWarp's debt/crew/insurance/tax checks. The port consumes it only once preflight succeeds. Traveler.c decrements a byte-valued rip probability by the entire imprisonment term without clamping, and calculates the intended destination's prices before a rip redirects the ship. Clamp the probability to zero, and calculate market quotes for the actual destination. Keep the original 25% initial probability (first rip forced), one percentage point decay per day, and one-use free warp. The final legal experiment day (status 11) remains visible in the quest log. `test_experiment` covers these boundaries, migration, CRC and the exact no-charge/no-day rule.

The Palm rip redirection itself is an in-flight alert (Traveler.c), not a newspaper story. Retain the port's separate "Warp redirected!" Port Report notice; global experiment-expiry and local Daled explosion headlines remain distinct (#99; test_experiment).

## Review triage: original debt and encounter mechanics

- Palm `Cargo.c:BuyCargo` refuses purchases only above 100,000 debt. Match the exact boundary in the market quantity preview and purchase; sales and repayment remain available. `test_game` covers the boundary and atomic refusal.
- Palm `Encounter.c:1895–1960` checks Wild's departure after either pirate ransom or cargo plunder. Restore the same spare-berth rule; `test_wild` covers both outcomes.
- Palm `Traveler.c:483–497` dismisses an unarmed Wild before later departure checks. Keep #114's corrected atomic preflight: a confirmed departure can dismiss Wild, but a debt-blocked or otherwise rejected departure leaves the whole career unchanged. `test_wild` verifies rejected and successful departure. No change to Wild's weapon requirement.
- B selects a nonaggressive action only when offered by the current menu, without silently fleeing from a fleeing trader or skipping a surrender. `test_live_encounter` covers the shortcut.
- Palm `Traveler.c:549–551,1825–1827` treats a successful singularity as wormhole arrival for the Scarab. Retain the existing behavior and regression test.

## Orbital quotes

Palm `Encounter.c:1605–1800` rewrites the destination BuyPrice/SellPrice arrays even when a player declines a deal. This can compound subsequent orbital quotes, alter dock prices without a transaction, and violate the lossless criminal quote invariant (OB-06). Keep the original price factors, rounding, eligibility, direction and chance, but use a separate deterministic contact quote and a single randomly selected eligible good; one quantity dialog, then travel resumes. No change to market prices or stock from accepting or declining. `test_live_encounter` and `test_encounter_save` cover the single offer, conservation, stability, no repeat, and reload.

## Rare encounters

The original old tonic retries indefinitely when every skill is at maximum (Skill.c); the port preserves the original randomized skill adjustment and bounds, but skips the impossible retry when all skills are maxed. On Hard/Impossible it retains the original two +1 changes and one -3 change unless all skills are capped. Older save validation assumed skills never fall below the starting total 20, so v20 explicitly permits 19 after the old tonic. Captain exchanges atomically remove the exact donated reflective shield or military laser, compact matching strength slots, and only then award training. Marie customs are scheduled only after actual loot and canceled if no crystals remain, following Brucelet's original fix. Recovered cargo is selectable one unit at a time in the GBC encounter menu. The original one-time six-event bitmap and 5/1000 eligible-roll probability are preserved. `test_rare_encounters` verifies these cases and original captain attack/reputation consequences.

- `Encounter.c` warns that a reactor found in an inspection leads to arrest, but the actual `Submit` path only confiscates the reactor unless Wild is aboard. The port follows the executable rule for a normal inspection, and the general arrest rule for hostile surrender.

## Cash-aware optional automatic maintenance (owner-approved UI convenience)

Original Palm `Traveler.c` automatic fuel and repair can spend the last credits on services. For the optional GBC automation, retain original paid unit prices, fuel-before-repair priority, and all manual actions. Reserve next-voyage wages/insurance (conservative fully serviced premium), the cheapest feasible direct departure fuel or directed wormhole toll, a basket of the cheapest currently quoted and stocked goods for half of usable empty bays (round up; retain 20 credits per reserve bay left unfilled when the local stock runs out), and normal debt interest where cash permits. Auto fuel can buy the minimum departure fuel even when there is insufficient trading cash; no discretionary top-up or repairs until those reserves fit. With auto fuel off, preserve cash for a manual exit. Excessive debt or no feasible exit prevents discretionary auto spending. Rich players receive full maintenance as before. No automatic commodity purchase, route choice, free repairs, hidden market information, RNG or save-layout change. Half-hold reserve is a provisional owner-directed convenience tuning choice, not Palm parity or a guaranteed profit. Test poor/rich, partial, no-funds, debt, wormhole and mixed-stock cases against real service functions; verify a ROM arrival leaves eight affordable cargo units and a reachable route.

## Review #3: preserve corrected-edition mechanics and controller UI

- Palm `Encounter.c` clears confiscated cargo but can leave its `BuyingPrice[]` behind in Arrested() and the initial Marie customs Yield. Keep clearing both cargo and its cost basis. The forced sale uses insured hull value plus remaining legal cargo only, never the phantom proceeds of confiscated goods. The fine still uses the pre-arrest net worth; no change to the fine formula. `test_wild` checks an unaffordable fine with priced legal and controlled goods; `test_quest_interactions` and `test_rare_encounters` cover ordinary confiscation and Marie Yield.
- Palm orbital TradeInOrbit permits typed purchases beyond the player's free bays and deliberately fudges the trader's available capacity for sales. Keep both actual free-bay limits (including installed cargo extensions) for every quantity, not merely the All shortcut. The original price factors and trade offer probabilities are unchanged. `test_live_encounter` exercises full holds and oversized quantity requests in both directions.
- Retain immediate lossless quote updates when the police record crosses the criminal boundary, including Wild delivery and arrest. Stale discounts after clearing a record are not a desirable additional punishment; no fresh market random draw or stock change is implied. Erase Record remains effective immediately; see OB-06 and the existing quote-transition tests.
- Palm Encounter.c changes POSTMARIEPOLICEENCOUNTER into POLICEATTACK before the first attack/flee round. Normal retreat, escape, attack and kill penalties are therefore intentional. The independent review's proposed permanent fearless patrol and removal of its kill penalty would introduce new divergences. Restore ordinary hostile menus/counting separately (#230).
- Palm Math.c's Rand() returns UInt16: its expression adds the system-seed high word to the day-seed low word, but the return truncates the former. Do not treat the effective day-only newspaper stream as a port error or add a seed-identity requirement.
- Preserve the existing native GBC presentation decisions: full paginated newspapers rather than Palm's clipped headlines and four-event cap; useful additional quest-log information; concise adapted text; cancelable event previews with effects applied only on acceptance; one-unit Marie loot controls; retained Lightning Shield charge between purchase and first departure; reactor-first ship-purchase refusal. These are not new economic mechanics. Improve wording and visible simultaneous warnings through the existing visual issues, without forcing a sequence of modal dialogs.
- Keep shared rankings non-destructive and retain the per-profile history for post-v1 NG+ (#79/#159). Do not introduce a global clear-rankings command or make full legacy browsing a v1 gate. Result feedback can be improved in #190. The slot preview deliberately performs fast CRC/record-header checks; the full semantic validation and backup recovery occur on Continue. Do not decode every complete career merely to display its title summary, or add new SRAM flags for this edge case.

Verified actionable gameplay regressions tracked separately: #227 (rounded travel distance and timed quest range), #228 (starting port/lottery), #229 (meltdown valuation), #230 (provoked customs transition). The issues and their regression evidence, not this documentation-only disposition, determine completion.

## Boarding, insurance and long careers

- Palm `Encounter.c:589–635` clears the Scarab bonus before the pod insurance payout. `ShipPrice.c:81` then computes damage from the smaller hull limit. Value the original hull first, as for premiums and trade-in. At 150/150 hull the old subtraction treated the 50 extra points as negative damage on the host. On GBC the unsigned difference wrapped and the payout vanished. In the insured Gnat test, 1,000 starting credits plus 9,000 insurance less the 500-credit Flea leaves 9,500 after a cold boot. The old ROM left 500. The replacement Flea still loses the upgrade. `test_scarab` checks intact and damaged reactor losses, combat destruction and the saved replacement. `emulator_campaign_test.py` verifies the payout on the ROM.
- The GBC boarding menu used the player's cargo cursor to check if the other ship had anything to take. That could make an item impossible to select for disposal. `test_live_encounter` and `emulator_market_map_test.py` cover a mixed hold with spare room, cancellation, plunder and a cold boot.
- Ordinary travel now caps career days at 65,535 like imprisonment and rescue. Wrapping to zero could incorrectly restore the early moon score bonus. The saved field stays 16-bit. `test_game` checks the last two day values and an experiment that expires on that voyage.

## Encounter confirmations and last-warp warning (#440–442)

The handheld menu used one press to commit surrender or trade equipment.
It also advertised two skill points at skill 9 despite the cap of 10.
The controller now confirms these actions and quotes the capped gain.
The departure screen flags the same final ordinary warp that the quest
log counts as zero safe warps remaining. A singularity jump takes no time.
The underlying surrender, training, and reactor outcomes are unchanged.

Host tests cover the confirmation policy, both Wild outcomes, capped
training for every captain and difficulty, and the reactor threshold.
The encounter and campaign emulator scripts check cancellation and
the actual displayed costs and warnings.
