# Equipment catalog portrait candidate

Stacked on native trade panels/keycaps (#393); no changes to mechanics or saves.
Each catalog entry has unique native 32×32 four-index art, including the three quest-only items and explicit empty/unavailable slot panels. The selected item name retains its full-width row. Rows 7–10 reserve cols 0–3 for art, col 4 for a gutter, cols 5–19 for exact text. Buy credits use the full row 11 (was 9); local technology moves to row 9. Sell quotes keep their original rows; the 8-digit credit cap fits the 15-cell right column including “After: ”. No extra pages, confirmations, or navigation changes. Existing shared A/B graphical footer retains row 17.

BG bank 0 tiles 192–207 and palette 6 are page-local, footer remains palette 7. One 256-byte upload per changed item; no upload per frame. Art lives in bank 31 beside shared controls and trade panels; check linker/bank budgets before adoption. The checked-in generator validates 15 distinct legal 2bpp panels (3,840 bytes before code/palettes).

Validation: existing controller-driven equipment sale/overview and redraw-latency fixtures, plus explicit portrait-map/palette and rendered-color assertions. Compare 160×144 native baseline and candidate, inspect all normal, empty, rare and blocked states, measure the existing 12-frame browse gate, and inspect Chromatic before merge. Current draft is not evidence of actual ROM acceptance.

Owner feedback: mirror bottom corner brackets vertically, center the shield core and reticle on the 32×32 pixel grid, retain asymmetric directional lighting only where intentional. Generator checks all four mirrored corners and reticle/core symmetry. Full-screen native comparison remains mandatory before merge.
