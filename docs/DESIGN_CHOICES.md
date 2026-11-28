# UI and art directions for the eventual complete Chromatic port

## What has and hasn't been done

The images in `ui/` are **actual pixel-resolution (160x144) design mockups**, not screenshots from a Game Boy or emulator, not prebuilt tile maps, and not the original Palm graphics. They show 3 possible art directions across 4 main screens, plus 4x pixel-perfect previews. `ui/all-themes-contact-sheet.png` compares all 12 screens. Regenerate with `python tools/render_ui_mockups.py` (requires Pillow).

This package also includes the same **incomplete** portable market code previously supplied in v0.2; no new GBC ROM, no running game, and no claim of optimized or finished UI implementation. The repository does not yet contain the full original game engine. `make test` is a host test, not hardware verification.

### Choice A — Classic menus
Cream background, clear focused selectors, compact price/stock lists. Recommended for the trading screens, shipyard, loans, and commander stats.

### Choice B — Cinematic pixel adventure
Bright planets and richer ship scenes, on a dark backdrop. Recommended for planetary arrival screens, title, and combat portraits. Real tile budgets and readable menu layout must be validated once implemented.

### Choice C — Navigator terminal
Teal tactical ship-computer style with sparse wireframes. Recommended for the galaxy map, route information, and ship-system screens; may be less comfortable for extended market sessions.

### Default proposed combination (if user does not select one)
**Classic menus + Cinematic planet/ship illustrations + Navigator-inspired galaxy map**. This is a visual theme only. It must never alter market pricing, cargo availability, world-gen, police/pirate encounter probabilities, ship stats, mission mechanics, or five original difficulty settings.

## Physical Game Boy Color constraints

- Screen: 160x144 px, grid 20x18 of 8x8 background tiles; text can't be a high-res scaled picture.
- Plan for scrolling/pagination: at most ~5 visible market rows if we keep status + footer. The imagegen concept reference's 10-row table alongside a ship illustration is *not* an accurate native 160x144 layout.
- 8 background palettes × 4 colors and 8 sprite palettes × 4 colors; each 8x8 tile uses 4 colors from a single palette. Hardware supports a larger color selection, but images must be converted, not just resized.
- Use background tile reuse for panels and labels; reserve sprite OAM for cursor, ships in flight, VFX; don't create full-screen unique sprite paintings.
- Avoid animation or RGB work that causes excessive tile transfers per frame. Compose images out of legal 8x8 tile/palette assets with ROM banking.
- Controls: D-pad navigation, A confirm/transaction, B back/cancel, START game/save menu, SELECT switch tabs/context. Adjust quantity with D-pad, show maximum.
- Test all 120 systems, 10 original goods, original difficulty settings, ship and weapon upgrades, trade restrictions, police/pirate/trader encounters, special missions, endings, highscores, actual battery-backed save/load, and hardware cart type.

## Scope lock

v1 is a port of original Space Trader 1.2.2 gameplay as closely as possible, only item renames `Firearms -> Blasters`, `Narcotics -> Alien Crystals`. Keep `Furs`. Do **not** add new story/news/profit hint features or silently re-balance values. Replace or re-author art, as original in-game artwork has separate copyright.

## Quality bar for calling the port finished

1. GBDK-2020 source builds to a Game Boy Color ROM with no compiler or linker errors.
2. Full start-to-end play session works in an emulator, with correct input & legible rendering and no soft locks.
3. Verify substantial original gameplay and economy against Palm 1.2.2 outcomes and source, including edge cases.
4. Verify cartridge saves persist across power cycles, with checksums/versioning, on the intended flash cartridge.
5. Test on an actual ModRetro Chromatic and at least one emulator; fix hardware-only issues.
6. Publish full GPL-compliant source and add attribution; use newly created/purchased-permission pixel art.

**No claim of optimization can be made before the above measurements and running hardware tests.**