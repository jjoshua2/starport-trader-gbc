# Moon offer artwork

## Current shared story layout (#534)

The production Moon-sale screen now uses `scripts/quest_scenes.json`, the shared
scene packer and `src/quest_offer_draw.h` in ROM bank 60. It retains the original
gas giant, ridges, habitat and ship, with the Moon-claim landscape's foreground
terrace. The current world occupies row 0, the header rail row 1, the medium title
row 12, the complete narrative and 500000-credit price rows 13–15, and the warning
or lower rail row 16. The existing circular Accept/Back footer stays on row 17;
an unaffordable offer shows its blocker immediately and keeps only Back. The
landscape remains static, with the original purchase, cancellation and ending
flow unchanged.

Current artwork uses 163 BG1 patterns, below the shared 192-pattern limit and
separate from medium-heading tiles 200–225. The bespoke two-chunk Moon uploader
described below has been replaced by the common quest renderer. Its
`ST_MOON_CPU_UPLOAD` diagnostic switch is still supported by that shared renderer;
it no longer selects a separate Moon implementation. Current software gates are
`emulator_production_quests.py` (all 35 ordinary story scenes) and
`emulator_campaign_availability.py` (ordinary and integrated production codecs,
blocked/eligible entry, actual sale-to-unblock, purchase and cold resume). Use
their current-revision native captures and timing reports for verification.

## Historical prototype and measurements

The following records the earlier opt-in experiment; its row positions, bank
number, tile count and uploader measurements do not describe the current build.

Opt-in only, stacked on #289. Replace the 144×32 vignette with a full-width 160×64 authored lunar landscape using two native CGB palettes. The depicted station and ship are illustrative, not promised possessions or new gameplay. Keep the disclosed Utopia objective, 500000-credit price, original A/B semantics and current-world header. Warning occupies row 14 rather than the price row, with original danger palette. No new page, wait, RNG, input, save or rules. Successful feedback and the later moon claim retain their existing rendering.

VRAM bank 1 scene tiles 0–122, title tiles 200–225; ROM bank 32 is only linked for the opt-in comparison (requires at least 64 banks). Generated 123 unique tiles, 2288 bytes of raw tile/map/attribute data. No persistent RAM. Exact candidate must meet the existing 12-frame limit, including all original campaign fixtures. Review native and smoothed 2× before/after images before extending this layout; do not merge separate font copies into production.

First normal-speed CPU upload candidate missed the unchanged 12-frame gate: by frame 12 the title, disclosure and price were visible, but the A/B footer was not. The follow-up retains identical pixels and moves raw tile data into the first, data-only bank-32 object, using two bounded aligned ROM-to-VRAM GDMA chunks (64 and 59 blocks) only in early VBlank. Each chunk falls back to ordinary CPU upload on unsafe alignment/window/idle checks; `ST_MOON_CPU_UPLOAD` retains an explicit CPU reference. The LCD remains enabled; no HBlank DMA or speed switching. This is an opt-in experiment, not physical-cartridge validation. A late diagnostic capture may be uploaded if the original latency gate fails, explicitly not passing evidence.
