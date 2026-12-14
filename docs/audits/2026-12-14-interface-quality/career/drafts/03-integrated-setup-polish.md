# Bring integrated commander setup and unused-points confirmation up to the current visual standard

**Type:** presentation enhancement, not a gameplay regression. **Suggested priority:** normal polish. Integrated shipping UI, compared with the current ordinary setup and newer Career/briefing screens on main `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`.

## Observed gap

Ordinary New Commander uses an authored sunrise/helmet composition, medium heading, compact gauges, and a clear ready/unspent area. Integrated New Commander still uses the older pale full-screen text layout, a thin title, alternating full text/gauge rows, and tightly stacked control lines. The unused-skill-points confirmation returns to the same pale text-led layout. These screens are functional and their extra budget/rule controls are intentional; the visual quality and hierarchy lag the current creation and narrative screens.

Improve this pair as one coherent setup flow. The expanded editor must retain its greater information density; simply placing the ordinary six-row illustration on top would remove necessary content.

## Evidence and reproduction

- Open integrated Career Menu → Select: Commander with an empty profile for the 20-point editor.
- With the native prior-victory fixture, open the same editor to see optional 21-point allocation, rules and level guide. Select Impossible+ in the two-win profile to see the 22-point fixed-level state. Press A with unused points for the explicit Continue/Edit confirmation; Classic Impossible with exactly 20 points adds the Purist explanation.
- `comparisons/setup-polish-native.png` and `comparisons/setup-polish-2x.png` include ordinary setup, integrated 20-point setup, optional bonus budget, the dense rule/22-point state, ordinary unused points, and the Purist variant.
- Individual originals: `opening/{ordinary,integrated}-setup.png`, `ng/ng-optional.png`, `ng/ng-impossible-plus-full.png`, `ng/ng-unused-confirm.png`, `ng/ng-purist-confirm.png`.
- Source: integrated renderer `src/commander_setup.c:64–208`; ordinary authored counterpart begins `:211` with its draw at `:298`; unused-points page `src/main_render.c:368–387`. `src/commander_setup.c:100–116` owns its current action caps and footer palette.

## Acceptance criteria

- Use an authored, compact composition with the established heading/body hierarchy, legible selection and gauge contrast, and coherent warning/action areas across the editor and its unused-points confirmation. Illustration or an insignia is welcome where it fits; do not require a large mural or extra page.
- Preserve the full captain name, four skills and values, total/used/remaining point evidence, rule and effective/fixed level, unlock guidance, skill help, and the existing Select name/level-guide behavior.
- Keep all 20–25-point and scenario/charter eligibility behavior, Classic and NG+ ranking rules, under-allocation blocking, optional bonus points, explicit unused count, Purist condition, and replacement confirmation unchanged.
- Preserve A Review/Confirm/Continue, B Back/Edit priority, held-Start protection, and cancellation with no draft/save mutation. Do not silently spend points or change a selected rule.
- Validate initial, incomplete, optional-bonus, fully allocated, locked guide, fixed-level challenge, unused-point and Purist states at 160×144. Compare full entry with partial cursor/point updates and preserve response budgets, font/tile ownership, bank boundaries and SRAM behavior in both integrated clock policies. Ordinary setup remains a quality reference.

This request is based on an explicit current visual comparison; it does not classify efficient static data screens as defects. Evidence paths are relative to `build/quality-career/`.
