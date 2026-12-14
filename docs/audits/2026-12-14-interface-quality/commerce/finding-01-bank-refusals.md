# Bank: explain the actual blocked loan or repayment action

**Priority:** P2 · usability / feedback. **Current source:** `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`.

## Observed problem

The bank hall displays the same red `NO FUNDS / LIMIT` receipt for four different conditions: nothing to repay, no cash to repay an existing debt, the credit balance cap, and no remaining borrowing allowance. The Up/Down amount-editor entry paths produce the same generic refusal when their legal maximum is zero. The hall retains its advertised quick actions, so the player has to infer why the requested action did not happen.

This is most visibly wrong at zero debt: the example has 1,000 credits and no debt, yet Select produces `NO FUNDS / LIMIT`. No money is missing. The native service panel already demonstrates more specific feedback without another modal.

## Reproduction and evidence

Use the current ordinary ROM and current-codec planner fixtures; all steps below are real controller input:

| Fixture / starting state | Inputs after opening BANK | Observed result |
| --- | --- | --- |
| `--compact-stock`: cash 1,000; debt 0 | Select; Down | Same generic refusal for both quick repay and repayment-editor entry |
| `--voyage-fee-blocked`: cash 49; debt 100 | Select pays 49; wait for the legitimate save; Select; Down | Cash 0/debt 51; generic refusal for both repayment paths |
| `--service-rich`: cash 99,999,999; debt 0 | A; Up | Generic refusal despite no debt or loan-limit explanation; credit balance is capped |
| `--departure-debt`: cash 20,000; debt 100,501; available loan 0 | A; Up | Generic refusal for exhausted borrowing allowance; credit balance is not capped |

The last fixture isolates the loan limit from the credit cap. `--bank-ledger-large` was also captured, but has both restrictions and is not used to establish which one applies.

- Comparison: `finding-01-bank-refusals.png` (native screenshots, labels outside each frame).
- Native examples: `finance-service/bank-no-debt/02-repay-with-no-debt.png`, `finance-service/bank-no-cash/04-repay-with-no-cash.png`, `finance-service/bank-credit-cap/02-refused-quick-loan.png`, `finance-service/bank-loan-limit/02-quick-loan.png`, and each corresponding editor-refusal PNG.
- Full game/RNG and four-bank SRAM hashes remain identical before/after each refused action in the corresponding `record.json`. The earlier real 49-credit repayment legitimately changes state and eventually saves; comparison begins after that save settles.

## Source anchors

- `src/main.c:1000–1008`: all failed editor entries and zero-valued quick transactions collapse to feedback 3.
- `src/bank_ui.c:143–160`, `181–194`: full and partial hall rendering turn feedback 3 into the same generic text.
- `src/game.c:280–298`: credit-cap and loan/repayment rules remain correct.
- `src/bank_ui.c`: current zero-limit editor-entry behavior (keep the existing transaction rules).

## Acceptance

- Explain no debt, no cash, no borrowing allowance and credit-cap refusal separately, with short truthful text appropriate to the attempted action.
- Apply the same explanation to quick A/Select and blocked Up/Down amount-editor entry. The explanation must not require another dismissal.
- Preserve quick transactions of up to 500, exact amount editing, step/max/zero behavior, cancellation, art, hall rails and all current availability rules.
- Keep the hall's existing inline control arrangement; change or qualify unavailable prompts only when it improves clarity without hiding valid shortcuts.
- Verify ordinary and integrated native screens for all four isolated causes and complete game/RNG/four-bank-SRAM invariance on refusal. Preserve partial ledger refresh performance and bank budgets.
- A partial payment receipt may state the actual amount rather than implying the whole debt was cleared; this is an optional improvement within the same receipt work, not evidence of incorrect repayment arithmetic.
