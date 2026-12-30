#!/bin/bash
# The web build: bash runtime/engine/tools/build-web.sh, then node runtime/engine/tools/serve.mjs. EMSDK or ~/sokol-tools/emsdk.
set -e; cd "$(dirname "$0")/../../.."
python3 runtime/tools/postbake.py --check $(python3 runtime/tools/postbake/city_list.py --ids)   # stops here when a list is missing or outdated
command -v emcmake >/dev/null || source "${EMSDK:-$HOME/sokol-tools/emsdk}/emsdk_env.sh" >/dev/null 2>&1
python3 runtime/engine/tools/bake_shaders.py --slang glsl300es | tail -1; python3 runtime/engine/tools/web-index.py
[ -f runtime/build/texweb/astc/surf64ccccc.tex ] || bash runtime/engine/tools/surf-pack.sh   # (also after a change of the scans: delete the old ones)
OUT=${OUT:-port/build/engine-web}   # another build beside it: OUT=runtime/build/engine-web-b, then serve.mjs --root=engine-web-b
[ -f "$OUT/CMakeCache.txt" ] || emcmake cmake -S runtime/engine -B "$OUT" >/dev/null
cmake --build "$OUT" -j "${J:-8}"
