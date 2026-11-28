#!/usr/bin/env bash
# Preserve original Space Trader 1.2.2 GPL source in a git-ignored directory.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p original
if [ ! -d original/spacetrader/.git ]; then
  git clone https://github.com/videogamepreservation/spacetrader.git original/spacetrader
fi
git -C original/spacetrader rev-parse HEAD > original/source-commit.txt
echo "Original source preserved in original/spacetrader"
