# Starport Trader development status — November 28, 2026

**Current scope.** Playable Game Boy Color alpha targeting ModRetro Chromatic. The release checklist tracks the remaining campaign and hardware work.

## Verified and implemented
- 120 named procedurally generated worlds, original-style prices/stocks, five difficulty levels, four allocated commander skills, six one-way wormholes and fuel-limited travel.
- 10 commodities (two approved player-facing renames), 17 governments, original 15 ships (10 purchasable), weapons/shields/gadgets, shipyard repairs, upgrades and trade-in pricing.
- Native GBC 2bpp chart, Classic markets, shipyard gauges, animated title and planetary approach, encounter ship sprites and sound cues. Controller help includes reduced motion, and the local Port Report shows current laws and market conditions.
- Source-derived encounter probabilities and combat formulas. Playable Starport Trader contact actions include inspections, bribes, cargo surrender, orbital trade, salvage and boarding.
- Crew contracts use spare berths, raise skills and charge wages. The Bank sells escape pods and hull coverage. An escape pod can keep a career alive after ship loss. Warps charge operating costs and loan interest. Existing specialty equipment can transfer to a compatible hull during a trade-in.
- Retirement, ship loss and the settlement charter have playable results and top-three rankings. The charter uses the third existing score mode. Replacing a saved career preserves rankings and requires confirmation.
- Two redundant CRC-16 SRAM slots in 8 KiB of MBC5 battery-backed RAM. **Save format v7** preserves crew, hull coverage and the fees ledger alongside game state and rankings. Existing v5 and v6 data migrate on the next write.
- GCC and Clang tests cover economy and ship tables, galaxy generation, encounters, crew, recovery, boarding and all three endings. The stress test replays 120 seeded careers and corrupts game, ranking and service records to check rollback.
- GBDK-2020 v4.6.0 uses a 16-bank ROM with dedicated banks for UI, game/shipyard, SRAM codec and cinematic assets. CI checks bank sizes and overlaps, the GBC header and 8 KiB cartridge SRAM configuration.
- PyBoy exercises controller setup, markets, warps, combat, rescue, crew, all three ending screens, SRAM restart, sound and reduced motion. The charter controller test starts from a funded fixture. A separate host run earns the full fee from the standard starting credits.

## Still missing for full v1
The Palm campaign, scripted missions and news, source-exact opponent behavior, and seed parity remain open. The alpha uses seeded xorshift32. Physical ModRetro Chromatic flash-cartridge testing is pending. [Hardware verification checklist](CHROMATIC_TEST.md).

Full-game completion remains tracked by issue #1.
