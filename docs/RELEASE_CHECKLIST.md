# Full game release gate

- [x] Original Space Trader 1.2.2 source/attribution identified
- [x] Original 10 goods and 17 governments retained, with two display name changes
- [x] Extracted market arithmetic and 7,840-case regression checks
- [x] GCC, Clang, source-data comparison and GBDK preview build CI
- [ ] Full original 120-system galaxy, encounter-based travel, fuel, wormholes (basic galaxy/fuel/wormhole navigation now works; full parity pending)
- [x] Original 15 ship and 13 weapon/shield/gadget numeric records checked against Palm source
- [x] Alpha shipyard: 10 purchasable ships, original fuel price and capacity, cargo/equipment slots, repairs, trade-ins, gear shop
- [x] Basic original loan/repayment/debt-interest game flow and Bank screen, host and emulator tested
- [x] Per-warp premiums, escape-pod rescue, specialty gear transfer and compatibility with crew contracts from the expanded preview
- [ ] Full parity with original cargo, passenger, mercenary and rare-item story rules
- [x] Alpha live pirate/police/trader contact and attack/flee/pass with deterministic host tests and emulator battle round
- [x] Controller patrol inspections and bribes, cargo surrender, orbital trade, eligible wreck salvage and boarding
- [ ] Complete original pirates, police, trader inspections, surrender, plunder, boarding and special encounters
- [x] Retirement and defeat, readback of preview charter results, top-three rankings, and save replacement confirmation
- [ ] All missions, news, special events, scoring and endings
- [x] Native GBC 2bpp star-chart tiles for 120 planets and fuel-range selector, tested in emulator
- [x] Native title and warp animations, encounter sprites, shipyard gauges, sound cues with mute, reduced motion and controller help
- [x] Classic market icons and inventory columns, Navigator route instruments, 10 native hull portraits and original GBC soundtrack
- [ ] Artwork and UI for remaining campaign screens
- [x] Dual-slot CRC SRAM, current game and rankings persistence, stress tests across 120 careers and corruption rollback
- [ ] Final release schema (including permanent profile/NG+ reserve and schema freeze) and real cartridge power-cycle check
- [x] Emulator boot, trade, warp, live combat and rescue, mid-battle resume, preview save compatibility, and full career replay through retirement
- [ ] End-to-end full-game emulator tests and real Chromatic verification
- [ ] GPL credits and first baseline release tag

The alpha supports only the current save schema, intentionally rejects all earlier preview saves, and does not promise compatibility before the full v1 release. Ordinary named mercenary recruitment, wages, skills, dismissal and berth constraints are implemented; Jonathan Wild's mission and Zeethibal recruitment are implemented; other special patrol behavior still needs parity. Jarek's transport, trader reward, and Gemulon's timed warning, invasion failure and fuel compactor are implemented; Mantis encounters are implemented. The paid port newspaper includes regional disruption reports and original moon-offer advertisements. Starting-port lottery, moon purchase/claim, skill training, sealed cargo, record erasure, Japori medicine and artifact delivery are implemented; full campaign parity and hardware verification remain open. CI checks bank-0 usage and linker overlap. [ModRetro Chromatic cartridge checklist](CHROMATIC_TEST.md).
