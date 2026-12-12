# V1 release acceptance

The December 3, 2026 software-accepted playtest checkpoint is merged main `5874ead3d61c23d4dbee6fe155678a531f7eb8b8` (#377), with the exact same Git tree as the tested PR merge `83dd179c4de0f13b9fb6891fdd887b9e2691ac77`. All 17 workflows and all 46 aggregate acceptance jobs passed. The ROM is 4 MiB, MBC5, 32 KiB SRAM; SHA-256 `d03c4fc7294514c4f43c49afaff43d4b6f100056508390f00d7d84faf7642aa3`.

- [46-job aggregate acceptance](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209)
- [Tested ROM/source ZIP](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209/artifacts/15779273459)
- [Software-only acceptance record](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209/artifacts/15780576728)
- [281-capture atlas with supplementary quest gallery](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209/artifacts/15779038701)

Use the package's **tested merge SHA**, not the different but tree-identical main commit, when matching the acceptance record. See issue #1 for later candidates. This is a faithful corrected edition, not a Palm emulator or bit-identical RNG clone. Neither the experimental permanent-double-speed branch nor the opt-in moon finale is in this checkpoint; later runtime changes require exact combined acceptance again. No physical acceptance or public v1 release is implied.

## Software evidence
- [x] Original GPL source/attribution and two approved commodity display renames.
- [x] Original 120-system galaxy, 17 governments, 10 commodities, six directional wormholes and five difficulty levels.
- [x] Source market/ship/equipment data comparison; host arithmetic, travel, bank, stock, cargo and crew regression tests.
- [x] Check shipyard insurance reserves at and one credit below the purchase threshold, capped refunds and loans, and partial versus complete Marie Celeste crystal sales followed by repurchase. Verify refused ship and gear purchases preserve all four SRAM banks in PyBoy.
- [x] Original quest chains and rare contacts: moon/Utopia, skill and police-record events, sealed cargo, Japori medicine, artifact, Jarek, Gemulon, Wild/Zeethibal, tribbles, reactor, Monster, Dragonfly, Scarab, experiment, Marie Celeste, captains and tonics; original secret Og reward.
- [x] Scripted/local newspaper history, government-specific headlines and mastheads, current-edition persistence and original average-price estimates.
- [x] Patrol, trader and pirate selection, inspections, combat, retreat/surrender, boarding/plunder, bribes, salvage and jettison, confirmations; opponent roster and worth scaling; rescue and arrival repair restoration.
- [ ] On Chromatic, compare a clean inspection with a confiscation and an arrest. Check the fine, jail term and ship sale against the outcome. Cancel with B, then save at the warning and power-cycle. The contact must resume without accepting. Listen for the seizure alert only after accepting.
- [x] GBC-native Hybrid presentation, original-to-this-port assets, controller navigation, sound/music, reduced motion and ship/quest encounter art.
- [x] GCC, Clang, GBDK compile, bank-overlap and cartridge-header validation, headless PyBoy.
- [x] Back out with one commander point left and press START. Verify that both empty and occupied slots restore the draft, and that canceling replacement leaves all four SRAM banks unchanged.
- [x] #190 production Utopia finale and illustrated result. Paired ROMs verified the committed outcome, held input, A/B/Start skips, interrupted descent, Reduced Motion and unaffected retirement and defeat. Hardware remains unverified. Physical observations can be filed separately without holding visual work open.
- [x] Controller-only fresh-career retirement, defeat and moon victory, and cold-boot result/ranking restoration (#73).
- [x] Four independent 8 KiB career banks on 32 KiB MBC5 SRAM; two CRC records per career, schema 17, semantic rollback, interrupted writes, power-cycle, rankings and permanent profile/NG+ reserves (no NG+ enabled). Physical readback remains unchecked.
- [x] Sub-two-second startup across measured seeds; #377: 32/32 starts below 2 s, mean 1.476 s, p95/max 1.524 s; resume 12f (200.9 ms), save 10f (167.4 ms). Normal gameplay is normal speed. 10,000-career stress evidence and directed generation audits are recorded in #126/#138.
- [ ] Complete visual-polish issues #184–#192 with actual-ROM native and nearest-neighbor atlas evidence; review readable hierarchy, palette/art consistency, animation and physical Chromatic contrast against [ART_DIRECTION.md](ART_DIRECTION.md).
- [ ] Quest log draft #408: compare the twin-stripe chamfer and faded dividers against the approved G preview and previous actual-ROM captures; capture full/second/third/empty pages and deadline/direct/wormhole/HERE states at native resolution; verify exact packed glyphs, 32×24 art, distance-last order, four-entry capacity, redraw latency, cursor and paging boundaries, single-target Track/Untrack and switching, no-target no-op, original SELECT picker, navigation/cache consistency, bank fit, no save writes, shared A/B controls and owner visual review before merge.
- [ ] Recover fixed ROM headroom on #408: previous integrated ROM had 17 B free in bank 0. Confirm cold starting-port search links in bank 2, inspect actual bank 0/2 tails, verify all supported cartridge sizes and reference builds, and retain startup timing, exact save/RNG parity and ordinary controller regression gates.
- [x] Six-part isolated Flight Academy practice and all low-friction convenience improvements (#197, #183, #158); controller tests verify exact live career and four-bank isolation.
- [x] Contextual guidance (#157 closed, #203): rescue, insurance, debt and controlled cargo; separate art review remains #191.
- [x] [Menu and travel emulator comparison](STATUS.md#menu-and-travel-performance) against `1016522`. Check rapid quest movement and tracking, newspaper boundaries, price modes after reboot, Shipyard returns and exact price and save parity.
- [ ] On Chromatic, repeat quick Up/Down and Back across Quest Log page turns, alternate price modes, and return to the Shipyard after buying a ship and changing equipment. Check responsiveness, hull art, quotes and sound. Four-frame presses with four-frame gaps can still outpace full quest page turns in PyBoy.
- [x] [Local chart and warp comparison](STATUS.md#local-chart-and-warp-follow-up) against `56bf5a1`. All 84 early, partial and prepared chart comparisons matched the baseline display and saves. All nine reduced-motion warp routes reached the same result sooner.
- [ ] On Chromatic, press B as soon as the port appears after Continue, tap B again on a dense chart, and check music and controls through a quiet arrival and an encounter.
- [x] [Market response and cartridge checks](STATUS.md#market-response-and-cartridge-checks) against `534241f`. Compare rapid tab presses, refused actions, purchases, sales, dumps, interrupted commits and cold recovery.
- [ ] Repeat rapid Buy/Sell and quantity taps on Chromatic, check a disrupted price after switching sides, and reload after a manual save.
- [ ] Final source/quest exception audit. No speculative NG+ content in v1.
- [ ] Run the [V1 software acceptance workflow](../.github/workflows/release-acceptance.yml) on the chosen exact final revision (Actions → V1 software acceptance → Run workflow). It invokes all eight standard and extended checks at one SHA, validates the full expected career matrices and exact ROM/source bundle, and emits a commit-bound software-only acceptance record. The record is not a physical pass or release tag.
- [ ] Run `python scripts/verify_generated_art.py` to verify the generated headers, quest C sources and Make fragment. Review [source and asset provenance](ASSET_PROVENANCE.md) for the exact final revision, verify accessible in-game credits, original artwork exclusion, license, source archive and SHA-256. Public publication follows the hardware gate; upstream courtesy notification is not recorded.
- [ ] Before programming, use the read-only [candidate preflight](CHROMATIC_TEST.md#before-programming-match-the-software-accepted-candidate) to match the downloaded ROM/source package to its exact aggregate software acceptance record. Preserve the verified package and result with the tester's notes.
- [ ] Review the [76-clip audio atlas](AUDIO_COVERAGE.md) for the candidate. On Chromatic, scroll rapidly, trade, alternate the chart and dock, and run Fast combat. Compare buy and sell, borrow and repay, hire and dismiss, fuel and repair. Compare all four laser classes, patrol outcomes and both tonic results. Check that attacks, impacts and safety warnings stay distinct, the accompaniment returns and the opening bar does not repeat on every visit.
- [ ] Listen to each original audio theme and transition on the exact candidate (title, dock, navigation, quest, encounter including orbital dialogs, retirement, defeat and moon victory); verify music off, master mute and reduced motion do not produce stuck notes. Check handheld speaker and headphones for harshness or clipping. In retirement, listen for a continuous bass line. In defeat, check that its pauses follow the score.
- [ ] Physical Chromatic flash-cartridge verification, including mid-flight and completed-career power cycles: [CHROMATIC_TEST.md](CHROMATIC_TEST.md).
- [ ] Freeze first released save ABI and tag v1.0.0 only after acceptance.

Family feedback is informal. Report reproducible problems directly. Keep [automated benchmark results](PLAYTHROUGH_TESTING.md#classic-holdout-for-revision-2-137) separate from player observations.

Pre-v1 saves remain deliberately disposable: no migration branches, one current format, four independent career banks with two redundant CRC copies each. Historical preview versions are incompatible. The final compatibility baseline starts at actual v1. Exact Palm random-number sequences are not a release gate. Document deliberate behavior corrections in [ORIGINAL_BUG_FIXES.md](ORIGINAL_BUG_FIXES.md); keep original constants and defer post-v1 content.

A green emulator build is software evidence, not a physical cartridge pass. Never mark that item complete without a recorded tester, hardware, ROM commit and checksum.

- [ ] Physical verification of all four independent SRAM banks: controller selection, isolation, shared rankings, per-slot legacy, reboot, replacement and corruption rollback. These are already exercised in software tests.

CI's `starport-gbc-linker-debug` artifact includes `rom-bank-budget.json`, with the exact linked code length and contiguous tail space for every 16 KiB ROM bank, tied to the tested ROM hash and source commit. Use those per-bank limits when integrating art; the fixed-bank tail excludes unused header/vector gaps and is not total free ROM. Linker warnings remain fatal.

### Bank counter (#280)

- [ ] Compare the teller and vault scenes at native size and enlarged. Check the loan ceiling, large debt warning, repayment, canceled edits and returning from coverage on Chromatic.

### #393 trade and graphical action review (pending)
- [ ] Exact candidate builds without bank overlap and passes the unchanged gameplay/controller acceptance suite.
- [ ] Native screenshots for all ten buy and sell panels, checking distinct art, full labels and numeric alignment; quantity-only updates preserve static art and footer; Cancel changes neither market data nor SRAM.
- [ ] Check all six port signs, service choices and both answers to each service tip on Chromatic (#385). Compare the unspent-points warning with an unaffordable newspaper and review all three outcomes together in Rankings (#384).
- [ ] Review #430 on Chromatic. Check the skyline, full-width names, slot number, red replacement warning, ranking bands and the contrast of each circular A/B button.
- [ ] Browse all ten ships on Chromatic. Switch between showroom, comparison and confirmation without losing the illustration. Check a refund, a blocked trade, a rare item without a slot and cancellation from both panels.
- [ ] Open Local with A on Navigator and B at port. Right from port should open Galaxy. Tap Start to switch scales and B to return. Check that distant dots stand out against the spiral and that technology mode has no dust.
- [ ] Toggle route and tech views, select a quest, compare prices and return to the chart. Check the labels, price alignment and fuel figures.
- [ ] Confirm the 18-cell bank interior, partial service redraw, ship quote and story/ending controls leave the surrounding art intact.

- #393 evidence at `64dcf538`: all 20 candidate panels captured and controller checks passed. The baseline decoder and ordinary-font linker dependency were fixed subsequently; require a successful fresh comparison and combined-font build before acceptance. See [native capture run](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48573012544).

- Native comparison at `63f531a`: passed, and full ordinary build/controller suite passed; remaining market benchmark failures traced to stale Dump footer expectation. Main subsequently split the renderer into bank 31 and merged audio. Reapply both UI call sites in `main_render.c` and move shared control art to bank 28; the integrated candidate must be compiled and revalidated.

- [ ] Stacked newspaper candidate: verify original #385 focus contrast, twenty pixel-identical trade panels, actual newspaper cover/article keycaps and paired original semantics, one-charge/reboot route, font variants, page/scan latency and bank budget. Reconcile remaining #388-wide label changes and stacked equipment PRs explicitly before final acceptance.

- #399 verified at `1736566`: 20 native newspaper comparisons and 20 unchanged trade panels; page/scan gains and one-payment rereads. Latest candidate also requires independent original-traversal and guard-byte checks plus native per-row newspaper contrast and all eight original #385 focus-state pixel comparisons. Do not substitute a prior green run for the new head or claim physical-display verification.

- #399 focus test correction: preserve the inherited service heading footer (palette 1, measured 6.796:1) exactly; tips and Options must meet the stronger shared neutral-footer 12:1 standard. Do not lower the original selected-row thresholds or relax pixel parity. Fresh native result pending; eventual neutral service footer is a separate review.

- [ ] Flight Academy action-footer follow-up: fresh native ROM and full controller practice route; verify exact graphical glyphs, per-stage labels, palette/contrast, no-op/Cancel semantics, original guide/art, simulated timing and live four-bank SRAM isolation. Inspect actual screenshot atlas before merging; no hardware approval inferred.

- #403 `1bfc80fe`: both complete native practice routes passed, with 14/30-frame fast/medium cadence, four-bank SRAM isolation, pending-save preservation and cold resume. The combined UI and all-port reviews and GCC/Clang jobs also passed. Release capture failed only at its old credits footer label; updated the assertion to the actual Left: Back and graphical B: Back prompts. Integrated the parent's exact focus-test correction without changing runtime code. Fresh full CI remains required.

- [ ] Shipyard (#188) — review `05b-shipyard.png`, `shipyard-full-cargo.png` and `shipyard-crew.png` at native size. On Chromatic check the long meters, cursor, partial service prices and return from the catalog and local map.
