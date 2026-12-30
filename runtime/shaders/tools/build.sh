#!/bin/sh
# Regenerate every .gdshader/.gdshaderinc from the TS sources:  sh runtime/shaders/tools/build.sh   (from the repo root)
set -e
D=${TMPDIR:-/tmp}/bjs-glsl
node_modules/.bin/vite-node -r . -c runtime/shaders/tools/vite.config.mjs runtime/shaders/tools/extract.ts $D
node runtime/shaders/tools/glsl2gd.mjs $D runtime/shaders
