#!/bin/bash
# Matched shots: the game in Chrome (tools/babylon-shot.mjs) above city_bench below, at one --view, into one PNG.
# usage: compare-view.sh "x,z,eye,tx,tz" <out.png> [city_bench args, e.g. --tiles=… --bjs=…]   (BAB=<png> reuses a browser shot)
set -e
V="$1"; OUT="$2"; shift 2
HERE="$(cd "$(dirname "$0")/.." && pwd)"; T=$(mktemp -d)
VY=""
if [ -z "$BAB" ]; then (cd "$HERE/.." && node godot-spike/tools/babylon-shot.mjs --view="$V" --settle=60 --out="$T/b.png" > "$T/b.log"); tail -1 "$T/b.log"; BAB="$T/b.png"
  VY=$(grep -o 'BABVIEW [0-9.,-]*' "$T/b.log" | cut -d' ' -f2); [ -n "$VY" ] && VY="--viewy=$VY" && echo "babylon camera/target heights: $VY"; fi
(cd "$HERE/project" && ~/godot-tools/Godot.app/Contents/MacOS/Godot --path . -- --view="$V" --realshaders=1 --post=1 --traffic=0 --crowd=0 --rider=0 --hud=0 \
  --secs=3 --warm=1 --preload=1 $VY "$@" --shot="$T/g.png" 2>&1 | grep -E "SHADER ERROR|bjs: game" | head -3)
python3 - "$BAB" "$T/g.png" "$OUT" <<'PY'
import sys
from PIL import Image
a = Image.open(sys.argv[1]).convert('RGB').resize((560, 329)); b = Image.open(sys.argv[2]).convert('RGB').resize((560, 329))
o = Image.new('RGB', (560, 658)); o.paste(a, (0, 0)); o.paste(b, (0, 329)); o.save(sys.argv[3])
PY
echo "$OUT (top: Babylon, bottom: Godot)"
