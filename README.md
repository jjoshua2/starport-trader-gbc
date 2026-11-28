# Starport Trader

[![CI](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml/badge.svg)](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml)

Work-in-progress Game Boy Color / ModRetro Chromatic adaptation of Pieter Spronck's Palm OS **Space Trader 1.2.2**.

**Current status:** playable 120-system alpha with trading, travel, shipyards, bank loans, orbital encounters and career rankings. CI builds the GBC ROM with GBDK-2020 v4.6.0, checks the ROM header and bank sizes, runs GCC and Clang host tests, verifies the existing source-derived tables, and exercises the ROM in PyBoy. [CI runs](https://github.com/jjoshua2/starport-trader-gbc/actions).

**V1 direction:** preserve the 120-system galaxy, original economy, five difficulties, pirates, police, ships, missions, news, combat and endings. Rename only Firearms to Blasters and Narcotics to Alien Crystals; Furs stays. No new goods or market hints until playtesting. Choose Hybrid graphics: Classic markets, Navigator maps, Cinematic spaceports. The Navigator now has an original native 2bpp star chart (not yet full artwork).

Build locally with GBDK-2020: make GBDK_HOME=/path/to/gbdk. Run host tests: make test. Check data parity: ./fetch-original.sh then make reference-check.

See [v1 scope](docs/SPEC_V1.md), [release checklist](docs/RELEASE_CHECKLIST.md), [status](docs/STATUS.md), and [agent guidance](AGENTS.md).

**License:** GPL-2.0-or-later; original Space Trader copyright (C) 2000-2005 Pieter Spronck. Original in-game illustrations are separately copyrighted by Alexander Lawrence; they are not included. [Original source](https://github.com/videogamepreservation/spacetrader).


## In-progress alpha controls

From the title, START starts a new galaxy, A loads the last career, SELECT sets commander skills, DOWN opens rankings and B toggles sound for the current session. The game asks for confirmation before replacing a saved career. Use the D-pad to select a hub option, commodity or reachable destination. A confirms and B goes back. In the market, LEFT/RIGHT switch between buying and selling, then A sets a quantity. In Galaxy Map, UP/DOWN select fuel-range worlds and A opens warp confirmation.

## Alpha shipyard controls

Open **SHIPYARD** from the spaceport. D-pad UP/DOWN chooses fuel, repairs, ship buying, equipment buying and equipment selling; A enters, B backs out. A two-stage confirmation protects ship purchases and equipment changes. The catalog contains all original 15 ships (10 purchasable), four lasers (three normally purchasable), three shields (two normally purchasable), and six gadgets (five normally purchasable). Planet technology, original ship-specific cargo bays/fuel cost/tanks and slot limits are enforced. Trade-in pricing reflects ship condition, fuel, equipment and purchased cargo cost basis. Commander creation now allows the original 20 skill points and five difficulties; rare equipment transfer, crew and passenger rules are still pending.

**Save compatibility.** SRAM v6 stores the active career and its ranking table together in redundant CRC-checked slots. It can load v5 saves and migrates them on the next save. The supported upgrade starts at v5. Version 6 is an alpha save format.

## Hybrid graphics and sound

The **Galaxy Map** now displays all 120 generated planets as native Game Boy Color background tiles inside the 160×144 screen, with different shapes for distant worlds, reachable worlds, the current ship and the destination cursor. D-pad UP/DOWN cycles destinations within your **actual remaining fuel range** or along a directional wormhole; A confirms a warp and B cancels. The star-chart tiles are original GPL-licensed pixel art, not reused Palm illustrations. Projection and fuel reachability have host tests; CI includes a PyBoy screenshot and target-movement check.

The title, warp and encounter scenes use original Game Boy Color tiles, sprites and palettes. The shipyard has cargo, fuel and hull gauges beside numeric readings. The title motif and menu, warp and battle cues use the Game Boy sound hardware.


## Live orbital encounters (alpha)

After traveling, pirates, police or traders may appear. UP/DOWN select context actions and A confirms. B attempts to flee and SELECT attacks. A neutral patrol can inspect the ship, and some governments permit bribes. Cargo surrender can end a pirate fight. With a neutral trader, LEFT/RIGHT choose a commodity and A trades a unit at the displayed quote. When eligible wreck cargo is available, choose salvage or leave it and continue. START saves the encounter.

## Career and rankings

Open **CAREER** in the spaceport to see net worth, reputation and police record. Retirement requires confirmation. Retirement and defeat both show a final score and can enter the top three. Rankings stay on the cartridge when you start another career.


## Galactic Bank (alpha)

Open **BANK** to borrow up to 500 credits per press of A or repay up to 500 per press of SELECT. B returns to the spaceport and START saves. Loan limits depend on ship worth and police record. Each completed warp charges 10% interest, with a minimum of 1 credit. If cash runs short, the difference is added to debt. Debt over 100,000 credits blocks travel.
