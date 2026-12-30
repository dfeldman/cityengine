#!/bin/bash
# The web version, whole: bash runtime/tools/web-version.sh [OUT]      (default runtime/build/web-version). Uploads nothing.
# The files that the game reads come from the bake, each named by its content; first, when they changed: bakery/bake packs, then bakery/bake publish packs --to OUT.
# This puts the page and the program beside them. The program is compiled on builder.internal; SKIP_PROGRAM=1 takes the one that is there.
# Then: node runtime/engine/tools/web-start.mjs --dir=OUT (both cities ride?); by hand: node runtime/web-site/serve.mjs --dir=OUT. The credits page: tools/credits-page.py.
set -eo pipefail; cd "$(dirname "$0")/../.."; OUT=${1:-port/build/web-version}
[ -f "$OUT/g/manifest.json" ] || { echo "$OUT/g/manifest.json is missing: bakery/bake publish packs --to $OUT"; exit 1; }
python3 runtime/tools/files.py check
[ -n "$SKIP_PROGRAM" ] || bash runtime/engine/tools/build-web-far.sh
python3 runtime/tools/web-pack.py "$OUT"
