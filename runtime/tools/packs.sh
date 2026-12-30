#!/bin/bash
# The data packs from the declared files (runtime/data/files, ASSETS.md "Declared files"); the game is not run, nothing is uploaded.
#   bash runtime/tools/packs.sh [OUT]      (default runtime/build/packs: lists/ and one zip for shared and for each city's basic and advanced)
cd "$(dirname "$0")" || exit 1
OUT=${1:-../build/packs}; mkdir -p "$OUT"; bad=0
python3 files.py check && python3 files.py start --check && python3 files.py lists "$OUT/lists" || exit 1
pack() { python3 build-packs.py pack --out "$OUT" "$@" | tail -1; [ "${PIPESTATUS[0]}" -eq 0 ] || bad=1; }
pack --id shared --kind shared --city "" --name Shared --list "$OUT/lists/shared.txt"
while IFS=$'\t' read -r city id title; do   # (city.json "shot", the short name, is in the packs' ids: a change of city.json makes the post-bake outdated)
  pack --id "$id-basic" --kind basic --city "$city" --name "$title" --list "$OUT/lists/$city-basic.txt" --requires shared
  pack --id "$id-advanced" --kind advanced --city "$city" --name "$title" --list "$OUT/lists/$city-advanced.txt" --requires "$id-basic"
done < <(python3 files.py cities)
python3 build-packs.py index --out "$OUT" | tail -1
exit $bad
