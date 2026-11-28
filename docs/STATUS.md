# Starport Trader development status — November 28, 2026

**Current scope.** Playable Game Boy Color alpha targeting ModRetro Chromatic. The release checklist tracks the remaining campaign and hardware work.

## Verified and implemented
- 120 named procedurally generated worlds, original-style prices/stocks, five difficulty levels, four allocated commander skills, six one-way wormholes and fuel-limited travel.
- 10 commodities (two approved player-facing renames), 17 governments, original 15 ships (10 purchasable), weapons/shields/gadgets, shipyard repairs, upgrades and trade-in pricing.
- Native GBC 2bpp star chart, Classic market menus, shipyard gauges, animated title and planetary approach, and encounter ship sprites. Original GBC sound cues with title-screen mute.
- Source-derived encounter probabilities and combat formulas. Starport Trader interactions include patrol inspection and bribery, pirate cargo surrender, orbital buying and selling, and limited wreck salvage.
- Retirement and ship loss calculate a final score and record eligible results in the top-three rankings. Replacing a saved career requires confirmation and keeps rankings.
- Two redundant CRC-16 SRAM save slots in one 8 KiB MBC5 battery-backed RAM bank. **Save format v6** preserves active encounters, ship state, bank debt, final career state and rankings. Version 5 saves can be loaded and migrate on the next write.
- GCC and Clang unit tests covering original economic tables, 24 full galaxy seeds, ship/equipment, commander creation, regular encounters, combat rounds, SRAM recovery and mid-battle saves.
- Original bank loan ceiling, borrowing, repayment and 10% per-warp debt interest wired into a controller Spaceport BANK screen. Over-100,000 debt blocks travel, no-cash interest adds to debt. Insurance and mercenary charges require features not yet present.
- GBDK-2020 v4.6.0 uses a 16-bank ROM with dedicated banks for UI, game/shipyard, SRAM codec and cinematic assets. CI checks bank sizes and overlaps, the GBC header and 8 KiB cartridge SRAM configuration.
- PyBoy exercises controller setup, galaxy generation, market and bank transactions, shipyard, map, warp, combat, cartridge restart, career results, rankings and sound mute.

## Still missing for full v1
Special encounters, campaign missions, boarding, crew, insurance, the third ending and release hardware verification remain open. The alpha uses seeded xorshift32, so Palm SysRandom seed parity is pending. The v6 migration test uses SRAM written by the previous GBC ROM in PyBoy. Physical ModRetro Chromatic flash-cartridge testing is pending.

Full-game completion remains tracked by issue #1.
