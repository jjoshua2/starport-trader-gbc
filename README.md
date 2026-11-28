# Starport Trader

[![CI](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml/badge.svg)](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml)

Work-in-progress Game Boy Color / ModRetro Chromatic adaptation of Pieter Spronck's Palm OS **Space Trader 1.2.2**.

**Current status.** The 120-system alpha supports trading and travel, crew and ship services, orbital encounters, and three playable career endings. CI builds the GBC ROM with GBDK-2020 v4.6.0, checks the ROM header and bank sizes, runs GCC and Clang tests, verifies existing source-derived tables, and exercises controller input and cartridge saves in PyBoy. [CI runs](https://github.com/jjoshua2/starport-trader-gbc/actions).

**V1 direction:** preserve the 120-system galaxy, original economy, five difficulties, pirates, police, ships, missions, news, combat and endings. Rename only Firearms to Blasters and Narcotics to Alien Crystals; Furs stays. No new goods or market hints until playtesting. Choose Hybrid graphics: Classic markets, Navigator maps, Cinematic spaceports. The Navigator now has an original native 2bpp star chart (not yet full artwork).

Build locally with GBDK-2020: make GBDK_HOME=/path/to/gbdk. Run host tests: make test. Check data parity: ./fetch-original.sh then make reference-check.

See [v1 scope](docs/SPEC_V1.md), [release checklist](docs/RELEASE_CHECKLIST.md), [status](docs/STATUS.md), and [agent guidance](AGENTS.md).

**License:** GPL-2.0-or-later; original Space Trader copyright (C) 2000-2005 Pieter Spronck. Original in-game illustrations are separately copyrighted by Alexander Lawrence; they are not included. [Original source](https://github.com/videogamepreservation/spacetrader).


## In-progress alpha controls

From the title, START starts a new galaxy, A loads the last career, SELECT sets commander skills, DOWN opens rankings and B toggles sound for the current session. RIGHT opens flight controls and the reduced-motion option. The game asks for confirmation before replacing a saved career. At the spaceport, SELECT opens the Port Report with local conditions, traffic and cargo laws. In the market, LEFT/RIGHT switch between buying and selling, then A sets a quantity. In Galaxy Map, UP/DOWN select fuel-range worlds and A opens warp confirmation.

## Alpha shipyard controls

Open **SHIPYARD** from the spaceport. D-pad UP/DOWN chooses fuel, repairs, ships, equipment and crew. A enters and B backs out. Purchases of ships or equipment require confirmation. The shipyard offers 10 ships from the 15-model catalog. Local technology limits what the shipyard sells. Trade-in pricing includes ordinary installed equipment and cargo cost basis. Specialty gear already installed stays with you when the new ship has compatible slots. Crew contracts have a signing cost, raise the selected skill and charge wages per warp. You need a spare berth for each contract.

**Save compatibility.** SRAM v7 stores the career, rankings, crew and insurance in redundant CRC-checked slots. It loads v5 and v6 cartridge saves and upgrades them on the next write.

## Hybrid graphics and sound

The **Galaxy Map** now displays all 120 generated planets as native Game Boy Color background tiles inside the 160×144 screen, with different shapes for distant worlds, reachable worlds, the current ship and the destination cursor. D-pad UP/DOWN cycles destinations within your **actual remaining fuel range** or along a directional wormhole; A confirms a warp and B cancels. The star-chart tiles are original GPL-licensed pixel art, not reused Palm illustrations. Projection and fuel reachability have host tests; CI includes a PyBoy screenshot and target-movement check.

The title, warp and encounter scenes use original Game Boy Color tiles, sprites and palettes. The shipyard has cargo, fuel and hull gauges beside numeric readings. The title motif and menu, warp and battle cues use the Game Boy sound hardware.


## Live orbital encounters (alpha)

After traveling, pirates, police or traders may appear. UP/DOWN select context actions and A confirms. B attempts to flee and SELECT attacks. A neutral patrol can inspect the ship, and some governments permit bribes. Cargo surrender can end a pirate fight. With a neutral trader, LEFT/RIGHT choose a commodity and A trades a unit at the displayed quote. When the option appears, you can board a damaged, retreating ship or salvage eligible wreck cargo. START saves the encounter.

## Career and rankings

Open **CAREER** in the spaceport to see net worth, reputation and police record. Press A to consider retirement or SELECT to consider a settlement charter. The charter requires 500,000 credits on hand and a paid-off bank balance. Retirement, the charter and ship loss each show a final score and can enter the top three. Rankings stay on the cartridge when you start another career.


## Galactic Bank (alpha)

Open **BANK** to borrow up to 500 credits per press of A or repay up to 500 per press of SELECT. B returns to the spaceport and START saves. Loan limits depend on ship worth and police record. Each completed warp charges 10% interest, with a minimum of 1 credit. If cash runs short, the difference is added to debt. Debt over 100,000 credits blocks travel.

Press RIGHT in the Bank to install an escape pod or set up hull coverage. A pod is single-use. Insurance provides a replacement of the same hull class after rescue. The warp screen shows crew and coverage charges before departure. [Chromatic cartridge verification checklist](docs/CHROMATIC_TEST.md).
