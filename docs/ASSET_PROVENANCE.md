# Source and asset provenance / v1 distribution

## Original game
- Starport Trader is a distinct Game Boy Color adaptation of Pieter Spronck's **Space Trader 1.2.2**. Original copyright (C) 2000, 2001, 2002, 2005 Pieter Spronck. [Reviewed upstream revision](https://github.com/videogamepreservation/spacetrader/tree/64aec5d376679c0a9d1ca50f19af2951d33ea87c), [ReadMe.txt](https://github.com/videogamepreservation/spacetrader/blob/64aec5d376679c0a9d1ca50f19af2951d33ea87c/ReadMe.txt), [License.txt](https://github.com/videogamepreservation/spacetrader/blob/64aec5d376679c0a9d1ca50f19af2951d33ea87c/License.txt). This port distributes under GPL-2.0-or-later; retain the root LICENSE and original notices. No warranty. Animated title → SELECT (Career Menu) → RIGHT (Flight Controls) → START opens the in-game credit notice.
- Original tables, named worlds, quests and derived C rules are credited in source headers. Original newspaper text comes from the Palm text resources (see src/news_text.h and src/news_personal.c). No original Palm bitmap resource is packaged. The upstream readme specifically attributes the in-game pictures to Alexander Lawrence; do not redistribute or trace those pictures.
- The original author requests consultation/notification for ports and other derivative projects. Treat this as a courtesy to the author before public distribution; no notification has been sent or confirmed here. Keep the distinct name. Do not imply official endorsement.
- Russell Wolf's Android corrected edition is corroborating evidence for independently implemented fixes only; no GPLv3 Java implementation is incorporated. See ORIGINAL_BUG_FIXES.md. Only the two approved display-name changes and documented corrections are intended.

## Port-authored asset inventory

| Asset group | Preferred editable source / included generated data |
| --- | --- |
| Cinematic arrival, flight, landscape and effect foundations | scripts/generate_cinematic_tiles.py, src/cinematic_tiles.h, src/cinematic.c |
| Full-screen animated production title | scripts/generate_title_art_tiles.mjs, scripts/ui_glyphs.mjs, src/title_art_tiles.h, src/title_art.c and src/cinematic.c; uses the port's own frontier vista data and canonical glyphs |
| Technology-tier approach vistas and integrated government entrance details | scripts/generate_arrival_vista_tiles.mjs, src/arrival_vista_*_tiles.h, src/arrival_vista*.c |
| Ship portraits and flight silhouettes | scripts/generate_hangar_tiles.py, src/hangar_tiles.h, src/hangar.c |
| Persistent eight-tech dock landscapes and destination architecture | scripts/generate_docked_landscape_tiles.mjs, src/docked_landscape_tiles.h, src/docked_landscape.c; scripts/generate_hub_landscape_tiles.mjs, scripts/frontier_port_art.mjs, scripts/regional_port_art.mjs, scripts/future_port_art.mjs; src/frontier_port_tiles.h, src/port_1_tiles.h through src/port_6_tiles.h, src/hub_landscape_tiles.h and native hub renderers |
| Owned-ship docking berths, damage and nameplates | scripts/generate_dock_hull_tiles.py (reuses port-authored hangar hull geometry), scripts/generate_hub_landscape_tiles.mjs, src/dock_hull_tiles.h, src/dock_berth_background_tiles.h, src/dock_nameplate_tiles.h, src/dock_hull.c |
| Rare/special encounter art | scripts/generate_encounter_tiles.py, src/encounter_tiles.h, src/cinematic.c |
| Special-event dialogue illustrations | scripts/generate_event_tiles.mjs, src/event_tiles.h, src/event_art.c |
| Full-width planetary quest scenes | scripts/generate_quest_offer_tiles.mjs, scripts/quest_scene_*.mjs, scripts/generate_moon_offer.mjs, scripts/generate_jarek_offer.mjs, scripts/generate_experiment_offer_tiles.mjs and their generated src/*offer_tiles.h / quest_scene_*.h headers |
| Canonical text and proportional Navigator labels | scripts/ui_glyphs.mjs, scripts/generate_ui_font_tiles.mjs, scripts/generate_local_chart_font.mjs, src/ui_font_tiles.h, src/local_chart_font.h; the latter also derives names from src/galaxy.c |
| Larger asymmetric battle ships and revealed impact cues | scripts/generate_battle_tiles.mjs, src/battle_tiles.h, src/cinematic.c, src/encounter_ui.c (original catalog-derived and special silhouettes) |
| Native 56×32 automatic combat hulls, projectiles and shield arcs | scripts/generate_wide_battle_tiles.mjs, src/wide_battle_tiles.h, src/battle_wide.c, src/battle_style.c (same original-to-this-port catalog silhouettes) |
| Shared lossless native-art packers and SM83 unpackers | scripts/tile_codec.mjs, src/tile_codec.h, src/wide_mask_decode.h, src/showcase_unpack.h; editable in-house code, not a bundled third-party decoder |
| Academy emblems, practice scenes, galaxy creation, sunsets, tracking and station panels | Inline emblems in src/flight_help.c and original tile data from scripts/generate_flight_art.mjs, drawn by src/panels.c, src/genesis.c, src/approach.c and src/station.c |
| Commander, registry, trading, navigation and shipyard | scripts/generate_commander_tiles.mjs, scripts/generate_registry_tiles.py, scripts/generate_trade_panels.mjs, scripts/generate_market_profit_tiles.mjs, scripts/generate_navigator_plate.mjs, scripts/generate_equipment_panels.mjs and scripts/generate_dry_dock.py |
| Quest journal, port reports, newspaper and personnel details | scripts/generate_quest_log_tiles.mjs, scripts/generate_port_report_tiles.mjs, scripts/generate_news_art.mjs, scripts/generate_news_catalog.mjs and scripts/generate_personnel_identities.mjs |
| Integrated achievements and scenario briefings | Editable badge and interface tiles in src/achievement_badges.c and src/achievement_skin.c. scripts/build_briefings.py generates both panorama banks at build time. |
| Career ending vignettes | scripts/generate_ending_tiles.mjs, src/ending_tiles.h, src/ending_art.c |
| Animated Utopia moon finale (#335, enabled in the full ordinary ROM) | scripts/generate_moon_finale_tiles.mjs, scripts/quest_scene_moon.mjs, src/moon_finale_tiles.h, src/moon_finale_data.c, src/moon_finale.c; extends the port-authored moon purchase landscape |
| Original illustrated bank vault hall and integrated account-panel rails | scripts/generate_bank_hall_tiles.mjs, src/bank_hall_tiles.h, src/finance_art.c (no external artwork) |
| Market icons, star chart, UI tiles/gauges and palette roles | src/trade_render.c, src/galaxy_render.c, src/ui_colors.c, src/service_ui.c and related screen C files |
| Personnel portraits and skill meters | scripts/generate_personnel_tiles.mjs, src/personnel_tiles.h, src/personnel_art.c and src/mercenary_ui.c (original portrait silhouettes and fixed cosmetic inks; no original Palm art) |
| Square/wave-channel title/menu cues and dock/encounter themes | src/audio.c and src/audio_score.h (original notes, timing and synthesis data) |

Current baseline's tracked repository tree consists of C/Python/JavaScript/shell/YAML/Markdown/text source, not imported image or audio binaries. The generated header sources and inline native 2bpp art are in the GPL source archive. The Oracle of Ages/Seasons target is inspiration for craftsmanship only. Do not introduce Nintendo art, characters, sound, music, or copied layouts. Revisit this inventory if the chosen final release introduces new generators or hand-authored graphics. A source inventory is not a legal opinion or proof of independent creation.

## Build dependency

GBDK-2020 4.6.0 is the pinned build dependency. Its [license overview](https://github.com/gbdk-2020/gbdk-2020/blob/4.6.0/LICENSE) explains that ordinary ROMs can link the runtime (including its console font) under the library linking exception; it separately requires attribution for ZX0 library decompression if used. Credit GBDK in-game and here. The toolchain itself is not bundled in the ROM/source distribution; if redistributed, preserve its licenses. Review any future library decompression/third-party asset additions.

## Reviewed software checkpoint (December 3, 2026)

Reviewed main `54c77a0e5f04785d0d926c8b408ba615799d69ad` and its [green post-merge CI](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47237195820). Independently inspected the downloaded [current ROM/source package](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47237195820/artifacts/15788908781) and [aggregate-accepted playtest package](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47215895209/artifacts/15779273459):

- Current source archive: 599 tracked files; reconstructed Git tree `f9efaa761b1165d25c16636b26726da858d70eef`. Accepted playtest source: 588 tracked files; reconstructed Git tree `1d50438be022ef1ac3a15249a02d97230184d779` at tested commit `83dd179c4de0f13b9fb6891fdd887b9e2691ac77`. Both trees exactly match the recorded Git trees; bundled GPL license, source archive commit comment, executable `fetch-original.sh` and SHA256SUMS verified. Both default ROMs have SHA-256 `d03c4fc7294514c4f43c49afaff43d4b6f100056508390f00d7d84faf7642aa3`. Keep each source archive paired with its own evidence; ROM identity is not source-commit identity.
- Current source consists of tracked source/text files, with no imported image, audio, font or original Palm resource binaries found. All 69 declared generated headers reproduced from their 22 editable generators in an independent local run (Python 3.13.5, Pillow 12.3.0, Node 22.16.0); CRLF/LF normalization applies only to the owning generator's headers. The optional finale is included in the source archive even when not linked. The generator sources inspected use local authored geometry, canonical glyphs and catalog/asset data; the inventory does not establish independent creation of every shape or constitute legal clearance.
- Reviewed `release-credits.png` (160×144, verified against the exact [current native atlas](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/47237195820/artifacts/15788689066) manifest and ROM hash). It visibly credits Pieter Spronck, Space Trader Palm 1.2.2, the port's art/music contributors and GBDK; GPL-2.0-or-later, no warranty and source availability are readable. The controller capture uses the current splash → Career Menu → Flight Controls → Credits route. No physical-LCD or owner aesthetic acceptance claim.
- Rechecked the pinned upstream ReadMe.txt and GPLv2 License.txt and the GBDK 4.6.0 license overview linked above. No explicit GBDK ZX0 use found in the reviewed source/build scripts; in-house native codecs are included. The upstream author's requested courtesy contact remains unconfirmed; no message was sent during this review.

This is provenance evidence for the reviewed software checkpoint, not permission to publish or a final legal, physical, or visual sign-off. Preserve the final exact-candidate gates below.

## Final exact-candidate checklist

- [ ] Review final diff since the above provenance inventory, including all art/music/text changes, any external material and corresponding license notices.
- [ ] Verify all generated tile headers byte-for-byte from the editable sources (`python scripts/verify_generated_art.py`, run by CI; Python 3.12, Pillow 13.0.0 and Node.js). This is independent of visual approval.
- [ ] Verify real ROM credit screen, exact source tree, source-commit.txt, GPL LICENSE and SHA256SUMS; use only an all-green full CI run. #195 adds independent archive verification.
- [ ] Record candidate ROM SHA-256 and source commit; retain tested ROM/source together, including build scripts, all editable asset sources and generated data. Rebuild with GBDK 4.6.0 using make GBDK_HOME=/path/to/gbdk.
- [ ] Complete physical Chromatic checks and release acceptance before tagging v1 and public distribution. Do not claim physical testing based on PyBoy.

See [issue #1](https://github.com/jjoshua2/starport-trader-gbc/issues/1), RELEASE_CHECKLIST.md, ART_DIRECTION.md and CHROMATIC_TEST.md.

The native showroom uses `scripts/generate_showcase_tiles.mjs` to redraw the original-to-this-port hull outlines from `scripts/generate_hangar_tiles.py` at 144×64 pixels. Two generated `showcase_tiles_*.h` headers contain losslessly packed shared tile groups and palette attributes; the generator verifies codec round trips and every remapped cell. No upstream separately copyrighted illustrations are used.
