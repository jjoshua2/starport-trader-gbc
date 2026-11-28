# Starport Trader (Game Boy Color / ModRetro Chromatic)

Work-in-progress adaptation of Pieter Spronck's Palm OS **Space Trader 1.2.2**.
**Not a completed port.** The initial milestones are a portable C market-rules engine,
host unit tests, a GBDK-2020 buildable **preview** ROM, and continuous integration.

## Locked v1 direction
- Gameplay balance and mechanics should follow Space Trader 1.2.2.
- Preserve the 120-system galaxy, original five difficulties, trading, ship upgrades,
  police, pirates, missions, endings, and market/news mechanics for the eventual release.
- Rename **Firearms** to **Blasters** and **Narcotics** to **Alien Crystals**;
  **Furs** stays. Preserve their original numerical values and legality rules.
- **Hybrid** visual style: clean Classic trading menus, Cinematic planets and
  encounters, and Navigator-style galaxy maps. Use D-pad, A, B, Start and Select.
- No new content or balance modifications until the baseline has been playtested.
- Original game mechanics/source: https://github.com/videogamepreservation/spacetrader

## Build and test
```sh
make test        # native host unit tests; no Game Boy SDK required
make             # GBDK-2020 Game Boy Color preview ROM, requires GBDK_HOME
```
CI builds the preview with GBDK-2020 and checks the ROM header; it does not
certify the game is feature-complete or hardware-tested.

## License
Original Space Trader source by **Pieter Spronck**, copyright 2000–2005;
GNU GPL version 2 or later (GPL-2.0-or-later). Adapted source retains that
license and relevant notices. Original in-game art is separately copyrighted
by Alexander Lawrence and is not included; new artwork will be needed.

This repository starts with a technical preview, **not** the full game.
