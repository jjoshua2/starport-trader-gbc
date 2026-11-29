# Starport Trader development status — November 28, 2026

**Current scope.** Playable Game Boy Color alpha targeting ModRetro Chromatic. The release checklist tracks the remaining campaign and hardware work.

The [`preview/campaign` branch](https://github.com/jjoshua2/starport-trader-gbc/tree/preview/campaign) also has six original contracts, a paginated contract board and chart destination plotting, named crew, two special-contact scenes, local news, a return beacon, and a playable habitat ending. SRAM v9 loads v5–v8 careers and keeps flight preferences across cold boots. See the [campaign preview guide](CAMPAIGN_PREVIEW.md). The baseline below describes `main`.

## Verified and implemented
- 120 named procedurally generated worlds, original-style prices/stocks, five difficulty levels, four allocated commander skills, six one-way wormholes and fuel-limited travel.
- 10 commodities (two approved player-facing renames), 17 governments, original 15 ships (10 purchasable), weapons/shields/gadgets, shipyard repairs, upgrades and trade-in pricing.
- Native GBC 2bpp chart with route instruments, Classic markets with commodity icons, shipyard gauges and hull portraits, animated title and planetary approach, and encounter sprites. Original dock and encounter music plays through the GBC APU. Controller help includes reduced motion and a music toggle.
- Source-derived encounter probabilities, combat formulas and orbital price adjustments. A contact's offer direction and price rolls are stable across reloads. Playable contact actions include inspections, bribes, cargo surrender, orbital trade, salvage and boarding.
- The Bank sells escape pods and hull coverage. A pod can keep a career alive after ship loss. Warps charge operating costs and loan interest. Specialty equipment can transfer to a compatible hull. Crew contracts imported from the expanded preview remain active and dismissible.
- Retirement and ship loss have playable results and top-three rankings. Completed settlement charter results from the expanded preview remain readable. Replacing a saved career preserves rankings and requires confirmation.
- Two redundant CRC-16 SRAM slots in 8 KiB of MBC5 battery-backed RAM. **Save format v7** preserves crew, hull coverage and the fees ledger alongside game state and rankings. Existing v5 and v6 data migrate on the next write.
- Defect fixes cover police-record recovery, shield recharge, matching truncated map and warp distances, a starting-port fallback, equipment modifiers and purchase constraints, over-capacity fuel recovery, unarmed attacks, raided encounter selection, finished-save navigation and checkout for goods without a local quote.
- GCC and Clang tests cover economy and ship tables, galaxy generation, encounters, service compatibility, recovery, boarding and scoring. The stress test replays 120 seeded careers and corrupts game, ranking and service records to check rollback.
- GBDK-2020 v4.6.0 uses a 16-bank ROM with dedicated banks for UI, game/shipyard, SRAM codec and cinematic assets. CI checks bank sizes and overlaps, the GBC header and 8 KiB cartridge SRAM configuration.
- PyBoy exercises controller setup, markets, warps, combat, rescue, imported crew, active endings, SRAM restart, sound and reduced motion. A full replay earns at least 500,000 credits from a fresh 1,000-credit career before retiring and checks its ranking after restart.

## Still missing for full v1
The Palm campaign, original mercenary recruitment and victory conditions, scripted news and special encounters, and seed parity remain open. The alpha uses seeded xorshift32. Physical ModRetro Chromatic flash-cartridge testing is pending. [Hardware verification checklist](CHROMATIC_TEST.md).

Full-game completion remains tracked by issue #1.
