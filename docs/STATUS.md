# Starport Trader development status — November 28, 2026

**Current scope.** Playable Game Boy Color alpha targeting ModRetro Chromatic. The release checklist tracks the remaining campaign and hardware work.

## Verified and implemented
- 120 named procedurally generated worlds, original-style prices/stocks, five difficulty levels, four allocated commander skills, six one-way wormholes and fuel-limited travel.
- 10 commodities (two approved player-facing renames), 17 governments, original 15 ships (10 purchasable), weapons/shields/gadgets, shipyard repairs, upgrades and trade-in pricing.
- Native GBC 2bpp chart with route instruments, Classic markets with commodity icons, shipyard gauges and hull portraits, animated title and planetary approach, and encounter sprites. Original dock and encounter music plays through the GBC APU. Controller help includes reduced motion and a music toggle.
- Source-derived encounter probabilities, combat formulas and orbital price adjustments. A contact's offer direction and price rolls are stable across reloads. Playable contact actions include inspections, bribes, cargo surrender, orbital trade, salvage and boarding.
- The Bank sells escape pods and hull coverage. A pod can keep a career alive after ship loss. Warps charge operating costs and loan interest. Specialty equipment can transfer to a compatible hull. Crew contracts imported from the expanded preview remain active and dismissible.
- Retirement and ship loss have playable results and top-three rankings. Completed settlement charter results from the expanded preview remain readable. Replacing a saved career preserves rankings and requires confirmation.
- Two redundant CRC-16 SRAM slots in 8 KiB of MBC5 battery-backed RAM. **Save format v14** adds passenger and invasion state alongside paid newspaper and campaign state to the v7 crew, hull coverage, fees ledger, game state and rankings. Existing v5–v11 data migrate on the next write.
- Defect fixes cover police-record recovery, shield recharge, matching truncated map and warp distances, a starting-port fallback, equipment modifiers and purchase constraints, over-capacity fuel recovery, unarmed attacks, raided encounter selection, finished-save navigation and checkout for goods without a local quote.
- GCC and Clang tests cover economy and ship tables, galaxy generation, encounters, service compatibility, recovery, boarding and scoring. The stress test replays 120 seeded careers and corrupts game, ranking and service records to check rollback.
- GBDK-2020 v4.6.0 uses a 16-bank ROM with dedicated banks for UI, game/shipyard, SRAM codec and cinematic assets. CI checks bank sizes and overlaps, the GBC header and 8 KiB cartridge SRAM configuration.
- PyBoy exercises controller setup, markets, warps, combat, rescue, imported crew, active endings, SRAM restart, sound and reduced motion. A full replay earns at least 500,000 credits from a fresh 1,000-credit career before retiring and checks its ranking after restart.

## Campaign implementation (v8)
- Original moon offers (four placements, 400,000-credit net-worth gate, 500,000-credit purchase), Utopia victory and ranking, three paid skill increases, three police-record erasures, three sealed-cargo offers, Japori antidote delivery (10 bays and two skill increases), and the alien artifact delivery (20,000 credits).
- Port Report opens local special events and the quest log. Events retain their original availability restrictions and costs. Sparse event locations and quest flags are checksummed in v8 SRAM, with migration from v5-v7 without moving existing worlds or changing the market RNG stream.
- Port Report SELECT opens the paid newspaper. It uses the original difficulty-based fee, local and nearby disruption stories, moon advertisements, and separate deterministic headline RNG. Buying an issue persists through restart; a successful voyage starts a new edition.
- Ambassador Jarek needs a free berth and grants a permanent +1 trader skill on delivery at Devidia. The timed Gemulon warning starts at a world at least 70 parsecs away; successful arrival earns a fuel compactor, while failure changes Gemulon to anarchy and pre-agricultural technology.
- Police-record changes from encounters and record erasure refresh current market quotes at the criminal threshold using the original 10% deduction and a lossless inverse with two saved bytes, without rerolling stock or prices. Earlier criminal saves retain their cached quotes and recover the lower compatible undiscounted price.
- Named mercenaries: 29 original names, one candidate per home world, original 1–10 skill distribution, highest crew skill by role, and three credits per total skill point each voyage. Port Report LEFT opens personnel roster, hiring, and confirmed dismissal; old role contracts remain compatible. Zeethibal is unlocked at Kravat after Jonathan Wild's transport. Wild requires criminal status, a spare berth and a beam-or-better laser, increases police danger around Kravat, and can be lost to arrest, surrender or rescue. The port applies the original special-passenger bribe and imprisonment formulas within the current ordinary patrol implementation.
- Merchant Prince tribble offer and three buyers, food consumption, crystal-to-fur conversion, reproduction and quarter-price hull trade-in. Morgan's unstable reactor reserves shrinking cargo space, increases incoming combat damage, prevents ship sales, melts down at the deadline (escape pod support), and earns Morgan's laser at Nix. Patrols confiscate illegal reactors through the existing arrest bridge and demand the original enhanced bribe. Both quest states persist in the v13 trailer. Full rare encounters, blackmail and exact Palm law/AI parity remain open.
- Mantis ships intercept artifact carriers and replace ordinary encounters at conquered Gemulon. Mantis combat and artifact surrender are supported, with no pirate bounty and no ordinary cargo salvage.
- Remaining scripted quest news, canned government headlines, rare quest encounters, and exact Palm seed parity are not yet implemented. This is not a full campaign.

## Still missing for full v1
The rest of the Palm campaign, scripted news and special encounters, and seed parity remain open. The alpha uses seeded xorshift32. Physical ModRetro Chromatic flash-cartridge testing is pending. [Hardware verification checklist](CHROMATIC_TEST.md).

Full-game completion remains tracked by issue #1.

- Japori's pickup location is retained during the active mission so the antidote may be collected again after escape-pod rescue, without repeating completed skill rewards. Older active saves that consumed the original offer receive an unused replacement upon rescue. See [original bug audit](ORIGINAL_BUG_FIXES.md).

- Port cargo dumping (including unquoted goods) charges the original difficulty-based fee and reserves voyage service costs. Wreck encounters allow confirmed jettison before salvage, including a full hold, with the original littering detection and police-record consequences. Boarding-specific disposal and scripted littering news remain pending.
