# Bank and insurance rules extracted from the Palm 1.2.2 source

The file `src/bank_rules.c` is a pure, testable and GPL-attributed port of:
- `Src/Bank.c` MaxLoan, GetLoan, PayBack
- `Src/Money.c` PayInterest
- `Src/Traveler.c` InsuranceMoney and DoWarp fee ordering

It preserves rounding, the bad-record 500-credit borrowing limit, clean record
1,000–25,000 borrowing limit, interest at max(1,debt/10) each warp, high-debt
travel restriction at more than 100,000 credits, and progressive no-claim discounts.

The module **is not yet connected to the playable ROM**. Full integration needs
valid ship value/cargo worth, crew payments, escape pod, insurance state and a
controller-operated Bank screen. Opening the feature before those dependencies
would change game balance. The v1 completion gate stays open.
