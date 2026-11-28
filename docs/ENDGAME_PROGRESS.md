# Career results and rankings

Open **Career** at the spaceport to see net worth, day, reputation and police record. Press **A** to review retirement and confirm. Losing an unprotected ship in combat also ends the career. Both results record a score in the same battery SRAM transaction as the completed career. Press **A** on the result screen or **Down** on the title screen to open the top three rankings. Starting a new career retains those rankings.

The title displays **Last Result** for completed careers. It can read the settlement result and its score from an expanded-preview v7 save. Opening such a result leaves its ranking and save data intact. New careers can retire or end in defeat. The third ending in the original campaign remains open in issue #1.

Host tests cover the score formulas, tied rankings, invalid completion requests, v5 migration, preview charter results, and recovery from interrupted writes. PyBoy verifies retirement, defeat, and reading a preview result after a cold restart. The `make test-career-replay` run starts with 1,000 credits, earns at least 500,000 through controller-driven trading, retires, then verifies the saved result and ranking. Its route planner only reads cartridge snapshots through the same checksummed save decoder.
