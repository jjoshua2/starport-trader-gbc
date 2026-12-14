# Align NG+ ranking headings, record hierarchy and loss styling with current career records

**Type:** visual consistency enhancement with a confirmed outcome-color mismatch. **Suggested priority:** normal polish. Integrated shipping UI on main `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`.

## Observed gap

Classic Career Rankings uses the shared medium heading, record spacing/rules and outcome accents. NG+ Rankings is still a thin-heading, flat text block with sparse empty entries. More concretely, **SHIP LOST** is rendered in the ordinary informational role on NG+ while the same recorded outcome uses the danger role on Classic. Native reads confirm all 20 outcome-row attribute cells are `2` (Info) for NG+ and `5` (Danger) for Classic.

Both rankings are otherwise readable and correct. The improvement should make these related record screens share a clear visual hierarchy and consistent outcome meaning while preserving NG+'s extra rule/budget data. Large artwork or animation is unnecessary for this efficient data view.

## Evidence and reproduction

- After a real integrated bonus/challenge retirement, open Records → Right: NG+; compare with the Classic board. Current native evidence includes a 21-point Impossible record, a Hard+ scenario record and a 22-point Impossible+ record.
- For the loss comparison, the audit uses the existing genuine unlocked 21-point terminal fixture, the existing `st_test_terminal_defeat` helper and current codec to create a preterminal contact. The unmodified shipping ROM then executes the lethal round, finishes the career and publishes the NG+ loss. The Classic comparison similarly executes the normal native preterminal fixture. No result or outcome color is patched into emulator memory.
- `comparisons/rankings-polish-native.png` and `comparisons/rankings-polish-2x.png`; focused `comparisons/ranking-loss.png`.
- Individual loss captures: `ng/classic-defeat-ranking.png`, `ng/ng-defeat-ranking.png`; exact attribute evidence in `ng/defeat-ranking-summary.json` and `ng-loss.log`.
- Source: `src/achievement_rank_gb.c:22–36`, especially the thin title at `:23` and binary Moon-versus-Info selection at `:28`. Compare `src/career_ui.c:108–136`, especially the three-way result styling at `:121–122`; roles are declared in `src/ui_colors.h`.

## Acceptance criteria

- Apply the established shared heading/body hierarchy and legible record grouping to NG+ while keeping three records on one screen and making the selected-profile context clear.
- Make loss, retirement and moon victory outcome accents consistent with their established meanings; retain the literal outcome text so color is not the only cue.
- Preserve full 20-character captain names, score formatting, effective level/mode, starting budget, scenario label and day, plus readable empty entries and B Back. Do not add or remove ranking fields, merge Classic and NG+ tables, or change order/scoring.
- Keep navigation passive and selected-player isolation intact. No new screen/button, animation requirement, save format or gameplay change.
- Verify empty/partial/full tables, all three outcomes, Classic bonus, Hard+/scenario and Impossible+ records, full-width values/names, both integrated clocks, and exact Back to the same Classic board. Preserve native 160×144, font/attribute ownership, palette cleanup and response budgets.

Evidence paths are relative to `build/quality-career/` in `starport-navigation-controls`. The isolated audit fixture helper is `ng_defeat_fixture.c`; it changes no shipping source.
