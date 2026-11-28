# Development status — November 28, 2026

Current implementation now includes the feature set added in **PR #3**: https://github.com/jjoshua2/starport-trader-gbc/pull/3. This is a developmental alpha, not the finished game.

## Working and verified in CI
- Original 120 named systems, procedural galactic coordinates, six directional wormholes, system government/technology/resource conditions and market stocks.
- Original 10 commodities and 17 governments with precisely two approved display renames, plus original **15 ship types**, **4 weapons**, **3 shields** and **6 gadgets**. GitHub Actions checks each numerical table against the Palm source.
- Initial Gnat with original pulse laser, 1,000 credits, variable ship cargo holds/tank capacities/fuel costs, original initial ship type statistics and price spread adjusted by assumed commander trader skill.
- Controller-operated spaceport, market/quantity dialog, route/warp, **shipyard with original ship prices/trade-ins**, refueling, hull repairs and equipment purchase/sale with technology and slot checks.
- Redundant CRC-protected battery-backed 8 KB MBC5 SRAM, autosave, continue. Save format advanced to **v2** due changed ship state; older alpha saves are not migrated.
- GCC and Clang tests for original numeric table parity, markets, 24 seeded 120-world galaxy generation, travel/fuel, 10 purchasable ship tiers, equipment limits, repair, cargo/credit economy, and v2 SRAM validation.
- GBDK-2020 v4.6.0 ROM compilation and cartridge header validation, PyBoy emulator smoke tests for starting a galaxy, purchasing cargo, browsing shipyard and equipment, and restarting/loading a saved state.

## Known gaps before v1 release
- **No pirate/police/trader combat or encounters yet.**
- The original quests, special missions/characters, encounter tables, commander setup, mercenary skills, realistic trader skill progression, ship/equipment transfer exceptions, loans/bank/insurance, high scores, endings and news remain incomplete.
- Galaxy RNG uses a seeded xorshift rather than Palm SysRandom, so exact seed-by-seed behavior is not claimed.
- Hybrid visual style now has native palettes, console text and original 2bpp star-chart background tiles for all 120 worlds. Full illustrated 160×144 ship/planet/encounter sprites remain outstanding.
- Physical ModRetro Chromatic cartridge testing has not been performed.

The active tracking issue #1 stays open. A green CI build demonstrates the tested alpha, **not** full original game parity.


## Commander skill work (in progress)
Original 20-point Pilot/Fighter/Trader/Engineer allocation, five difficulty settings, original AdaptDifficulty skill values, and SRAM v3. Current alpha default is 5 in each skill, with an optional customize screen. These are foundational for the next combat integration.

## Navigator visual milestone — PR #5

GitHub PR #5 adds an original four-symbol 8×8 2bpp Game Boy Color tile set for distant planets, fuel-reachable planets, the player's current planet and the selected destination, projected from original galaxy coordinates onto a 160×144 screen. Reachability uses actual remaining fuel, not full-tank range. GCC/Clang host projection tests and a PyBoy ROM test verify the star-chart region renders and changes when choosing another destination. This is a first game-native graphic, not completed Hybrid artwork.
