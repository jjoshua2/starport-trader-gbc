# Full game release gate

- [x] Original Space Trader 1.2.2 source/attribution identified
- [x] Original 10 goods and 17 governments retained, with two display name changes
- [x] Extracted market arithmetic and 7,840-case regression checks
- [x] GCC, Clang, source-data comparison and GBDK preview build CI
- [ ] Full original 120-system galaxy, encounter-based travel, fuel, wormholes (basic galaxy/fuel/wormhole navigation now works; full parity pending)
- [x] Original 15 ship and 13 weapon/shield/gadget numeric records checked against Palm source
- [x] Alpha shipyard: 10 purchasable ships, original fuel price and capacity, cargo/equipment slots, repairs, trade-ins, gear shop
- [x] Basic original loan/repayment/debt-interest game flow and Bank screen, host and emulator tested
- [ ] Full cargo/equipment/crew/rare transfers, escape-pod insurance and mercenary finance systems
- [x] Alpha live pirate/police/trader contact and attack/flee/pass with deterministic host tests and emulator battle round
- [ ] Complete original pirates, police, trader inspections, surrender, plunder, boarding and special encounters
- [ ] All missions, news, special events, scoring and endings
- [x] Native GBC 2bpp star-chart tiles for 120 planets and fuel-range selector, tested in emulator
- [ ] Finished Hybrid art/screens, including ship sprites, planets, encounters and remaining UI
- [x] Basic versioned dual-slot CRC SRAM saves; tested emulator Continue after restart (alpha-specific game state)
- [ ] Final complete game save schema, corruption recovery and real cartridge power-cycle check
- [x] Headless emulator: boot, trade, native chart, actual warp, combat round, SRAM resume of hub and unfinished fight (alpha only)
- [ ] End-to-end full-game emulator tests and real Chromatic verification
- [ ] GPL credits and first baseline release tag

Current ROM is incomplete. The alpha's SRAM format is now v5, and v1–v4 saves are not compatible. Bank-0 ROM usage and linker overlap are checked by CI.
