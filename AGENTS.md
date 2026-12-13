# Engineering directions for coding agents

Goal: ship a **complete, playable** Game Boy Color / ModRetro Chromatic game called **Starport Trader**, based on Pieter Spronck's Space Trader 1.2.2. Do not conclude the work with a demo, static screens, a plan, or a build that has not been run.

## Priorities
1. Read `README.md`, `docs/SPEC_V1.md`, and `docs/IMPLEMENTATION_HANDOFF.md`.
2. Use original GPL source (`./fetch-original.sh`) as the authoritative reference. The original Palm source remains authoritative. Preserve the completed faithful Classic implementation and fix reproducible parity or acceptance defects without adding fictional mechanics to Classic.
3. Preserve ten commodity prices, production modifiers and indices; five original difficulties; 120 worlds; space travel; combat and patrols; ships and gear; quests; reputation; banking; news; endings. **Only** rename Firearms → Blasters and Narcotics → Alien Crystals in player-facing content; Furs stays. Preserve economics/legal restrictions behind the labels.
4. Build the **Hybrid** GBC interface: Classic trading/shipyard, Navigator galaxy/map, Cinematic arrivals/encounters. Make actual GBC-native tile/sprite/palette assets; Do not reuse the separately copyrighted Palm artwork.
5. Map D-pad to navigation, A confirm, B cancel/back, START pause/options, SELECT context. Never make B sell an item as the demo does.
6. Do not add mechanics, items, profitable-route predictions, quests or rebalances to the faithful Classic mode. Keep original news/hints only. The integrated NG+ build includes already-approved challenge-only additions; do not extend that scope without owner direction.
7. Preserve GPL-2.0-or-later notices in derivative code and provide corresponding source with releases. Original in-game art is separately copyrighted; replace, do not copy it.
8. Add deterministic parity tests: economy, 120-world generation, travel, stock, cargo, pirates/patrols, missions, score, and save/load. Test save persistence across power cycle.
9. Test the ROM in an emulator and on a Chromatic with a compatible writable cartridge. State clearly when hardware verification remains outstanding.
10. Update `docs/STATUS.md` and `docs/RELEASE_CHECKLIST.md` honestly as work progresses, and prefer commits with checked results.


## Pull request review and merge discipline

- Start Codex review early: open a reviewable PR or explicitly comment `@codex review` on a draft once its candidate implementation is ready for review, while CI is running. Draft PRs do not necessarily trigger automatic review.
- Before merging, verify applicable CI completed successfully and the Codex code review completed on the current PR head SHA, with no unresolved actionable findings. A review of an earlier head, a reaction on an older comment, or a pending review is not sufficient. Recheck both after changes and use the expected head SHA when merging.
- Address actionable review findings with targeted tests; document why any inapplicable or superseded finding needs no change. If the owner explicitly authorizes an exception, record the reason and the outstanding verification. Do not invent a passing review or silently bypass a blocked review.
- For stacked PRs, prefer one reviewed integration candidate covering the actual merged changes rather than repeatedly reviewing/merging identical ancestor work. Record the integration PR and the exact commits it covers. Check the combined CI results; a review of only an earlier component is not proof of the final integration.
- If a late review identifies a defect in an already-merged PR, verify it against current main and open a focused fix or issue only if it still applies. Do not reopen the historical v1 tracker or change unrelated code.

## Visual craftsmanship

Follow [docs/ART_DIRECTION.md](docs/ART_DIRECTION.md) for all v1 graphics/UI work. The owner selected Oracle of Ages / Oracle of Seasons (2001) as a late-GBC quality benchmark, not an asset source. Keep original art, the established gameplay/visibility rules, native pixel clarity and responsive controls. Use the actual-ROM screenshot atlas and manual review gate (#192); do not claim visual acceptance from green CI alone.

## Useful commands

```sh
make test
./fetch-original.sh  # when a networked checkout is available
make reference-check
make GBDK_HOME="$HOME/gbdk"  # builds the current pre-v1 ROM
```

Do not claim the first incomplete ROM is release-ready. Avoid making users replay the same request or selecting unnecessary features. The target is the full game.
## Corrected-edition policy

The owner approved fixing demonstrable original 1.2.2 logic bugs, exploits, broken quests and usability defects rather than preserving mistakes for exact bug parity. Document every intentional gameplay deviation in `docs/ORIGINAL_BUG_FIXES.md` with evidence and a regression test. Retain original difficulty, quest rewards, economy constants and the two approved commodity renames; no subjective rebalance or new content before playtesting. Use Brucelet's recovered Android source as corroboration, not as GPLv3 implementation code copied into our GPL-2.0-or-later port.

## Pre-v1 save policy

The owner is not starting playtesting until original gameplay parity. Do not preserve or migrate incompatible pre-v1 saves. Keep exactly one current schema and four independent player-visible careers, each with two CRC-protected copies in its own 8 KiB MBC5 SRAM bank. Use all four banks of a 32 KiB cartridge so each family member can have a career. Preserve the existing per-bank schema and per-player expansion fields. Persist per-slot rankings and combine them at display time for the shared top three. Never write the aggregate to an individual slot. Store the entire game state so new fields need no codec or migration branches. Change the single format marker for incompatible ABI/layout changes (including same-size changes) and reject old saves safely. Freeze the first compatibility baseline at the full v1 release; introduce migrations only for later released formats if needed. Keep current round-trip, corruption rollback, power-cycle, and unsupported-format tests.

Reserve the profile's unlock bytes and the 16-byte career extension for later content; record completed endings independently of the top-three rankings and never count a result twice. Preserve this data across career replacement within the selected slot; keep NG+ victory counts, unlocks, and legacy histories independent between player slots. Post-v1 features should reuse reserved bytes when practical; an incompatible released layout needs a real migration, never a reset. Issue #64 is already implemented in the integrated NG+ build by #438, gated on a prior Utopia victory and a bonus-point or challenge career; keep it out of Classic. The implementation tracker #1 is historical. Do not hold issues or PRs open solely for physical testing; keep final cartridge selection, hardware acceptance and publication in `docs/RELEASE_CHECKLIST.md`, and file specific new defects separately.
