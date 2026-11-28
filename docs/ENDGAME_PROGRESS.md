# Career results and rankings

Open **Career** at the spaceport to see net worth, day, reputation and police record. Press **A** to review and confirm retirement. Losing an unprotected ship in combat also ends the career. For the settlement charter ending, press **Select** to review the fee and confirm with **A**. Signing a charter requires 500,000 credits and no bank debt. The fee buys a settlement asset counted at cost in the closing net worth.

All three results use the existing scoring rules. Press **A** on the result screen or **Down** on the title screen to open the top three rankings. A career and its rankings are written together to battery SRAM. Starting a new career retains rankings. Loading a completed v5 defeat records that result once. Checksums preserve the previous complete copy if a save is interrupted.

Host tests cover score formulas, tied rankings, charter eligibility and payment, duplicate prevention, migration and interrupted writes. A deterministic Beginner test starts with the usual 1,000 credits on seed 83837, trades through ordinary voyages and earns the charter fee. PyBoy drives retirement and defeat through the controller and verifies the result persists on restart. The charter emulator test uses a funded fixture to verify affordability, cancellation, exact payment and the saved rank.
