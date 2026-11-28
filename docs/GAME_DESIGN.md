# Space Trader: Chromatic Edition — Balance-first adaptation

## Core principle

**Recreate the original Palm OS Space Trader 1.2.2 game mechanics first.**
The user enjoyed the original: do not rebalance or redesign it merely to make the port look modern. Modernize *presentation and controls* for the 160x144 Game Boy Color / ModRetro Chromatic display, and make only narrowly defined content edits for a child-friendly theme.

Gameplay fidelity and graphical fidelity are separate: the UI can be redesigned while algorithms stay the same.

## Changes approved for first version

| Original item | First-port item | Change |
|---|---|---|
| Water | Water | none |
| Furs | Furs | **keep** |
| Food | Food | none |
| Ore | Ore | none |
| Games | Games | none |
| Firearms | Blasters | display name / new fictional pixel art only |
| Medicine | Medicine | none |
| Machines | Machines | none |
| Narcotics | Alien Crystals | display name / text/theme only; keep contraband risk |
| Robots | Robots | none |

The user also likes the setting possibilities of **neural implants** and **genetic modifications**. They are possible *alternate thematic labels* for the ninth good, not additional commodities in version one. Do not create new goods or alter prices based on their names.

These two renames must **not** change any underlying numerical properties: base price, tech-level requirement or adjustment, price variance, availability, random distribution, market event/status, legal restrictions, cargo capacity, encounter chances, police consequences, or scoring. Keep all original good indices/constants internally if needed to minimize risky changes, changing only localized strings and art; e.g. maintain index 8 if it is the original NARCOTICS good.

## Original mechanics to preserve

- Original five difficulty settings and settings-dependent gameplay; **do not** add new forgiving Explorer mode for v1.
- Original 120-system generation, names, coordinates, politics, local resource conditions, supply, demand, random generator, and trade price calculations.
- Original ship types, equipment, fuel, cargo constraints, skills, encounters, quests, upgrades and victory conditions, except narrow text/content adaptations where needed.
- Original chance-based pirate, police, and merchant encounters, escape/fight/trade options, risks and consequences. Non-graphic presentation and dialogue is acceptable, but no easier encounter odds or combat damage by default.
- Original economic volatility and uncertainty. Avoid guaranteed-profit route suggestions, directional price predictions, auto-profit widgets, and unsolicited bargain indicators.
- Original newspaper/news mechanics and headlines where age appropriate. **Do not add a new market-forecast system.** If an original headline hints at economic activity, retain its approximate information level rather than revealing exact future prices.
- Save/load and high scores adapted to persistent cartridge SRAM, without changing game decisions.

## Child-friendly content boundary

Keep pirates, space combat, illegality, smuggling, customs inspections, fines, and confiscation. Present conflict without gore or exploitation. No slavery, prostitution/sexual content, trafficking, or realistic drug trade. If the original UI text, stories, missions or Palm resource databases contain these subjects, replace the **particular string/scene**, preferably without changing mission rewards, mechanics or progression. Do an actual text + resource audit before claiming the old game contained any specific content.

For example, make Alien Crystals a restricted resource on planets that originally banned narcotics. Do not alter whether it is profitable, abundant, seized by police, or legal in a particular system; keep these rules until a later deliberate balancing phase.

## Controls and visuals (designed, not original)

- Chromatic / GBC display is 160x144, so redraw the Palm 160x160 touch layout as legible tile screens with distinct planet art, animated ship sprites and colorful scenery. Original in-game art is separately copyrighted; new pixel art avoids that issue.
- D-pad: navigate lists/map; left/right alter quantity in a modal dialog.
- A: select/confirm. B: back/cancel (never unexpectedly sells a commodity).
- START: game menu/pause/save. SELECT: context/tab/information toggle.
- Keep prices, stock, credits, cargo, current world, available fuel, encounter risk visible or accessible. Don't expose hidden price forecasts.
- Clear, optional quantity picker (1, 5, 10, max) as a *UI convenience*; same underlying original buy/sell transaction limits and outcomes.
- Colors should aid navigation/identity, not mark guaranteed profitable arbitrage.

## Port work plan and acceptance gates

1. Archive unchanged Palm 1.2.2 source and game binaries; preserve original GPL notices; log source commit/hash.
2. Extract portable C logic from original and write deterministic tests using original seeds or recorded golden examples for world generation, market prices, inventory, fuel, encounters and difficulty settings.
3. Implement GBC-specific palette/tile/sprite artwork, controller menus and safe save/load without altering core rules.
4. First playable: title, market, navigation, warp, encounter, SRAM save, then expand to all original systems, ships, quests, endings.
5. Compare randomized seeds/runs between a reference implementation and the port; debug discrepancies before considering rebalance.
6. Only after faithful mechanics play well, consider separate optional features or design tweaks with user approval.

## Scope and current status

The included `src/` is a **tiny placeholder trading-only prototype**, not the extracted original game engine. It uses original commodity names and a few original baseline parameters, but **its temporary worlds and price algorithm do not match original Space Trader**. It has not been built as a GBC ROM in this environment. This document specifies what the complete port should preserve; it does **not** imply that it has already been implemented.

Use GBDK-2020 (C) and banked cartridge ROM/RAM on compatible GBC hardware. Original derived GPL code must keep appropriate license attribution/source distribution. Don't reuse Alexander Lawrence's original in-game art without separate permission; the original README asks port authors to contact Pieter Spronck.