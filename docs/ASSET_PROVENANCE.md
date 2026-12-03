# Source and asset provenance / v1 distribution

## Original game
- Starport Trader is a distinct Game Boy Color adaptation of Pieter Spronck's **Space Trader 1.2.2**. Original copyright (C) 2000, 2001, 2002, 2005 Pieter Spronck. [Reviewed upstream revision](https://github.com/videogamepreservation/spacetrader/tree/64aec5d376679c0a9d1ca50f19af2951d33ea87c), [ReadMe.txt](https://github.com/videogamepreservation/spacetrader/blob/64aec5d376679c0a9d1ca50f19af2951d33ea87c/ReadMe.txt), [License.txt](https://github.com/videogamepreservation/spacetrader/blob/64aec5d376679c0a9d1ca50f19af2951d33ea87c/License.txt). This port distributes under GPL-2.0-or-later; retain the root LICENSE and original notices. No warranty. Animated title → SELECT (Career Menu) → RIGHT (Flight Controls) → START opens the in-game credit notice.
- Original tables, named worlds, quests and derived C rules are credited in source headers. Original newspaper text comes from the Palm text resources (see src/news_text.h and src/news_personal.c). No original Palm bitmap resource is packaged. The upstream readme specifically attributes the in-game pictures to Alexander Lawrence; do not redistribute or trace those pictures.
- The original author requests consultation/notification for ports and other derivative projects. Treat this as a courtesy to the author before public distribution; no notification has been sent or confirmed here. Keep the distinct name. Do not imply official endorsement.
- Russell Wolf's Android corrected edition is corroborating evidence for independently implemented fixes only; no GPLv3 Java implementation is incorporated. See ORIGINAL_BUG_FIXES.md. Only the two approved display-name changes and documented corrections are intended.

## Port-authored asset inventory

| Asset group | Preferred editable source / included generated data |
| --- | --- |
| Title, arrival, landscapes, effects | scripts/generate_cinematic_tiles.py, src/cinematic_tiles.h, src/cinematic.c |
| Technology-tier approach vistas and integrated government entrance details | scripts/generate_arrival_vista_tiles.mjs, src/arrival_vista_*_tiles.h, src/arrival_vista*.c |
| Ship portraits and flight silhouettes | scripts/generate_hangar_tiles.py, src/hangar_tiles.h, src/hangar.c |
| Persistent eight-tech dock landscapes | scripts/generate_docked_landscape_tiles.mjs, src/docked_landscape_tiles.h, src/docked_landscape.c; scripts/generate_hub_landscape_tiles.mjs, src/hub_landscape_tiles.h, src/hub_landscape.c |
| Rare/special encounter art | scripts/generate_encounter_tiles.py, src/encounter_tiles.h, src/cinematic.c |
| Special-event dialogue illustrations | scripts/generate_event_tiles.mjs, src/event_tiles.h, src/event_art.c |
| Full-width planetary quest scenes | scripts/generate_quest_offer_tiles.mjs, scripts/quest_scene_*.mjs, scripts/generate_moon_offer.mjs, scripts/generate_jarek_offer.mjs, scripts/generate_experiment_offer_tiles.mjs and their generated src/*offer_tiles.h / quest_scene_*.h headers |
| Canonical text and proportional Navigator labels | scripts/ui_glyphs.mjs, scripts/generate_ui_font_tiles.mjs, scripts/generate_local_chart_font.mjs, src/ui_font_tiles.h, src/local_chart_font.h; the latter also derives names from src/galaxy.c |
| Larger asymmetric battle ships and revealed impact cues | scripts/generate_battle_tiles.mjs, src/battle_tiles.h, src/cinematic.c, src/encounter_ui.c (original catalog-derived and special silhouettes) |
| Native 56×32 automatic combat hulls, projectiles and shield arcs | scripts/generate_wide_battle_tiles.mjs, src/wide_battle_tiles.h, src/battle_wide.c, src/battle_style.c (same original-to-this-port catalog silhouettes) |
| Shared lossless native-art packers and SM83 unpackers | scripts/tile_codec.mjs, src/tile_codec.h, src/wide_mask_decode.h, src/showcase_unpack.h; editable in-house code, not a bundled third-party decoder |
| Academy lesson emblems, practice illustrations and native interface panels | src/flight_help.c, src/flight_practice.c (inline editable original 2bpp art) |
| Career ending vignettes | scripts/generate_ending_tiles.mjs, src/ending_tiles.h, src/ending_art.c |
| Original illustrated bank vault hall and integrated account-panel rails | scripts/generate_bank_hall_tiles.mjs, src/bank_hall_tiles.h, src/finance_art.c (no external artwork) |
| Market icons, star chart, UI tiles/gauges and palette roles | src/trade_render.c, src/galaxy_render.c, src/ui_colors.c, src/service_ui.c and related screen C files |
| Personnel portraits and skill meters | scripts/generate_personnel_tiles.mjs, src/personnel_tiles.h, src/personnel_art.c and src/mercenary_ui.c (original portrait silhouettes and fixed cosmetic inks; no original Palm art) |
| Square/wave-channel title/menu cues and dock/encounter themes | src/audio.c (original note periods, frame durations, synthesis data) |

Current baseline's tracked repository tree consists of C/Python/JavaScript/shell/YAML/Markdown/text source, not imported image or audio binaries. The generated header sources and inline native 2bpp art are in the GPL source archive. The Oracle of Ages/Seasons target is inspiration for craftsmanship only. Do not introduce Nintendo art, characters, sound, music, or copied layouts. The final inventory must be revisited after the art issues #184–#192 merge, including any new generators or hand-authored graphics. A source inventory is not a legal opinion or proof of independent creation.

## Build dependency

GBDK-2020 4.6.0 is the pinned build dependency. Its [license overview](https://github.com/gbdk-2020/gbdk-2020/blob/4.6.0/LICENSE) explains that ordinary ROMs can link the runtime (including its console font) under the library linking exception; it separately requires attribution for ZX0 library decompression if used. Credit GBDK in-game and here. The toolchain itself is not bundled in the ROM/source distribution; if redistributed, preserve its licenses. Review any future library decompression/third-party asset additions.

## Final exact-candidate checklist

- [ ] Review final diff since the above provenance inventory, including all art/music/text changes, any external material and corresponding license notices.
- [ ] Verify all generated tile headers byte-for-byte from the editable sources (`python scripts/verify_generated_art.py`, run by CI; Python 3.12, Pillow 13.0.0 and Node.js). This is independent of visual approval.
- [ ] Verify real ROM credit screen, exact source tree, source-commit.txt, GPL LICENSE and SHA256SUMS; use only an all-green full CI run. #195 adds independent archive verification.
- [ ] Record candidate ROM SHA-256 and source commit; retain tested ROM/source together, including build scripts, all editable asset sources and generated data. Rebuild with GBDK 4.6.0 using make GBDK_HOME=/path/to/gbdk.
- [ ] Complete physical Chromatic checks and release acceptance before tagging v1 and public distribution. Do not claim physical testing based on PyBoy.

See [issue #1](https://github.com/jjoshua2/starport-trader-gbc/issues/1), RELEASE_CHECKLIST.md, ART_DIRECTION.md and CHROMATIC_TEST.md.

The native showroom uses `scripts/generate_showcase_tiles.mjs` to redraw the original-to-this-port hull outlines from `scripts/generate_hangar_tiles.py` at 144×64 pixels. Two generated `showcase_tiles_*.h` headers contain losslessly packed shared tile groups and palette attributes; the generator verifies codec round trips and every remapped cell. No upstream separately copyrighted illustrations are used.
