# Give Legacy dispatch an authored contract layout and clearer information hierarchy

**Type:** presentation enhancement, not broken contract rules. **Suggested priority:** normal polish. Integrated shipping UI on main `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`.

## Observed gap

Legacy dispatch currently has a medium title followed by unframed, widely separated text rows. The honored captain/fact, destination/return leg, deadline/reward and next action have limited visual grouping compared with the newer Career dossier and authored challenge/quest pages. Completed and expired jobs are especially sparse. All tested text and controls fit and the real contracts work; the request is to improve the composition and make the contract's structure quicker to read.

Treat this as one compact dispatch/record view with a clear identity area, route or delivery area, and status/reward/action area. A small authored emblem, divider or page treatment may help; do not add a screen, decorative wait, or mandatory animation.

## Evidence and reproduction

- The audit's `legacy-fixture.ram` was produced by the current dedicated banked core ROM with the real CRC codec. Only the prior captain's accomplishment/history is fixture data. The current shipping ROM performs newspaper purchase, reading, acceptance, travel, delivery, filing and payment through real controls.
- Classic survey: resume → buy the origin newspaper → Select: Legacy Story → Accept; travel to the destination and back, then file the report.
- Paid manifest: use the corresponding `.courier.ram`, follow the same newspaper route, deliver the manifest, return the receipt, and claim payment. A separate real third jump without filing produces Deadline missed / No payment due.
- `comparisons/legacy-polish-native.png` and `comparisons/legacy-polish-2x.png`: Career reference, Classic offer, paid offer, accepted travel, delivery, receipt, payment invitation, completed and expired states.
- Individual originals: `legacy/legacy-newspaper.png`, `legacy/legacy-contract-offer.png`, `legacy/contract-accepted-travel.png`, `legacy/contract-before-delivery.png`, `legacy/contract-receipt.png`, `legacy/contract-before-payment.png`, `legacy/legacy-contract-paid.png`, `legacy/contract-expired.png`.
- Source: `src/achievement_legacy_gb.c:28–63` paid contract rows and `:65–98` identity/Classic survey; the existing bounded row writer is `:16–26`.

## Acceptance criteria

- Keep the complete captain name and disclosed fact distinct from the task. Group destination and return world, time remaining, reward/no-payout rule, phase and actionable next step without losing any current information.
- Handle the denser paid offer and in-progress states as well as completed/expired pages. Deadline missed remains a danger state with No payment due; Classic clearly states no payout; no fulfilled payment is implied early.
- Keep conditional actions exact: Accept only when eligible, Confirm only at the appropriate delivery/filing location, B Back in passive states. Preserve blocked-quest/refuel/return guidance and the correct newspaper versus Quest Log return path.
- No hidden data, new mechanics, reward changes, extra accepted jumps, new page, control or save field. Ordinary browsing must remain passive; delivery/payment remain explicit and exactly once.
- Native evidence must cover Classic offer/accepted/report/complete, paid offer/travel/delivery/receipt/payment/complete/expired, no/unread dispatch entry, full-width names and dense warning variants. Preserve 160×144 legibility, footer ownership, navigation/response budgets, palette cleanup and both integrated clock profiles.

Evidence paths are relative to `build/quality-career/` in `starport-navigation-controls`.
