# Current commerce and navigation quality audit

## Result

Three concrete issues are ready for root deduplication/publication: action-specific bank refusals (P2), Coverage fee-reserve disclosure (P2), and the shipping Market's split literal/circular action footer (P3). The findings are based on actual native images and controller behavior. No production source was changed and no GitHub issue was created by this audit agent.

The bank artwork itself is already strong. There is no separate request to redraw it or to add animation to an instrument page. The newer quantity, showroom, gear-management and effective-personnel-preview screens provide useful examples of hierarchy and accurate availability feedback.

## Provenance

Audited source: `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`, tree `87699ebefb9699098d60effe9f9daf5c6cd28dd7`, worktree branch `audit/commerce-navigation-0cf671b`.

Reused verified production ROMs originally built at `e5c6cd0de2e00dae35675ef134693c9c464dbcf2`. A direct git comparison of `src`, `tests` and `Makefile` between that commit and audited main is empty. The original bank reports correctly retain their original build commit; this report does not mislabel them as newly built binaries.

| Profile | Artifact | SHA256 |
| --- | --- | --- |
| Ordinary, always double speed | `/workspace/scratch/a1f8739fcd72/starport-trader-gbc/build/controls-ordinary.gbc` | `64bacb48863a565b2a6040e726296fc693cca3422e857cbe44e250cf15704e40` |
| Integrated, always double speed | `/workspace/scratch/a1f8739fcd72/starport-navigation-controls/build/controls-integrated.gbc` | `1b70050f3fcc9d79a868812371a590c54e2f4f0bb9b7277603582bb9815e268c` |

Matching planners are `career-replay-planner` and `achievement-quest-planner` in those respective build directories. Python is `/workspace/scratch/b7b3c668f321/emulator/bin/python`; every run uses `ST_TEST_ALWAYS_DOUBLE_SPEED=1` and production story decoding (`configure(10, True)`). Initial scenarios use current-codec planner save fixtures; subsequent actions use actual ROM controllers. No production RAM/ROM patch is used by the new audit capture scripts.

## Coverage ledger

All native images in the table were visually reviewed, through the compact contact sheets and individual image inspection where needed. The original 160×144 PNGs remain intact. There are 397 native images, 37 general contact sheets, three focused finding sheets and one initial commerce comparison. `image-manifest.json` supplies every image path, dimensions and SHA256. `sheets/index.json` maps each general sheet to its original images. The three added isolated-loan-limit PNGs were viewed individually after the general sheets were generated.

| Family | Actual states / interactions inspected | Profile | Native images / evidence |
| --- | --- | --- | --- |
| Quantity | All ten goods in Buy and Sell; exact cost/basis/profit; portraits, full names and contraband warnings; actual +/- update and Cancel return | Ordinary |20 in `panels/quantity/`; `panels.log` |
| Market / Profit | Ordinary Buy/Sell; ten-row historical profit view, small positive/negative margins, empty cargo/missing quote; sale and post-sale view; Dump/Max/Cancel; deliberate unavailable A | Ordinary |8 in `panels/profit/`,7 in `final-states/market/`; `profit.log`, `final-states/summary.json` |
| Bank hall / amount | Zero debt, no cash with remaining debt, credit cap, isolated loan limit, combined large ledger; quick borrow/repay; zero-limit editor refusal; borrow/repay amount, step/max/zero/cancel | Ordinary |27 bank images within `finance-service/`; corresponding `record.json` game/SRAM hashes |
| Coverage / policy | No pod; below/exact purchase; technology refusal; reserve below/exact threshold; installed uninsured, insured, ended policy, return to bank; actual refused/accepted A | Ordinary |5 policy images in `finance-service/coverage-policy/` plus pod cases in `availability/`; availability log |
| Service / Shipyard | Both/fuel/repair choices; partial service with resulting fuel/hull/cash; full/rich/zero-cash states; repeat/no-op; B cancellation/return; direct Shipyard fuel/repair selections, service shortcut | Ordinary |52 service images in `finance-service/`; all visible records and underlying state hashes |
| Showroom | All ten purchasable hulls in specification and comparison modes; clean and indebted/tribble-cut states, current hull, insufficient cash, refund/delta presentation | Ordinary |40 in `showroom/`; `rows.json` |
| Ship trade | Ordinary empty/cargo trades; mixed rare gear keep/sell; no-fit forced sale; credit-cap/zero refund; displayed confirmation, committed result, restored loadout and cold resume | Ordinary |40 in `ship-trade/`; six cases, `summary.json` |
| Buy/sell equipment and fitted gear | All catalog categories/items; full and partial loadouts; rare/empty/unavailable slots, shield charge, exact refunds/after cash, cargo-bay restriction; fitted overview | Ordinary |38 catalog/sale images +3 loadout images in `panels/` |
| Manage / confirmation | Upgrade loop, nested fitted overview, first sellable slot, sale cancellation, deliberate fresh purchase after sale; cargo/funds/debt/no-capacity restrictions | Ordinary |18 in `manage/`; seven cases, `summary.json` |
| Personnel | Named and zero-cash hire, full/contract/Jarek/Wild berth blockers, absent local hire, Zeethibal, strong existing crew, equipment/difficulty and effective-skill cap, actual hire/dismiss and cold-resume stats | Integrated plus ordinary eligibility cases |53 in `personnel-integrated/`; eight cases; crew cases within 32-image `availability/` family |
| Retained role contracts | Shipyard entry, occupied Pilot, three vacant roles, inactive A on vacant role, actual final dismissal and removal of Crew menu | Ordinary |7 in `final-states/contracts/`; `final-states/summary.json` |
| Galaxy / Tech / Local | Normal and tracked quest routes, cursor movement, native Local names/reticle/range, early/ready entries, zero-route guidance, zero-fuel wormhole, singularity and integrated Explore/network mode | Integrated |42 in `navigation/`; six cases, `report.json` with control/state/cadence checks |
| Route / Average Prices | Ordinary/quest/wormhole/singularity review, costs/debt/refusal guidance, exact Back return; estimated prices and local-buy comparison, below-average stars, toggle round trip | Integrated and ordinary |Review images within 42 navigation captures ; 5 in `final-states/average/` |

The ledger enumerates viewed states rather than claiming every procedural galaxy, market-event permutation or save value was exhaustively generated. Orbital quantity/encounter variants and Quest Log's empty-objective picker belong to the other audit owners; they are not being silently counted as commerce captures here.

## Findings and publication assets

| Rank | Finding draft | Compact comparison | Principal native evidence |
| --- | --- | --- | --- |
| P2 | `finding-01-bank-refusals.md` | `finding-01-bank-refusals.png` | `finance-service/bank-no-debt/02-repay-with-no-debt.png`; `bank-no-cash/04-repay-with-no-cash.png`; `bank-credit-cap/02-refused-quick-loan.png`; `bank-loan-limit/02-quick-loan.png` |
| P2 | `finding-02-reserved-pod-cash.md` | `finding-02-reserved-pod-cash.png` | `availability/pod-reserve-below/{entry,refused}.png`; `availability/pod-reserve-exact/entry.png` |
| P3 | `finding-03-market-footer.md` | `finding-03-market-footer.png` | `final-states/market/{01-buy,02-sell}.png`; `panels/profit/profit-water.png`; `panels/quantity/trade-panel-buy-05.png` |

Each draft contains reproduction, source anchors, observed evidence and acceptance criteria. Root should replace local evidence references with the published audit-branch image URLs when filing.

## Intentional differences and rejected suspicions

- The bank's inline quick controls and dense amount-editor `SEL` are established measured-layout exceptions. They do not justify a separate art or global abbreviation issue.
- Canonical thin body, medium structural headings, uppercase modes/status and proper-case world/item names remain readable in the inspected screens. Dense `SEL`, `L/R`, `Up/Dn` can remain where needed.
- Showroom illustration/spec and comparison views, rare-gear trade disclosure, quantity's light total panel, and service/personnel meters use different layouts for different information. They do not need one identical frame or decorative animation.
- Unavailable equipment/empty slots, no-capacity Manage, fully serviced ship and zero-route map correctly omit or qualify actions. These are deliberate restrictions, not missing controls.
- Local's apparent label clipping in a tightly joined contact sheet was disproved by individual native inspection and collision-checked source placement. Japori is complete inside the chart. No issue.
- Average Prices are explicitly estimates and the star marks below-average local buys. No claim of known future remote sale prices is made.
- The bankroll-reserve refusal is correct gameplay. Its missing explanation is the issue; no economic-rule change is requested.
- Zero-debt repayment, zero-loan borrowing and unavailable Market A leave game/save state unchanged. No hidden mutation was found in these audited refusals.
- The retained-role screen's vacant selection has no A action and actual A is harmless; final dismissal returns to Shipyard and removes the obsolete entry.
- No animation-only issue is proposed for bank ledgers, market tables, loadout lists or comparison instruments. Their information is useful as a stable view.

## Reproduction tooling / validation notes

Existing capture gates used: `emulator_trade_panel_review`, `emulator_market_profit_review`, `emulator_equipment_panel_review`, `emulator_loadout_review`, `emulator_ship_trade_disclosure`, `emulator_equipment_manage`, `emulator_service_availability`, `emulator_mercenary_preview`, `emulator_navigator_controls`, and the showroom context from `emulator_showroom_response`. Audit-only scripts are `capture_existing.py`, `capture_finance_service.py`, `capture_final_states.py`, `capture_bank_loan_limit.py`, `contact_sheets.py`, and `package_findings.py`, all under this evidence directory.

One initial capture orchestration accidentally requested the experimental unified-market assertions against the shipping legacy renderer. That produced an assertion in `panels/capture-status.json`; it is not a production defect. The production Profit capture was rerun with `unified=False` and passed in `profit.log`. Its successful native images are the ones reviewed here. No source hash or expected outcome was rewritten to make a product test pass.

The final bank-limit helper initially supplied serialized save bytes directly to a raw-game observer. It was corrected to use the planner's `--departure-game` decoder, then independently asserted cash 20,000/debt 100,501/loan 0 before capturing; the final `bank-loan-limit.log` and record are successful.

No ROM rebuild, tracked source edit, GitHub publication or new test gate is part of this audit component. The exact current source was kept clean.
