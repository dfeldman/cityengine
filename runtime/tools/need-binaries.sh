#!/bin/bash
# need-binaries.sh: stops (exit 1) when this checkout lacks the game's binaries, which are not in Git (docs/archive/plans/bake-refactor/BINARIES.md).
# Looks at one file of each group only. Called before a checkout is copied, so that a copy (rsync --delete) never loses them elsewhere.
repo="$(cd "$(dirname "$0")/../.." && pwd)"; lost=
for f in runtime/assets/ui/food.png runtime/assets/people/cast.bin runtime/assets/cars/cars.bin public/traced/lib/m0_c.jpg; do
  [ -f "$repo/$f" ] || lost="$lost $f"
done
[ -z "$lost" ] && exit 0
{ echo "need-binaries: missing in $repo:$lost"
  echo "The game's binaries are not in Git. Put them back from the bucket:"
  echo "  cd $repo && node /Users/dfeldman/assetmgr/src/cli.ts restore --only cityengine-atlases,cityengine-cars,cityengine-city-tables,cityengine-food,cityengine-greens,cityengine-kiosks-posters,cityengine-murals,cityengine-people,cityengine-props,cityengine-shop-rooms,cityengine-sound-banks,cityengine-splash,cityengine-statues-own,cityengine-surfaces"; } >&2
exit 1
