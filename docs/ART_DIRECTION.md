# Starport Trader — v1 art direction

**Goal:** an original, polished late-generation Game Boy Color science-fiction game, with the craft of *The Legend of Zelda: Oracle of Ages / Oracle of Seasons* (2001) as the quality bar. This is a reference for visual hierarchy, purposeful color ramps, readable tiny silhouettes, environmental variety, animation and consistent interaction; never copy Nintendo art, maps, characters, music, or UI designs. Keep Starport Trader's own visual identity and the original Space Trader corrected-edition gameplay.

## Design language

- Work on the actual **160×144** screen, with the original 20×18 console grid where text needs it. Review at native size first; enlarged nearest-neighbor images are diagnostic only. Avoid antialiasing, interpolated gradients, tiny illegible text and decorative information overload.
- Make each screen feel authored: a clear dominant focal point, deliberate negative space, dark edge/shadow + midtone + highlight on sprites and tiles, repeatable panel corners and fine dividers, coherent light direction, strong silhouettes and material contrast. Reuse well-crafted tiles rather than decorating every blank space. Keep actual data, names, numbers and controls readable.
- Classic: warm off-white paper and dark ink, deep navy/teal mode headers, small distinctive commodity/equipment icons. Navigator: deep blue-black space, crisp instrument lines, cyan/white telemetry and small luminous markers. Cinematic: layered dark-to-lit landscapes and ship silhouettes, distinctive local palettes, purposeful movement.
- Ship condition gauges share `condition_gauge.h`: 40×4 pixels with two-pixel fill and vertical breathing room. Combat HULL/SHLD and dock F/H use the same native artwork and ramps: green at ≥75%, yellow/amber between quarters, red at ≤25%; a missing shield is neutral gray, an installed drained shield red. Fill length and exact values reinforce color. Display thresholds never change combat stop policy or mechanics.
- Wide combat animates an attempted outgoing shot and observed return shot in the gap between the ships, followed by actual absorption/damage cues within the existing reveal interval. Opponent arcs are temporary neutral effects only on observed absorption; no hidden charge or equipment readout. Reduced motion displays the same revealed impact statically.
- Consistent colors have consistent meanings: teal/blue for information/focus, green for confirmed success or actual gain, amber for caution, red for actual loss, critical status or disclosed restrictions, gold for known quest/victory. Text, shape, numeric gauge or icon must reinforce meaning. Never rely on red/green distinction alone or use green as an instruction to buy a commodity.
- Atmosphere is allowed; mechanical leaks are not. Local visible event associations may use red prices + ! and named events (#179). No hidden resources, remote market status or future prices. The two Navigator views are route/quest and all eight publicly inspectable tech levels; no extra government groupings or automatic route solver. Retain known-quest markers, exact selected data and manual planning.
- Animate deliberate feedback: engine thrust, shield absorption, actual damage, arriving scenery, victory or escape. Never reveal or animate an uncommitted combat result. Motion should not delay routine menus; respect the existing reduced-motion setting and stop/boost behavior. Avoid strong flashes.

## Screen density and composition

The owner reviewed the first native screenshots: the planetary arrival art is promising, but menu-heavy screens still look early-alpha. Use the arrival scene as an internal art benchmark; use Pokémon's compact battle panels and framed dialogue, alongside Oracle's layered scenery, as composition references only. The intended interface is predominantly deep navy/charcoal with warm light text. Do not equate more colored text with better art.

The December 1 owner direction in #187/#192 supersedes decorated dashboard and small inset layouts. Separate three screen families: illustrated interactive locations (the environment is the primary composition; use sparse, locally placed destination signs), framed narrative/dialogue (original sci-fi border and readable text, #279), and efficient instruments/data (no extra pages or presses merely to show art). Static scenery stays with reduced motion. Never require a decorative entrance movie or spend confirmation merely for visual variety.

- Landed spaceport: start with one actual-ROM art-first T7 terminal and owner review, then establish eight individually recognizable technology identities. The merged #273 panorama is an interim fallback, not accepted composition. Keep six actions, original selection order, L/R direct Market/Map, START save, SELECT report, B title, exact public HUD fields and disclosed notices. Reserve the actual owned hull berth. Composite compact legible glyphs onto the environment with only a one-pixel dark outline, no opaque rectangular label panels. Tiny arrow and gold focus identify selection; leave underlying scenery visible and never reupload it on cursor movement. Preserve ordinary 12-frame and stricter cursor/resume gates. No rollout to other technologies until the prototype is visually accepted.
- High frequency: market keeps ten visible commodities and fast navigation; map keeps two views and manual route planning.
- Medium frequency: ship catalog gets one large art-first showroom panel per hull, compact primary specifications and price, optional details, and the existing explicit trade confirmation. Avoid repeated mandatory animations and keep held browsing responsive.
- Safe arrival: retain existing optional quoted maintenance only when actually docked; B skips without spending, A freshly confirms a displayed quote, and auto-service shows actual results instead of repeated prompts. Do not introduce compulsory landing animation, entrance screens or forced purchase prompts. No new automatic purchases beyond the existing cash-protected preferences.
- Rare events, boss introductions and endings: substantial original illustrations and brief skippable animation; retain every choice, cost, warning and outcome. Combat artwork/impact effects stay within the established reveal/stop cadence.

## Hardware and palette contracts

Native CGB background tiles have 2bpp pixels and one of eight four-entry BG palettes. Sprite tiles have eight OBJ palette choices, with transparent pixel zero. Use palettes as a screen-local resource, not a global flat tint. Existing ownership contracts are authoritative until changed with tests:

| Screen | Palette ownership / direction |
| --- | --- |
| Text-only Classic/Navigator | BG 0 base text; shared BG 1–5 semantic accents via ui_colors; claim cleanup before another screen |
| Market | BG 0 base, 1 mode/selection, 2–6 commodity icon art, 7 status/local event/profit; preserve icon palette and exact partial updates |
| Navigation | BG 0 base, 1–7 chart and legend; TECH uses four hues × two shades and gray mixed cells, plus distinct quest/wormhole priority |
| Cinematic | BG mural and contact HUD ownership as in cinematic.c; OBJ ship/faction/effect palettes; do not overwrite active art or gauge slots |
| Shipyard/dock | Consult hangar/service UI ownership; keep ship silhouette and condition colors coherent with combat |

Do not introduce unaccounted VRAM tile ranges, persistent WRAM buffers or large fixed-ROM helpers. Verify actual linker capacity, VBK restoration, sprite scanline limits, and palette attribute cleanup between pages. Combat rollback WRAM bank 2 remains reserved. Keep cursor and quantity edits on partial paths. Aim for ordinary interactions within 12 frames (~200 ms); keep existing stricter gates where present and report regressions even if a broad test still passes. Keep fast/medium/slow combat cadence and save policies unchanged. No new RNG draws, fees, difficulty changes or save fields for art alone.

## Work packages

- #184 Navigator and destination instruments: two views, not more symbols.
- #185 Market/trade: ten goods on one screen, crafted icons and clear actual sale/local event feedback.
- #186 Combat: actual revealed impacts and explosions, no false hits, no cadence regression.
- #187 Spaceports: original environmental variants and atmospheric depth, no hidden-information palette clues.
- #188 Shipyard: coherent equipment/ship art, precise service/price indications.
- #189 News/quests/events: visual identity without sacrificing headlines, mission details or pagination.
- #190 Career/title/endings: distinct family slots, long names, all results, gold victory/red defeat/neutral retirement.
- #191 Help/settings/crew: consistent control glyphs, visible selections, enabled/disabled and contextual feedback.
- #192 Visual acceptance: coordinated atlas/manual review, #156/#171 remain umbrella trackers and #1 final v1 release gate.

## Evidence and acceptance

Every checked-in generated art header must identify its generator in its opening comment (for example `scripts/generate_hangar_tiles.py`). `python scripts/verify_generated_art.py` runs the Python/Node tile generators in isolated copies, deletes each declared output before generation, and checks that the entire resulting `src`/`scripts` tree is byte-identical. CI runs it before emulator testing, using Python 3.12/Pillow 13.0.0 and the runner's Node.js. Include all editable sources; a missing, stale or undeclared generated output is a failure, not an excuse to skip verification. Inline hand-authored tiles remain directly reviewable C source.

Each visual PR should describe the changed screen states, include actual emulator captures before/after where available, and add or extend relevant controller tests. The normal CI produces **starport-trader-visual-atlas** (1× and 3× nearest-neighbor pages plus a manifest containing the tested source commit and ROM hash); it also retains individual PNGs and tested ROM/source. The atlas is assembled from actual emulator outputs, never external concept art. If a capture isn't native size the manifest flags it rather than silently substituting it. A green atlas generation check is not a visual-quality verdict.

Review every major screen at 1× and enlarged: title, setup/naming, save slots and restart, hub/service, both market tabs/quantity, both map views/warp/average, bank/coverage, shipyard/gear, port report, newspaper, special events/quest pages, help/settings/crew, combat/pauses/recovery, and all three endings/rankings. Check edge states (full-width text/values, debt, no stock, local event, no routes, overlapping worlds, low hull, empty shield, selected/disabled). Keep gaps in actual coverage explicit. Review animated sequences and reduced-motion alternatives separately; still screenshots cannot prove animation quality. Final human review includes color contrast on physical Chromatic, exact candidate hash and the physical save/power-cycle procedure. No visual issue should be closed solely from mockups or automated assertions.

### Required capture evidence

The standard ROM workflow also captures the actual credits, generated/custom name editors, manual service quote, exact borrow/repay amount dialogs and four blocked-market states. `verify_visual_evidence.py` requires ten screen groups, rejects missing/duplicate/non-native or misidentified raw PNGs, checks the pixel-identical native and nearest-neighbor atlas cells, and independently compares the exact linked-bank report with its map and ROM hash. The final acceptance workflow downloads the original captures, atlas and linker evidence from the same build and repeats the verification; its record includes the evidence and bank-budget JSON. A verified capture inventory still does not establish that the visuals are attractive, all possible states were exercised, or the physical cartridge passed. When a reviewed visual change intentionally renames a capture, update the inventory explicitly, not by weakening or skipping the gate.

## Arrival architectural language

Owner-approved staged approach (#187/#266): T0–1 frontier, T2–3 masonry trade town, T4–5 industrial freight port, T6–7 advanced orbital terminal. Four authored full murals initially; five small, integrated entrance treatments (neutral, commercial, ceremonial, security, research) selected solely from the already-public government index. They are visual fiction, not flags, threat or resource/stock indicators. Actual local market tech and politics are the only game metadata used; no RNG or save fields. Share each tier's native raw scenery patterns with a small per-accent tile set, keeping any selected scene below 224 BG tiles and the moving ship's VRAM range. This four-tier approach is for the optional approach sequence only; persistent landed locations require all eight distinct technology identities. Distinct art can be expanded later after native visual review; do not generate every tech/government cross-product just to fill ROM. Preserve the existing approach duration, skip and reduced-motion policy.

- Captain registry (#190): dark, warm-text name picker with separate active-column and retained-selection accents; same-mode edits update only markers, selected column, name preview or custom caret/letter. Keep all five names per column, 20-character custom names, duplicate warning and existing cancel/accept controls. Actual ROM tests must verify selection attributes, exact reversible redraw pixels, no save changes on cancel and measured normal-speed cursor latency.

- Installed equipment (#188): dark instrument overview, right-aligned fitted/physical slot counts for each category, full original names, muted unavailable rows (usable empty slots retain normal contrast), explicit numeric charge/hull/fuel colored by the existing quarter/half condition thresholds. No extra actions or gear/price changes. Verify Gnat and full rare-gear loadouts, depleted charge, exact return pixels and no SRAM mutation with the existing real-ROM crew/equipment tests.
