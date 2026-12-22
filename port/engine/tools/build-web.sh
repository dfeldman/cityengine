#!/bin/bash
# The web build: bash port/engine/tools/build-web.sh, then node port/engine/tools/serve.mjs. EMSDK or ~/sokol-tools/emsdk.
set -e; cd "$(dirname "$0")/../../.."
command -v emcmake >/dev/null || source "${EMSDK:-$HOME/sokol-tools/emsdk}/emsdk_env.sh" >/dev/null 2>&1
python3 port/engine/tools/bake_shaders.py --slang glsl300es | tail -1; python3 port/engine/tools/web-index.py
[ -f port/build/engine-web/CMakeCache.txt ] || emcmake cmake -S port/engine -B port/build/engine-web >/dev/null
cmake --build port/build/engine-web -j "${J:-8}"
