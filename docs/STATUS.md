# Development status — November 28, 2026

**Draft PR:** https://github.com/jjoshua2/starport-trader-gbc/pull/2

**Platform:** GBDK-2020 v4.6.0, Game Boy Color / ModRetro Chromatic target.

## Implemented in current alpha
- Original 120 star-system names; procedure-based galaxy placement, six directional wormholes and system government/tech/resources.
- Original 10 commodity types with the 2 authorized display renames and original numeric market values; stock generation and shifting planet statuses.
- Gnat starting ship, 1,000 credits, basic trading and quantity dialog, fuel refills, galaxy travel and wormhole tax.
- D-pad/A/B/START controller-first console screens for hub, market, quantity, map, warp and ship/fuel.
- Two CRC-protected, versioned 8 KB MBC5 battery-backed cartridge SRAM save slots; autosave, title-screen Continue, fallback to previous intact slot after torn/corrupted write.
- Initial palette differentiation: Classic markets, Navigator map/ship, Cinematic title/travel (NOT finished native Hybrid tiles/sprites).
- CI: GCC/Clang market, galaxy (24 seeded full maps), cargo/travel and SRAM unit tests; source numeric comparison; GBDK ROM compilation and header checks; headless PyBoy ROM boot, menu navigation, purchase and SRAM-restart test.

## Important compatibility limits
- Procedural RNG deliberately uses xorshift32 in place of Palm SysRandom; seed-for-seed parity with Palm is **not** established.
- Original quest/event placement, encounter rolls, combat, ships/gear, crew/skills, financial features, high scores, endings and special news are **not implemented**.
- Full GBC pixel art and real hardware testing are **not implemented/verified**.
- The original market calculation is mostly preserved; buy/sell skill modifiers, original news, and encounters require porting.
- SRAM format is alpha-only; version must be bumped and migration considered when the game state structure changes.
- Passing CI confirms specified cases, not complete full-game parity.

Keep #1 open until the release checklist is satisfied.
