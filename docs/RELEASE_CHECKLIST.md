# V1 release acceptance

The December 3, 2026 software-accepted playtest checkpoint is merged main `5874ead3d61c23d4dbee6fe155678a531f7eb8b8` (#377), with the exact same Git tree as the tested PR merge `83dd179c4de0f13b9fb6891fdd887b9e2691ac77`. All 17 workflows and all 46 aggregate acceptance jobs passed. The ROM is 4 MiB, MBC5, 32 KiB SRAM; SHA-256 `d03c4fc7294514c4f43c49afaff43d4b6f100056508390f00d7d84faf7642aa3`.

- [46-job aggregate acceptance](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209)
- [Tested ROM/source ZIP](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209/artifacts/15779273459)
- [Software-only acceptance record](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209/artifacts/15780576728)
- [281-capture atlas with supplementary quest gallery](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209/artifacts/15779038701)

Use the package's **tested merge SHA**, not the different but tree-identical main commit, when matching the acceptance record. See issue #1 for later candidates. This is a faithful corrected edition, not a Palm emulator or bit-identical RNG clone. Neither the experimental permanent-double-speed branch nor the opt-in moon finale is in this checkpoint; later runtime changes require exact combined acceptance again. No physical acceptance or public v1 release is implied.

## Awards and captain history (achievement review only)

- [ ] On a Chromatic, confirm the fifth moon victory survives a reboot with Living Legend, one new ranking and 25 starting points. Resume a 25-point career and check the other three players' saves.
- [ ] On a Chromatic, verify that a reactor rescue earns Second Chance and leaves Through the Gate locked. Check that Millionaire survives spending after a qualifying legacy payout and a reboot.
- [ ] Retire a bonus-point captain, start a Classic career and reboot. Check that the NG+ name is reserved in that player slot and available in an unused slot.

## Illustrated briefings (achievement review only)

- [ ] Review the ten native screens on a Chromatic. Check the Level hint, locked Impossible, first and repeat Hard+ offers, and the A/B labels. Confirm that browsing leaves skills and difficulty intact and cancellation preserves the offer and all four saves.

## Software evidence

The [merchant](MERCHANT_OPENING.md), [bounty hunter](BOUNTY_HUNTER.md) and [pirate and explorer](SPECIALIST_STRATEGIES.md) benchmarks measure automated play only. Family observations remain a separate release check under #257.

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
- [x] Sub-two-second startup across measured seeds; #377: 32/32 starts below 2 s, mean 1.476 s, p95/max 1.524 s; resume 12f (200.9 ms), save 10f (167.4 ms). Normal gameplay is normal speed. 10,000-career stress evidence and directed generation audits are recorded in #126/#138.
- [ ] Complete visual-polish issues #184–#192 with actual-ROM native and nearest-neighbor atlas evidence; review readable hierarchy, palette/art consistency, animation and physical Chromatic contrast against [ART_DIRECTION.md](ART_DIRECTION.md).
- [ ] Quest log draft #408: compare the twin-stripe chamfer and faded dividers against the approved G preview and previous actual-ROM captures; capture full/second/third/empty pages and deadline/direct/wormhole/HERE states at native resolution; verify exact packed glyphs, 32×24 art, distance-last order, four-entry capacity, redraw latency, cursor and paging boundaries, single-target Track/Untrack and switching, no-target no-op, original SELECT picker, navigation/cache consistency, bank fit, no save writes, shared A/B controls and owner visual review before merge.
- [ ] Recover fixed ROM headroom on #408: previous integrated ROM had 17 B free in bank 0. Confirm cold starting-port search links in bank 2, inspect actual bank 0/2 tails, verify all supported cartridge sizes and reference builds, and retain startup timing, exact save/RNG parity and ordinary controller regression gates.
- [x] Six-part isolated Flight Academy practice and all low-friction convenience improvements (#197, #183, #158); controller tests verify exact live career and four-bank isolation.
- [x] Contextual guidance (#157 closed, #203): rescue, insurance, debt and controlled cargo; separate art review remains #191.
- [ ] Achievement/NG+ review (#174): pass the integrated native controller suite at both loading-only and production double-speed clocks; verify the separate review cartridge package and its actual CRC-record/bank budgets. Do not confuse this experimental package with v1 acceptance or reuse ordinary preview SRAM. Keep physical inspection and final owner approval outstanding.
- [ ] Final source/quest exception audit. No speculative NG+ content in v1.
- [ ] Run the [V1 software acceptance workflow](../.github/workflows/release-acceptance.yml) on the chosen exact final revision (Actions → V1 software acceptance → Run workflow). It invokes all eight standard and extended checks at one SHA, validates the full expected career matrices and exact ROM/source bundle, and emits a commit-bound software-only acceptance record. The record is not a physical pass or release tag.
- [ ] Run `python scripts/verify_generated_art.py` to verify the generated headers, quest C sources and Make fragment. Review [source and asset provenance](ASSET_PROVENANCE.md) for the exact final revision, verify accessible in-game credits, original artwork exclusion, license, source archive and SHA-256. Public publication follows the hardware gate; upstream courtesy notification is not recorded.
- [ ] Before programming, use the read-only [candidate preflight](CHROMATIC_TEST.md#before-programming-match-the-software-accepted-candidate) to match the downloaded ROM/source package to its exact aggregate software acceptance record. Preserve the verified package and result with the tester's notes.
- [ ] Listen to each original audio theme and transition on the exact candidate (title, dock, navigation, quest, encounter including orbital dialogs, retirement, defeat and moon victory); verify music off, master mute and reduced motion do not produce stuck notes. Check handheld speaker and headphones for harshness or clipping.
- [ ] Physical Chromatic flash-cartridge verification, including mid-flight and completed-career power cycles: [CHROMATIC_TEST.md](CHROMATIC_TEST.md).
- [ ] Record actual family playtesting and difficulty observations (#257), including any reproducible blockers; do not treat an emulator run as a human playtest.
- [ ] Freeze first released save ABI and tag v1.0.0 only after acceptance.

Pre-v1 saves remain deliberately disposable: no migration branches, one current format, four independent career banks with two redundant CRC copies each. Historical preview versions are incompatible. The final compatibility baseline starts at actual v1. Exact Palm random-number sequences are not a release gate. Document deliberate behavior corrections in [ORIGINAL_BUG_FIXES.md](ORIGINAL_BUG_FIXES.md); keep original constants and defer post-v1 content.

A green emulator build is software evidence, not a physical cartridge pass. Never mark that item complete without a recorded tester, hardware, ROM commit and checksum.

- [ ] Physical verification of all four independent SRAM banks: controller selection, isolation, shared rankings, per-slot legacy, reboot, replacement and corruption rollback. These are already exercised in software tests.

CI's `starport-gbc-linker-debug` artifact includes `rom-bank-budget.json`, with the exact linked code length and contiguous tail space for every 16 KiB ROM bank, tied to the tested ROM hash and source commit. Use those per-bank limits when integrating art; the fixed-bank tail excludes unused header/vector gaps and is not total free ROM. Linker warnings remain fatal.

### #393 trade and graphical action review (pending)
- [ ] Exact candidate builds without bank overlap and passes the unchanged gameplay/controller acceptance suite.
- [ ] Native screenshots for all ten buy and sell panels, checking distinct art, full labels and numeric alignment; quantity-only updates preserve static art and footer; Cancel changes neither market data nor SRAM.
- [ ] Shared action footer review on migrated menus; check palette ownership and title/map/dock/story exceptions individually. Coordinate overlapping #388 changes before merge.

- #393 evidence at `64dcf538`: all 20 candidate panels captured and controller checks passed. The baseline decoder and ordinary-font linker dependency were fixed subsequently; require a successful fresh comparison and combined-font build before acceptance. See [native capture run](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48573012544).

- Native comparison at `63f531a`: passed, and full ordinary build/controller suite passed; remaining market benchmark failures traced to stale Dump footer expectation. Main subsequently split the renderer into bank 31 and merged audio. Reapply both UI call sites in `main_render.c` and move shared control art to bank 28; the integrated candidate must be compiled and revalidated.

- [ ] Stacked newspaper candidate: verify original #385 focus contrast, twenty pixel-identical trade panels, actual newspaper cover/article keycaps and paired original semantics, one-charge/reboot route, font variants, page/scan latency and bank budget. Reconcile remaining #388-wide label changes and stacked equipment PRs explicitly before final acceptance.

- #399 verified at `1736566`: 20 native newspaper comparisons and 20 unchanged trade panels; page/scan gains and one-payment rereads. Latest candidate also requires independent original-traversal and guard-byte checks plus native per-row newspaper contrast and all eight original #385 focus-state pixel comparisons. Do not substitute a prior green run for the new head or claim physical-display verification.

- #399 focus test correction: preserve the inherited service heading footer (palette 1, measured 6.796:1) exactly; tips and Options must meet the stronger shared neutral-footer 12:1 standard. Do not lower the original selected-row thresholds or relax pixel parity. Fresh native result pending; eventual neutral service footer is a separate review.

- [ ] Flight Academy action-footer follow-up: fresh native ROM and full controller practice route; verify exact graphical glyphs, per-stage labels, palette/contrast, no-op/Cancel semantics, original guide/art, simulated timing and live four-bank SRAM isolation. Inspect actual screenshot atlas before merging; no hardware approval inferred.

- #403 `1bfc80fe`: both complete native practice routes passed, with 14/30-frame fast/medium cadence, four-bank SRAM isolation, pending-save preservation and cold resume. The combined UI and all-port reviews and GCC/Clang jobs also passed. Release capture failed only at its old credits footer label; updated the assertion to the actual Left: Back and graphical B: Back prompts. Integrated the parent's exact focus-test correction without changing runtime code. Fresh full CI remains required.

- [ ] Shipyard (#188) — review `05b-shipyard.png`, `shipyard-full-cargo.png` and `shipyard-crew.png` at native size. On Chromatic check the long meters, cursor, partial service prices and return from the catalog and local map.
