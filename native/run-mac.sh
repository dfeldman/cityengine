#!/bin/sh
# Play the native alpha in a window on macOS. usage: native/run-mac.sh [city] [tier]
# Arrow keys (if the host forwards them) or click-hold the left/right third to turn at junctions.
CITY=${1:-san-francisco}; TIER=${2:-desktop}; ROOT=$(cd "$(dirname "$0")/.." && pwd)
APP=${APP:-$ROOT/../BabylonNative/build/macOS/Apps/Playground/RelWithDebInfo/Playground.app}
MINIFY=1 node "$ROOT/native/bundle.mjs" "$ROOT/native/alpha.ts" "$ROOT/native/out-alpha.js" >/dev/null || exit 1
PRE="$ROOT/native/build/prelude-mac.js"; mkdir -p "$ROOT/native/build"
echo "globalThis.__t0=Date.now(); globalThis.__assetBase='file://$ROOT/public/'; globalThis.__city='$CITY'; globalThis.__tier='$TIER';" > "$PRE"
exec "$APP/Contents/MacOS/Playground" "file://$PRE" "file://$ROOT/native/out-alpha.js"
