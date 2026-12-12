# 20-column interface audit

The GBC console has 20 columns by 18 rows. Read the renderer source and check
actual tile positions, field widths, overlays, and button labels; a host string
check alone cannot establish a correct ROM image.

| Screen group | Coverage and findings |
| --- | --- |
| Title, commander setup/name, four slots, rankings, career, stats | Existing identity, slot, ending replays; new layout fixture checks all four populated slots, twenty-character names, 65535 days and maximum stat widths. Maximum-day Impossible labels now fit one row and have a dedicated ROM fixture. |
| Hub, market, quantity, banking, coverage | Existing native art and navigation tests; new fixture checks maximum credits/debt/fees, full Termite cargo, quantity shortcut and no SRAM writes. #90 abbreviates the Grasshopper and crystal-jettison headers; #130 shares full/partial market availability feedback and tests blocked transactions. |
| Navigator, warp, average prices | #117 compares every chart tile with the original layer priority and full redraw, including singularity navigation. Existing telemetry tests verify fuel/fees; #114 owns Wild warp confirmation. |
| Shipyard, ship portraits, equipment, crew | Existing portrait and fitted-equipment tests; new fixture verifies full slots, maximum shields and gauge text; #103 owns rare-equipment transfer and #119 owns purchase preview eligibility. |
| Encounters, rare encounters, arrival cinematics | Existing combat/action, rare contact and visual tests; #90 fixes boarding text and B semantics; #113 restores single-commodity orbital offers with quantity selection; #123 restores optional continuous combat. |
| Port report, preferences, newspaper, quest log, special events | #98 preserves all quest entries, including deadline details; #106 and #118 own port/career information and newspaper restoration. Fix the previously unhandled Wild warning that exceeded 20 columns. New fixture checks a long scripted headline and the Wild controller regression checks all three warning lines. |

This is a source/layout review and synthetic-fixture supplement, **not** an
exhaustive screenshot of every reachable combination or physical verification.
The #90 debt message and partial cursor update are reconciled by merged #130.
The normal/Impossible maximum-width career fixtures and #131 bank, shipyard,
reserve and skill controls are additional ROM acceptance coverage. Physical
cartridge checks and remaining exact-screen cases are not waived.

## Console artwork and controls (#430, #388, #192)

| Surface | Tile and palette limits | Check on the ROM |
| --- | --- | --- |
| Custom name and replacement | BG1 tiles 0–79 on rows 1–4, palettes 3, 4 and 6 | The same skyline survives caret movement and replacement. A 20-character name still fits. |
| Console headings and rules | BG0 uppercase 128–153, divider 97–104 | Check the rightmost letters and the adjacent ship, crest or service portrait. |
| Ship offers | BG1 patterns below 128, BG0 gantries 97–101, artwork on rows 2–9 | Compare all 160×64 pixels across each panel change. Review the longest hull name, cash alignment, locked purchases and rare gear. |
| Route background | BG0 97–126 in empty/distant pairs | Check that only real systems use the bright ink. Technology mode omits the background. |
| Galaxy and singularity | BG0 plate 181–200, chart starts at 204 | Inspect both maps. Only columns 7–11 of the bottom row carry the gold quest flag. |
| Controls | BG0 95–96 for the shared A and B glyphs | Keep the bank inside columns 1–18 and preserve the ending art in palettes 6 and 7. Check both generated scenes and live text. |
| Price comparison | Ten icon rows starting at 5, values ending at column 18 | Flip between averages and differences. Check signs, missing prices and leftover digits. |

Regenerate the skyline and rules with `python scripts/generate_registry_tiles.py`
and the chart header with `node scripts/generate_navigator_plate.mjs`. Regenerate
the hull art with `node scripts/generate_showcase_tiles.mjs` and
the event maps from the shared footer layout via the quest offer generator.

`make test` checks twelve RGB555 text pairs and the eight local tech legend pairs.
Native focus contrast and manual review of art and hardware remain independent.
