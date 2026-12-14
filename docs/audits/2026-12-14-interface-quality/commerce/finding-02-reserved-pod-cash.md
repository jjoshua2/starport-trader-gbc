# Coverage: show spendable cash when fee reserves block a pod purchase

**Priority:** P2 · usability / financial disclosure. **Current source:** `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`.

## Observed problem

With fee reservation enabled, Coverage can show `Pod cost: 2000 cr`, `Cash: 2023`, and `NOT ENOUGH CREDITS` together. The refusal is economically correct: the fixture has 24 credits of next-warp wages reserved, leaving 1,999 spendable. The page does not show the reservation or spendable balance, so the numbers appear contradictory.

The neighboring exact-threshold fixture has 2,024 total credits, reserves the same 24, and correctly offers Install pod. A player should be able to understand that difference on the purchase page.

## Reproduction and evidence

1. Load planner fixture `--service-ui-pod-reserve-below` with the current ordinary production ROM.
2. Open BANK, then Right for Coverage.
3. Observe the 2,000-credit cost, 2,023-credit Cash line, immediate insufficient-credit message, and absent A action.
4. Deliberately press A. It remains refused, without changing game/RNG or any SRAM bank.
5. Compare `--service-ui-pod-reserve-exact`: cash 2,024, same 24-credit reserve, and available Install pod action.

- Comparison: `finding-02-reserved-pod-cash.png`.
- Native PNGs: `availability/pod-reserve-below/entry.png`, `refused.png`, `reopened.png`; `availability/pod-reserve-exact/entry.png`, `accepted.png`.
- The existing `emulator_service_availability.py` cases passed actual refused/accepted actions and complete state/save checks.

## Source anchors

- `src/bank_ui.c:227–264`: computes correct pod eligibility, then prints raw `g->credits` as Cash and a generic insufficient-credit message.
- `src/recovery.c:31–45`: both eligibility and actual purchase use `st_game_spendable`.
- `src/game.c:301–309`: with reservation enabled, spendable is credits minus next service costs, clamped at zero.

## Acceptance

- When a reserve changes affordability, show either spendable cash and the reserved amount or equally explicit concise guidance. Cost, available money and the reason for refusal must agree visibly.
- Preserve pod/recovery/policy terms, the 20-column layout, readable status, and circular footer. No added confirmation or mandatory modal.
- Keep reserve protection and shared read-only eligibility/transaction rules unchanged; do not make the purchase consume reserved funds.
- Cover reserve off/on, below/exact threshold, zero spendable and ordinary lack of cash in native tests. Ineligible A must preserve the whole game/RNG and four SRAM banks.
- Scope this issue to the demonstrated Coverage pod screen. Other purchase screens should only be added if independently reproduced; this audit does not assert that they share the same presentation gap.
