#!/usr/bin/env bash
# Preserve the exact reviewed Space Trader 1.2.2 source in a git-ignored directory.
set -euo pipefail
cd "$(dirname "$0")"
revision=64aec5d376679c0a9d1ca50f19af2951d33ea87c
dir=original/spacetrader
mkdir -p "$dir"
if [ ! -d "$dir/.git" ]; then
  git init -q "$dir"
fi
if ! git -C "$dir" rev-parse --verify HEAD >/dev/null 2>&1; then
  git -C "$dir" fetch --depth 1 https://github.com/videogamepreservation/spacetrader.git "$revision"
  git -C "$dir" checkout --detach FETCH_HEAD
fi
actual="$(git -C "$dir" rev-parse HEAD)"
if [ "$actual" != "$revision" ]; then
  echo "Reference is at $actual; expected $revision. Use a clean checkout of the pinned revision. Existing work was not modified." >&2
  exit 1
fi
git -C "$dir" diff --quiet HEAD -- || { echo 'Reference has local tracked changes; refusing parity check.' >&2; exit 1; }
printf '%s\n' "$actual" > original/source-commit.txt
echo "Original source preserved in $dir ($actual)"
