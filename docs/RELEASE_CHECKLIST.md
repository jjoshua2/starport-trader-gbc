# V1 release acceptance

The latest fully verified merged software baseline before this checklist update is `4b88b3aae19c22c32bf45fe82e6e55eb56829788` (identical Git tree to the tested #277 merge `2c44e6592dcdae02b7378a6ab4d03f5c24c8b1d3`). [43-job aggregate acceptance](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46715319628), [tested ROM/source](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46715319628/artifacts/15522954773), [231-capture atlas](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46715319628/artifacts/15522984876), [software-only record](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46715319628/artifacts/15524018916). See issue #1 for live integration status and the chosen exact playtest candidate. This is a faithful corrected edition, not a Palm emulator or bit-identical RNG clone. Later changes require exact combined acceptance again.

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
- [x] Four independent 8 KiB career banks on 32 KiB MBC5 SRAM; two CRC records per career, schema 17, semantic rollback, interrupted writes, power-cycle, rankings and permanent profile/NG+ reserves (no NG+ enabled). Physical readback remains unchecked.
- [x] Sub-two-second startup across measured seeds; #277: 32/32 starts below 2 s, mean 1.505 s, max 1.607 s; resume 12f (200.9 ms), save 10f (167.4 ms). Normal gameplay is normal speed. 10,000-career stress evidence and directed generation audits are recorded in #126/#138.
- [ ] Complete visual-polish issues #184–#192 with actual-ROM native and nearest-neighbor atlas evidence; review readable hierarchy, palette/art consistency, animation and physical Chromatic contrast against [ART_DIRECTION.md](ART_DIRECTION.md).
- [x] Six-part isolated Flight Academy practice and all low-friction convenience improvements (#197, #183, #158); controller tests verify exact live career and four-bank isolation.
- [x] Contextual guidance (#157 closed, #203): rescue, insurance, debt and controlled cargo; separate art review remains #191.
- [ ] Final source/quest exception audit. No speculative NG+ content in v1.
- [ ] Run the [V1 software acceptance workflow](../.github/workflows/release-acceptance.yml) on the chosen exact final revision (Actions → V1 software acceptance → Run workflow). It invokes all eight standard and extended checks at one SHA, validates the full expected career matrices and exact ROM/source bundle, and emits a commit-bound software-only acceptance record. The record is not a physical pass or release tag.
- [ ] Review [source and asset provenance](ASSET_PROVENANCE.md) for the exact final revision, verify accessible in-game credits, original artwork exclusion, license, source archive and SHA-256. Public publication follows the hardware gate; upstream courtesy notification is not recorded.
- [ ] Before programming, use the read-only [candidate preflight](CHROMATIC_TEST.md#before-programming-match-the-software-accepted-candidate) to match the downloaded ROM/source package to its exact aggregate software acceptance record. Preserve the verified package and result with the tester's notes.
- [ ] Physical Chromatic flash-cartridge verification, including mid-flight and completed-career power cycles: [CHROMATIC_TEST.md](CHROMATIC_TEST.md).
- [ ] Record actual family playtesting and difficulty observations (#257), including any reproducible blockers; do not treat an emulator run as a human playtest.
- [ ] Freeze first released save ABI and tag v1.0.0 only after acceptance.

Pre-v1 saves remain deliberately disposable: no migration branches, one current format, four independent career banks with two redundant CRC copies each. Historical preview versions are incompatible. The final compatibility baseline starts at actual v1. Exact Palm random-number sequences are not a release gate. Document deliberate behavior corrections in [ORIGINAL_BUG_FIXES.md](ORIGINAL_BUG_FIXES.md); keep original constants and defer post-v1 content.

A green emulator build is software evidence, not a physical cartridge pass. Never mark that item complete without a recorded tester, hardware, ROM commit and checksum.

- [ ] Physical verification of all four independent SRAM banks: controller selection, isolation, shared rankings, per-slot legacy, reboot, replacement and corruption rollback. These are already exercised in software tests.

CI's `starport-gbc-linker-debug` artifact includes `rom-bank-budget.json`, with the exact linked code length and contiguous tail space for every 16 KiB ROM bank, tied to the tested ROM hash and source commit. Use those per-bank limits when integrating art; the fixed-bank tail excludes unused header/vector gaps and is not total free ROM. Linker warnings remain fatal.
