# V1 release acceptance

This checklist reflects the verified merged baseline through #77. Use issue #1 for the current head and any further PRs. The game is a faithful corrected edition, not a Palm emulator or a bit-identical RNG clone.

## Software evidence
- [x] Original GPL source/attribution and two approved commodity display renames.
- [x] Original 120-system galaxy, 17 governments, 10 commodities, six directional wormholes and five difficulty levels.
- [x] Source market/ship/equipment data comparison; host arithmetic, travel, bank, stock, cargo and crew regression tests.
- [x] Original quest chains and rare contacts: moon/Utopia, skill and police-record events, sealed cargo, Japori medicine, artifact, Jarek, Gemulon, Wild/Zeethibal, tribbles, reactor, Monster, Dragonfly, Scarab, experiment, Marie Celeste, captains and tonics; original secret Og reward.
- [x] Scripted/local newspaper history, government-specific headlines and mastheads, current-edition persistence and original average-price estimates.
- [x] Patrol, trader and pirate selection, inspections, combat, retreat/surrender, boarding/plunder, bribes, salvage and jettison, confirmations; opponent roster and worth scaling; rescue and arrival repair restoration.
- [x] GBC-native Hybrid presentation, original-to-this-port assets, controller navigation, sound/music, reduced motion and ship/quest encounter art.
- [x] GCC, Clang, GBDK compile, bank-overlap and cartridge-header validation, headless PyBoy.
- [x] Controller-only fresh-career retirement, defeat and moon victory, and cold-boot result/ranking restoration (#73).
- [x] CRC dual-slot SRAM, current-format save/reload, corrupt-slot recovery and permanent profile/NG+ reserves (no NG+ enabled).
- [ ] Complete visual-polish issues #184–#192 with actual-ROM native and nearest-neighbor atlas evidence; review readable hierarchy, palette/art consistency, animation and physical Chromatic contrast against [ART_DIRECTION.md](ART_DIRECTION.md).
- [ ] Verify final pending UI/preferences and original-rule audit changes together; run complete suite on the actual candidate commit.
- [ ] Final source and asset attribution review; publish matching source and ROM with SHA-256.
- [ ] Physical Chromatic flash-cartridge verification, including mid-flight and completed-career power cycles: [CHROMATIC_TEST.md](CHROMATIC_TEST.md).
- [ ] Freeze first released save ABI and tag v1.0.0 only after acceptance.

Pre-v1 saves remain deliberately disposable: no migration branches, one current format, four independent career banks with two redundant CRC copies each. Historical preview versions are incompatible. The final compatibility baseline starts at actual v1. Exact Palm random-number sequences are not a release gate. Document deliberate behavior corrections in [ORIGINAL_BUG_FIXES.md](ORIGINAL_BUG_FIXES.md); keep original constants and defer post-v1 content.

A green emulator build is software evidence, not a physical cartridge pass. Never mark that item complete without a recorded tester, hardware, ROM commit and checksum.

- [ ] Four independent careers on 32 KiB MBC5 SRAM: controller selection, isolation, shared rankings, per-slot legacy, reboot, replacement and corruption rollback verified in CI and on physical cartridge.
