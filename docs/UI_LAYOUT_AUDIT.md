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

## Text contrast (#385)

The service consent focus, service/legacy hub focus and enabled Options state used backgrounds with normalized 5-bit sRGB contrast of 2.94:1, 3.67:1 and 4.46:1. Darkened only their color-0 entries: (4,11,10), (4,11,15), (4,11,14), respectively. Their new ratios are 7.73:1, 7.25:1 and 6.86:1. Production T0–T7 signs use a separate outlined gold palette; no change there.

Run `python scripts/audit_text_contrast.py` for the broad static palette-ramp check (including the local map's 0/1 and 0/2 legend digits, not its deliberately dim far markers). This is not a proof of every dynamic palette assignment or text layout. Native A/B review uses `scripts/emulator_contrast_review.py`: four fuel/repair consent states, three service selections, both auto-fuel setting states, all six signs across eight production ports, and six legacy-hub rows. It compares actual screenshots with strict changed-pixel masks and foreground glyph identity. The existing production visual atlas and layout fixtures still cover other screen families; review those independently for clipping, wording, hierarchy and readability. Actual-ROM and physical/owner approval remain required; static ratios are a screening proxy, not measured Chromatic contrast.

Follow-up: the flight tip inherited Classic paper from `apply_palette`; route it to Navigator and use a dark-backed pictogram. Newspaper retains its original publication name and paper color, now with centered medium print masthead, date, hairlines and distinct game footer. The A/B capture validates exact tip recolor and unchanged newspaper article pixels, text and headline ordering using four controller fixtures. CI and owner review remain pending.

Newspaper follow-up: printed cover uses the original masthead plus an 80x24 four-color illustration. Paid story pages use medium-weight text; art occupies only unused rows. A advances or closes, B returns, Up/Down browse. The fold is four VBlank waits on explicit A and bypassed in reduced motion. New native A/B comparison preserves original story text and purchase values; update font-map and controller benchmarks for the intentional visual change. CI pending.

Purchase regression: two same-public-state fixtures differ only in hidden paid news (stolen experimental craft vs investigators spotting strange craft). Require identical full native covers before payment and different first paid headlines. Exercise decline, no unpaid browsing, exact one charge, A page turns and final exit, reopening, explicit save and reboot, and rereading without another charge. The cover is a fixed promotional headline, not new trading intelligence.

Owner-approved art hint exception: only the broad topic determines the unpaid cover cut; separate paid art assets, no repeat within a single edition. The two hidden Dragonfly fixtures share a subject and must still produce identical unpaid cover pixels. Test distinct paid cuts across page turns, one charge and persisted rereads. Text acceptance keeps the three original explicit focus thresholds, with the new newsprint and control footer also measured independently. Full physical/ROM review remains a gate.

Button consistency pass normalizes ordinary labels on service, crew, port report, options, setup, combat, guide, map, bank, market, quantity and equipment screens. Match actual controller actions and leave dense precomposited port signage alone. Static checks enforce representative literal widths (18-column bank rails, otherwise 20), original focus minimums, and 12:1 source contrast for newsprint and its footer. The native port test asserts the exact same two RGB colors for the A and B footer labels and verifies the continuous dark footer's attributes. Earlier tests canceled by newer commits are not acceptance evidence.

Latest #385 pass: full 316-cut art catalogue on 128/256-bank builds; host test requires all 158 story-template IDs exactly once. Paid story text has five reserved rows, separate from the native photo, with matched original story text assertions. Bottom A/B controls use sentence case, left/right alignment, and shared neutral ink where an unused palette is verified. No changes to input mappings or original three contrast fixes. Remaining dense or baked-art legend exceptions need native review. Candidate ROM and all new screenshots are not yet verified.
