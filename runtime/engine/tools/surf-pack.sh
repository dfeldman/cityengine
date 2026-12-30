#!/bin/bash
# The scanned surfaces in the graphics card's own shape, for the web: bash runtime/engine/tools/surf-pack.sh writes runtime/build/texweb/{astc,bc}/surf*.tex. Again after a change in public/traced (the game says so and packs by itself until then).
set -e; cd "$(dirname "$0")/../../.."; E=runtime/engine; T=$E/third_party; B=${TMPDIR:-/tmp}/surf-pack-$$; mkdir -p "$B"
export CXX=${CXX:-c++} B; find "$PWD/$T/astc-encoder" -name 'astcenc*.cpp' ! -name '*cli*' -print0 | xargs -0 -P 6 -n 1 sh -c '$CXX -std=c++20 -O2 -w -I"$(dirname "$0")/.." -I"$(dirname "$0")/../include" -c "$0" -o "$B/$(basename "$0").o"'
${CXX:-c++} -std=c++20 -O2 -w -I$E/src -I$T/stb -I$T/sokol $(find "$T/astc-encoder" -name astcenc.h -exec dirname {} \; | sed 's/^/-I/') $E/tools/surf-pack.cpp "$B"/*.o -o "$B/surf-pack" -pthread
nice "$B/surf-pack" . "${OUT:-port/build/texweb}"; rm -rf "$B"
