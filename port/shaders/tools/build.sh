#!/bin/sh
# Regenerate every .gdshader/.gdshaderinc from the TS sources:  sh port/shaders/tools/build.sh   (from the repo root)
set -e
D=${TMPDIR:-/tmp}/bjs-glsl
node_modules/.bin/vite-node -r . -c port/shaders/tools/vite.config.mjs port/shaders/tools/extract.ts $D
node port/shaders/tools/glsl2gd.mjs $D port/shaders
