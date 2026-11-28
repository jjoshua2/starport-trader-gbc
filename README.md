# Starport Trader

[![CI](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml/badge.svg)](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml)

Work-in-progress Game Boy Color / ModRetro Chromatic adaptation of Pieter Spronck's Palm OS **Space Trader 1.2.2**.

**Current status:** incomplete **120-system trading/travel/shipyard alpha** ROM, not a complete port. CI compiles it with GBDK-2020 v4.6.0, verifies the ROM header, runs GCC/Clang host C unit tests with 7,840 market-rule cases plus galaxy, cargo, shipyard, equipment, trader-spread and save tests, compares source numeric market data, and boots the ROM in a Game Boy Color emulator (including save/restart). [CI runs](https://github.com/jjoshua2/starport-trader-gbc/actions).

**V1 direction:** preserve the 120-system galaxy, original economy, five difficulties, pirates, police, ships, missions, news, combat and endings. Rename only Firearms to Blasters and Narcotics to Alien Crystals; Furs stays. No new goods or market hints until playtesting. Choose Hybrid graphics: Classic markets, Navigator maps, Cinematic spaceports. The Navigator now has original native 2bpp GBC star-map tile glyphs (not yet finished artwork).

Build locally with GBDK-2020: make GBDK_HOME=/path/to/gbdk. Run host tests: make test. Check data parity: ./fetch-original.sh then make reference-check.

See [v1 scope](docs/SPEC_V1.md), [release checklist](docs/RELEASE_CHECKLIST.md), [status](docs/STATUS.md), and [agent guidance](AGENTS.md).

**License:** GPL-2.0-or-later; original Space Trader copyright (C) 2000-2005 Pieter Spronck. Original in-game illustrations are separately copyrighted by Alexander Lawrence; they are not included. [Original source](https://github.com/videogamepreservation/spacetrader).


## In-progress alpha controls

START creates a seeded galaxy. D-pad selects a hub option, commodity or reachable destination. A confirms and B goes back. In the market use LEFT/RIGHT to switch buying/selling, then A to set a quantity. In Galaxy Map, UP/DOWN cycle through fuel-range worlds and A confirms a warp. Ship menu A buys fuel. **Combat, quests, special ship transfers, advanced financial systems and finished Hybrid art are not implemented yet.** Versioned redundant battery-backed SRAM saves, autosave and Continue are available in this alpha, with emulator restart tests.

## Alpha shipyard controls

Open **SHIPYARD** from the spaceport. D-pad UP/DOWN chooses fuel, repairs, ship buying, equipment buying and equipment selling; A enters, B backs out. A two-stage confirmation protects ship purchases and equipment changes. The catalog contains all original 15 ships (10 purchasable), four lasers (three normally purchasable), three shields (two normally purchasable), and six gadgets (five normally purchasable). Planet technology, original ship-specific cargo bays/fuel cost/tanks and slot limits are enforced. Trade-in pricing reflects ship condition, fuel, equipment and purchased cargo cost basis. Commander skill selection, rare equipment transfer, crew and passenger rules are still pending.

**Save compatibility:** This alpha expands the saved game state and increments its SRAM save format from version 1 to version 2. **Old alpha saves cannot be loaded** by this build. Do not distribute this as a final stable save format. The original Gnat fuel cost is **2 credits per unit**; the 28 in the original ship table is its occurrence frequency (a previous alpha had confused these). Its wormhole tax is therefore 50 credits.

## Navigator star chart (new)

The **Galaxy Map** now displays all 120 generated planets as native Game Boy Color background tiles inside the 160×144 screen, with different shapes for distant worlds, reachable worlds, the current ship and the destination cursor. D-pad UP/DOWN cycles destinations within your **actual remaining fuel range** or along a directional wormhole; A confirms a warp and B cancels. The star-chart tiles are original GPL-licensed pixel art, not reused Palm illustrations. Projection and fuel reachability have host tests; CI includes a PyBoy screenshot and target-movement check.

This is a legible first graphical map. Polished planet art, ship sprites, animated encounters and the rest of the Hybrid interface remain to be created.
