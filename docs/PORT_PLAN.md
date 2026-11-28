# Engineering plan — faithful mechanics, modern interface

**Product requirements:** `GAME_DESIGN.md` is authoritative. The Palm game was fun as-is; don't accidentally rebalance it. This is a visually modernized port with *only two commodity name changes* and targeted child-friendly wording.

## Reference code

- https://github.com/videogamepreservation/spacetrader (Pieter Spronck's original 1.2.2 source, GPL)
- `Src/Global.c` original good table / system names / ship values
- `Src/Traveler.c` `StandardPrice`, `InitializeTradeitems`, `DeterminePrices`, `StartNewGame`, `DoWarp`, `Travel`, `Arrival`
- `Src/Math.c` original RNG, distance
- `Src/Cargo.c` `BuyCargo`, `SellCargo`, related market transactions
- `Src/Encounter.c` combat, fleeing, negotiating, patrols
- `Src/Global.c`, `Src/spacetrader.h`, `Src/DataTypes.h` original constants/data
- `Src/Merchant.c` Palm saves (replace persistence, preserve user-observable semantics)
- Palm form/resource files also contain text, art and actions: audit before claiming content is age-appropriate.

## Mechanics equivalence checklist

- Keep 10 trade goods and indices; `Furs` stays, `Firearms` displays as `Blasters`, `Narcotics` as `Alien Crystals`.
- Market uses original 1.2.2 base price, tech increase, resource adjustments, politics, supply, demand, event modifiers, ship cargo constraints, legality and RNG.
- Keep original 120 systems, named planets, government/politics rules, distances, wormholes, ship fuel and travel rules.
- Keep encounter probabilities, enemy generation, weapons, shields, crew skills, damage, choices and results; adapt text/graphics only.
- Keep original five difficulty settings, quests, special events, banking, finances, score and endings except explicit prohibited content.
- Keep existing newspaper system; **no new market news predictions or guaranteed profitable route markers**.
- Use deterministic seed fixtures and transaction tests from reference implementation, plus a full game-state serialization round-trip test.

## GBC implementation

1. **Preserve** original source and binaries unchanged in `original/` and record commit hashes.
2. **Decouple** Palm APIs from C engine into platform-neutral interfaces with explicit integer types and RNG behavior. On SDCC, 16-bit `int` and 32-bit `long` differ from some host expectations. Verify overflow and integer rounding against original.
3. **Build UI** for native 160x144 using tile maps, sprites and palettes. D-pad navigation/quantities; A confirm; B cancel/back; START menu; SELECT context/tab. Make new art.
4. **Saves** using supported MBC + battery-backed SRAM cartridge; versioned, checksummed and power-cycle tested on emulator and real Chromatic/flash cartridge; don't claim tested without verification.
5. **Regression** golden reference of original seeds, prices, transactions, encounters, score; characterize known intentional differences in an `ADAPTATION_DIFF.md`.
6. **Preserve balance** until functional parity achieved. Avoid the temptation to add features, routes, difficulty modes, profit indicators, or alternative economies in MVP.

## Handoff prompt

> Implement a faithful-mechanics, colorful GBC port of Pieter Spronck's GPL Space Trader 1.2.2 for ModRetro Chromatic. Read `GAME_DESIGN.md`; preserve the original game rules and economy, original five difficulty levels, 120 planets, quests, pirates, legal restrictions, news information and RNG. Redesign only the display and controller UI for GBC. Keep **Furs**; display `Firearms` as **Blasters** and `Narcotics` as **Alien Crystals** without altering numeric gameplay or contraband rules. Audit all texts/resources and replace any slavery/trafficking, prostitution/sexual content, and realistic drug references without gratuitous game changes. No new profit-prediction or guaranteed arbitrage tips. Extract original C rather than building a simplified replacement. Write regression tests against original seed data and document every intentional divergence. Use GBDK-2020, test ROM in an emulator, then verify MBC/SRAM saving on actual target hardware. Original-derived code stays GPL with author credits; produce fresh pixel art rather than reusing separately copyrighted Palm pictures. The bundled demo is not full engine fidelity; replace it during implementation.