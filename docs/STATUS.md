# Starport Trader development status — November 28, 2026

**Current scope:** functioning Game Boy Color / ModRetro Chromatic *alpha*, not a complete Space Trader 1.2.2 port.

## Verified and implemented
- 120 named procedurally generated worlds, original-style prices/stocks, five difficulty levels, four allocated commander skills, six one-way wormholes and fuel-limited travel.
- 10 commodities (two approved player-facing renames), 17 governments, original 15 ships (10 purchasable), weapons/shields/gadgets, shipyard repairs, upgrades and trade-in pricing.
- Native Game Boy Color 2bpp star chart, controller-first trading/shipyard/galaxy UI, basic Classic/Navigator/Cinematic palette differentiation.
- Source-derived pirate, police and trader encounter probabilities, generated opponent ships, weapon power, hit/shield/hull damage, flee and pirate bounty calculations. Controller combat screen supports Attack, Flee and Pass. It is not yet the complete Palm encounter simulation.
- Two redundant CRC-16 SRAM save slots in one 8 KiB MBC5 battery-backed RAM bank, autosave and Continue. **Save format v5** supports active encounters, ship state and current bank debt. Older v1–v4 alpha saves are deliberately incompatible.
- GCC and Clang unit tests covering original economic tables, 24 full galaxy seeds, ship/equipment, commander creation, regular encounters, combat rounds, SRAM recovery and mid-battle saves.
- Original bank loan ceiling, borrowing, repayment and 10% per-warp debt interest wired into a controller Spaceport BANK screen. Over-100,000 debt blocks travel, no-cash interest adds to debt. Insurance and mercenary charges require features not yet present.
- GBDK-2020 v4.6.0 eight-bank ROM build. The nonbanked ROM uses ~14.3 KiB of 16 KiB and is checked using romusage `-R`; linker overlap warnings fail CI. UI bank 5; game/shipyard bank 6; SRAM codec bank 7; map and encounter logic in other banks.
- PyBoy emulator test: actual ROM title, commander setup, galaxy generation, market purchase, shipyard, star map, *successful* warp to a different system, live combat round, battery-SRAM power-cycle into hub and into an unfinished battle.

Bank UI and v5 save CI: https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46185369163

## Still missing for full v1
Original special encounters and missions, police inspections, surrender, plunder, boarding, mercenary/crew details, quest opponents, complete insurance/crew finances and other banking UI, original news and full endings/score presentation, first-rate graphical planet/ship sprites and audio. The original game uses Palm SysRandom while this build uses seeded xorshift32; seed-exact layouts and some economic/encounter details are not parity-certified. Physical ModRetro Chromatic flash-cartridge tests have not been performed.

Full-game completion remains tracked by issue #1. A passing CI is a quality gate for the *alpha*, not proof of feature completeness or hardware certification.
