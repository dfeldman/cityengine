#!/bin/sh
# regenerate from an existing dump (fast):  sh runtime/shaders/tools/regen.sh <dump-dir>
node "$(dirname "$0")/glsl2gd.mjs" "$1" "$(dirname "$0")/.."
