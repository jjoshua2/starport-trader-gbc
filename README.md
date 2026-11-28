# Starport Trader

[![CI](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml/badge.svg)](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml)

Work-in-progress Game Boy Color / ModRetro Chromatic adaptation of Pieter Spronck's Palm OS **Space Trader 1.2.2**.

**Current status:** incomplete **120-system trading/travel/shipyard/encounter/banking alpha** ROM, not a complete port. CI compiles it with GBDK-2020 v4.6.0, verifies the ROM header, runs GCC/Clang host C unit tests with 7,840 market-rule cases plus galaxy, cargo, shipyard, equipment, trader-spread, opponent, battle, and save tests, compares source numeric market data, and boots the ROM in a Game Boy Color emulator (including save/restart). [CI runs](https://github.com/jjoshua2/starport-trader-gbc/actions).

**V1 direction:** preserve the 120-system galaxy, original economy, five difficulties, pirates, police, ships, missions, news, combat and endings. Rename only Firearms to Blasters and Narcotics to Alien Crystals; Furs stays. No new goods or market hints until playtesting. Choose Hybrid graphics: Classic markets, Navigator maps, Cinematic spaceports. The Navigator now has an original native 2bpp star chart (not yet full artwork).

Build locally with GBDK-2020: make GBDK_HOME=/path/to/gbdk. Run host tests: make test. Check data parity: ./fetch-original.sh then make reference-check.

See [v1 scope](docs/SPEC_V1.md), [release checklist](docs/RELEASE_CHECKLIST.md), [status](docs/STATUS.md), and [agent guidance](AGENTS.md).

**License:** GPL-2.0-or-later; original Space Trader copyright (C) 2000-2005 Pieter Spronck. Original in-game illustrations are separately copyrighted by Alexander Lawrence; they are not included. [Original source](https://github.com/videogamepreservation/spacetrader).


## In-progress alpha controls

START creates a seeded galaxy. D-pad selects a hub option, commodity or reachable destination. A confirms and B goes back. In the market use LEFT/RIGHT to switch buying/selling, then A to set a quantity. In Galaxy Map, UP/DOWN cycle through fuel-range worlds and A confirms a warp. Ship menu A buys fuel. **Basic pirate/police/trader encounters and an Attack/Flee/Pass screen now work.** Original surrender/plunder/inspections, all quests, special ship transfers, full insurance/crew financial mechanics and finished Hybrid art remain incomplete. Versioned redundant battery-backed SRAM saves, autosave and Continue are available in this alpha, with emulator restart tests.

## Alpha shipyard controls

Open **SHIPYARD** from the spaceport. D-pad UP/DOWN chooses fuel, repairs, ship buying, equipment buying and equipment selling; A enters, B backs out. A two-stage confirmation protects ship purchases and equipment changes. The catalog contains all original 15 ships (10 purchasable), four lasers (three normally purchasable), three shields (two normally purchasable), and six gadgets (five normally purchasable). Planet technology, original ship-specific cargo bays/fuel cost/tanks and slot limits are enforced. Trade-in pricing reflects ship condition, fuel, equipment and purchased cargo cost basis. Commander creation now allows the original 20 skill points and five difficulties; rare equipment transfer, crew and passenger rules are still pending.

**Save compatibility:** The current alpha uses **SRAM version 5** to persist active encounters, commander skills and ship state. **Older alpha saves (v1–v4) cannot be loaded** by this build. Do not distribute this as a final stable save format. The original Gnat fuel cost is **2 credits per unit**; the 28 in the original ship table is its occurrence frequency (a previous alpha had confused these). Its wormhole tax is therefore 50 credits.

## Navigator star chart (new)

The **Galaxy Map** now displays all 120 generated planets as native Game Boy Color background tiles inside the 160×144 screen, with different shapes for distant worlds, reachable worlds, the current ship and the destination cursor. D-pad UP/DOWN cycles destinations within your **actual remaining fuel range** or along a directional wormhole; A confirms a warp and B cancels. The star-chart tiles are original GPL-licensed pixel art, not reused Palm illustrations. Projection and fuel reachability have host tests; CI includes a PyBoy screenshot and target-movement check.

This is a legible first graphical map. Polished planet art, ship sprites, animated encounters and the rest of the Hybrid interface remain to be created.


## Live orbital encounters (alpha)

After traveling, normal pirate, police and trader ships may appear using original category probabilities. The screen shows both hulls, a battle-round counter and encounter choices: **A** attacks a hostile opponent or passes a neutral ship, **B** attempts to flee, and **SELECT** attacks a neutral ship. **START** saves without exiting combat. The original weapon, shield, damage-cap, escape and bounty formulas are used. This feature has a real Game Boy emulator combat-round test and an SRAM power-cycle test that restores the same unfinished encounter. Full original opponent behavior, police inspections, surrender, boarding, looting, quest foes, and specialized combat gadgets are still pending.

## Game Boy Color ROM banking

The alpha now explicitly assigns the controller UI to ROM bank 5, gameplay and shipyard to bank 6, and CRC save code to bank 7. The pure combat and map modules are in other switchable banks; base callbacks and shared data remain fixed. **CI fails on linker overlap or nonbanked bank-0 overflow**, checks the 8 KiB MBC5 battery-RAM header, and runs PyBoy. This layout resolves a previous blank-screen crash caused by more than 16 KiB of nonbanked code.


## Galactic Bank (alpha)

The fourth Spaceport menu item is **BANK**. Press **A** to borrow up to 500 credits, **SELECT** to repay up to 500 credits, and **B** to return; START saves. Available loans use original Space Trader clean-record/ship-worth ceilings (500 credits for a bad police record, otherwise 1,000–25,000 total based on worth). An outstanding loan accrues original interest of **10% of debt for each completed warp**, with at least 1 credit interest; when cash is insufficient, the shortage is added to debt. The original debt limit over 100,000 credits prevents further travel. Borrowing, repayment, and interest are persisted in cartridge **SRAM v5**. Ship insurance and mercenary fees need escape pods/crew support, so they remain unavailable rather than inventing replacement mechanics.
