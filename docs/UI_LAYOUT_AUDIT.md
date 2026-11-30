# 20-column interface audit

The GBC console has 20 columns by 18 rows. Read the renderer source and check
actual tile positions, field widths, overlays, and button labels; a host string
check alone cannot establish a correct ROM image.

| Screen group | Coverage and findings |
| --- | --- |
| Title, commander setup/name, four slots, rankings, career, stats | Existing identity, slot, ending replays; new layout fixture checks all four populated slots, twenty-character names, 65535 days and maximum stat widths. Long Impossible label already addressed by pending #90. |
| Hub, market, quantity, banking, coverage | Existing native art and navigation tests; new fixture checks maximum credits/debt/fees, full Termite cargo, quantity shortcut and no SRAM writes. Grasshopper and crystal-jettison header clipping tracked by #90. |
| Navigator, warp, average prices | #117 compares every chart tile with the original layer priority and full redraw, including singularity navigation. Existing telemetry tests verify fuel/fees; #114 owns Wild warp confirmation. |
| Shipyard, ship portraits, equipment, crew | Existing portrait and fitted-equipment tests; new fixture verifies full slots, maximum shields and gauge text; #103 owns rare-equipment transfer and #119 owns purchase preview eligibility. |
| Encounters, rare encounters, arrival cinematics | Existing combat/action, rare contact and visual tests; boarding string and B semantics tracked by #90, orbital offer redesign by #113. |
| Port report, preferences, newspaper, quest log, special events | #98 preserves all quest entries, including deadline details; #106 and #118 own port/career information and newspaper restoration. Fix the previously unhandled Wild warning that exceeded 20 columns. New fixture checks a long scripted headline and the Wild controller regression checks all three warning lines. |

This is a source/layout review and synthetic-fixture supplement, **not** an
exhaustive screenshot of every reachable combination or physical verification.
Known overlapping PRs must be integrated before v1 acceptance. In particular,
#90's market debt message must match the partial market-cursor footer, and its
four known clipping cases should receive real-ROM regression coverage on the
final combined branch.
