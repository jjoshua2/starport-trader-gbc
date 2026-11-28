# Banking and insurance from original Palm Space Trader 1.2.2

## Implemented in the current playable alpha
- `src/bank_rules.c` implements original clean/unclean loan limits, borrow/repay, 10% per-warp interest with minimum one credit, debt travel limit >100,000, and insurance formulas; original GPL source: Pieter Spronck.
- `src/game.c` links `st_game_borrow`, `st_game_repay`, `st_game_available_loan` and `st_bank_charge_travel` into the real player state (banker charges debt interest on successful warps, including wormholes).
- `src/main.c` adds controller-operated BANK menu with A borrow 500, SELECT repay 500, B back; displays credits, debt and available limit.
- `STGame.debt` is saved to redundant CRC-checked cartridge SRAM **version 5**; older alpha saves cannot be loaded.
- GBDK bank 1 holds the pure bank module; the shared ROM0 budget is verified by `romusage -R` and PyBoy.
- Host integration tests check loan limit, repayments, interest on normal and wormhole journeys, insufficient-cash interest capitalization, debt-blocked travel and v5 save/restore; PyBoy checks bank screen and visible loan update.

## Not yet done
Original escape-pod purchase and ship insurance activation, mercenary wage payments, complete financial transaction UI, loan reminders/warnings, and moon-buying/retirement UI. Do not enable premiums/crew fees without the associated gameplay mechanics or claim full parity.
