# Career results and rankings

Retire from **Career** at the spaceport. The confirmation screen gives you a chance to review the commander's net worth, day, reputation and police record before ending the career. Losing your ship in combat also ends the career. Both results calculate a score from your ship and cargo value, credits, debt and difficulty, using the existing score rules. Press **A** on the result screen or **Down** on the title screen to open the top three rankings.

Battery SRAM v6 saves the current career and its rankings together. Starting a new career retains rankings. The game reads v5 saves with an empty rankings table and upgrades them on their next save. Loading a completed v5 defeat records the result once. Each v6 copy checks the game state and rankings for corruption before loading. This preserves the previous complete copy if a save is interrupted.

GCC tests cover score formulas, tied rankings, duplicate prevention, migration and interrupted writes. PyBoy verification loaded a battery save created in the v5 ROM, then completed a retirement, restarted and kept the score while starting a new career. A separate controller run verified a combat defeat in both ROM versions and migrated the v5 defeat without duplicating its ranking after restart.

The third ending has formula coverage in `src/score_rules.c`. Its quest and ending screen are still pending, along with physical Chromatic testing.
