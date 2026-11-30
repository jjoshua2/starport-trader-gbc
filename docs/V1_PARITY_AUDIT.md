# Original-game parity and release evidence

Reference: [Space Trader Palm source, commit 64aec5d](https://github.com/videogamepreservation/spacetrader/tree/64aec5d376679c0a9d1ca50f19af2951d33ea87c). This matrix identifies source areas, implemented rules, and regression coverage; it is not a claim of exhaustive line-by-line equivalence. The owner approved a corrected edition, not new balance/content. See [documented original bugs](ORIGINAL_BUG_FIXES.md).

| Original area | Port / evidence | Remaining check |
| --- | --- | --- |
| Global.c tables, Traveler.c generation/arrival, Cargo.c trading | original_market.c, galaxy.c, game.c, arrival.c, trade_screen.c; reference-check, test_original_market, test_galaxy, test_game, test_advance_worlds | Random sequence differs deliberately; compare distributions and special placement, not identical seed outputs. |
| BuyShipEvent.c, Cargo.c BuyItem, Shipyard.c, ShipPrice.c | shipyard.c, ship_catalog.c; test_shipyard, test_gadget_integration | Paid purchase debt and pod tech restrictions restored in #81; final specialty transfer edge cases. |
| Traveler.c flight, Encounter.c, Skill.c | encounter_rules.c, encounter_session.c, encounter_game.c, opponent.c, arrival.c; test_live_encounter, test_opponent, test_encounter_rules, test_encounter_session; #68–#76 | Audit optional combat/flight controls and original special-contact exceptions; verify combined UI. |
| Bank and insurance, EscapeWithPod, original crew | bank_rules.c, recovery.c, crew.c, mercenary.c; test_bank_rules, test_recovery, test_mercenary, test_wild; #77 | Physical persistence and service costs in combined candidate. |
| Special events, quest deadlines, rare encounters | campaign.c, cargo_quests.c, boss_quests.c, experiment.c, rare_encounters.c; test_campaign, test_cargo_quests, test_boss_quests, test_scarab, test_experiment, test_rare_encounters, emulator_campaign_test.py | Exhaustive branch/placement audit; original Og reward restored in #76. |
| SystemInfoEvent.c, original news resources | news.c, news_text.h, news_ui.c; test_news, emulator_port_test.py; #67 | Check remaining exact scripted text/line wrapping and optional newspaper preferences. |
| Commander, endings, scores | career.c, score_rules.c; test_career, test_score_rules; controller defeat, retirement and moon replays in CI (#73) | Named commander and skills/kill status restored in #78; test final combined schema. |
| Palm preferences and hardware controls | GBC-native controller, audio, map and menu controls | Flight options merged in #80; any deliberately simplified Palm-specific options must be noted explicitly. |
| Persistence | save_codec.c, sram_gb.c; test_save, test_state_stress, test_service_save, test_encounter_save, emulator cold boots | Freeze only final accepted v1 ABI, verify actual battery SRAM on Chromatic. |

## Verified software baseline

The merged combat UI build through #77 passed all four CI workflows. [Build and ROM artifact](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46327072202). The complete controller-only tests use a fresh career and read-only planner snapshots for legal trading decisions; they do not inject money or force the result. The defeat replay fights on Impossible from a fresh title. The original moon replay also verifies completion history survives viewing and replacing a career. Separate quest scenario tests use fixtures and should not be described as whole-career replays.

The current implementation retains the two approved commodity display renames only, seeded xorshift32 instead of Palm SysRandom, native 160×144 menu/graphics adaptations, and documented corrections. A matching exact Palm seed is not required for v1. The pre-v1 save format is deliberately disposable; redundant CRC copies and permanent profile/expansion reservations remain. The five-entry captain archive records only victories and defeats; moon victories are counted separately for future NG+ (#82), with no NG+ gameplay in v1. Each record includes final standing (neutral/outlaw/respected defender, not a formal faction), reputation and an eight-bit mask of verified quest milestones, so later story text need not invent achievements. Completed medicine and artifact outcomes are not inferred from ambiguous terminal flags. The archive uses one additional byte per captain; five profile reserve bytes and the 16-byte career extension remain. Four independent 8 KiB career banks each retain two CRC-protected records, with complete world snapshots and a fixed, lossless stock encoding (schema 16, introduced in 15). The cartridge header declares 32 KiB; confirm all four physical banks before freezing v1.

## Attribution and distribution

The repository includes the GPL v2 license text and original copyright notices, specifies GPL-2.0-or-later, and identifies Pieter Spronck and the upstream source. The Android archive is used only for bug corroboration, not copied implementation. Original separately copyrighted Palm illustrations are excluded; the GBC art is generated in scripts/generate_*_tiles.py and checked by emulator tests. Before distributing the final ROM, review all assets (including audio and text) and provide the corresponding source, build instructions and notices for that exact tagged revision.

## Acceptance

See [release checklist](RELEASE_CHECKLIST.md). The hardware record remains blank until a tester actually flashes and exercises the candidate on a ModRetro Chromatic. Do not publish a hardware-verified v1, freeze the save schema or close issue #1 based on CI alone. New Game Plus is deferred to issue #64.
