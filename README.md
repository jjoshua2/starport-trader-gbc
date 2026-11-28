# Starport Trader

[![CI](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml/badge.svg)](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml)

Work-in-progress Game Boy Color / ModRetro Chromatic adaptation of Pieter Spronck's Palm OS **Space Trader 1.2.2**.

**Current status:** incomplete, four-world market preview ROM, not a complete port. CI compiles it with GBDK-2020 v4.6.0, verifies the ROM header, runs GCC/Clang host C unit tests with 7,840 market-rule cases, and compares original numeric data with upstream source. [CI runs](https://github.com/jjoshua2/starport-trader-gbc/actions).

**V1 direction:** preserve the 120-system galaxy, original economy, five difficulties, pirates, police, ships, missions, news, combat and endings. Rename only Firearms to Blasters and Narcotics to Alien Crystals; Furs stays. No new goods or market hints until playtesting. Choose Hybrid graphics: Classic markets, Navigator maps, Cinematic spaceports.

Build locally with GBDK-2020: make GBDK_HOME=/path/to/gbdk. Run host tests: make test. Check data parity: ./fetch-original.sh then make reference-check.

See [v1 scope](docs/SPEC_V1.md), [release checklist](docs/RELEASE_CHECKLIST.md), [status](docs/STATUS.md), and [agent guidance](AGENTS.md).

**License:** GPL-2.0-or-later; original Space Trader copyright (C) 2000-2005 Pieter Spronck. Original in-game illustrations are separately copyrighted by Alexander Lawrence; they are not included. [Original source](https://github.com/videogamepreservation/spacetrader).
