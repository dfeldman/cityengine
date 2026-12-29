#!/bin/bash
# The web build: bash port/engine/tools/build-web.sh, then node port/engine/tools/serve.mjs. EMSDK or ~/sokol-tools/emsdk.
set -e; cd "$(dirname "$0")/../../.."
python3 port/tools/postbake.py --check $(python3 port/tools/postbake/city_list.py --ids)   # stops here when a list is missing or outdated
command -v emcmake >/dev/null || source "${EMSDK:-$HOME/sokol-tools/emsdk}/emsdk_env.sh" >/dev/null 2>&1
python3 port/engine/tools/bake_shaders.py --slang glsl300es | tail -1; python3 port/engine/tools/web-index.py
[ -f port/build/texweb/astc/surf64ccccc.tex ] || bash port/engine/tools/surf-pack.sh   # (also after a change of the scans: delete the old ones)
OUT=${OUT:-port/build/engine-web}   # another build beside it: OUT=port/build/engine-web-b, then serve.mjs --root=engine-web-b
[ -f "$OUT/CMakeCache.txt" ] || emcmake cmake -S port/engine -B "$OUT" >/dev/null
cmake --build "$OUT" -j "${J:-8}"
