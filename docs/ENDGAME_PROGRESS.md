# Original endgame scoring implementation

The original `Src/Traveler.c` `GetScore` and `EndOfGame` formulas have
been extracted to `src/score_rules.c`. It supports all three endings
(killed, retired, bought a moon), all five original difficulty levels,
the original >1 million credit net-worth compression, and the high-score
insertion/tie rules for the top 3 records.

This module is **not yet hooked into the ROM**; the original quest,
moon-purchase and retirement screens do not exist in the alpha.
No new scoring mechanics were added. Source is GPL-2.0-or-later.
