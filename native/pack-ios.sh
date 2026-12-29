#!/bin/sh
# Package the native ride bundle into a copy of the Babylon Native iOS Playground app.
# usage: native/pack-ios.sh <sim|device> <city> [out.app]
#   sim    — assets read from this Mac's public/ over file:// (simulator only)
#   device — the city + shared assets are copied into the app (app:///public/)
# Env: BN=../BabylonNative build root, CONFIG=RelWithDebInfo
set -e
MODE=${1:-sim}; CITY=${2:-sausalito-mini}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BN=${BN:-$ROOT/../BabylonNative}
PLAT=${PLAT:-$([ "$MODE" = device ] && echo iphoneos || echo iphonesimulator)}  # PLAT=iphonesimulator + device: test bundled data in the simulator
SRC=$BN/build/iOS/Apps/Playground/${CONFIG:-RelWithDebInfo}-$PLAT/Playground.app
OUT=${3:-$ROOT/native/build/CityRide-$MODE.app}
[ -d "$SRC" ] || { echo "no built app at $SRC"; exit 1; }
mkdir -p "$(dirname "$OUT")"; rm -rf "$OUT"; cp -R "$SRC" "$OUT"
# the lean host never loads these
rm -f "$OUT"/Scripts/ammo.js "$OUT"/Scripts/recast.js "$OUT"/Scripts/HavokPhysics* "$OUT"/Scripts/meshwriter.min.js \
      "$OUT"/Scripts/babylonjs.materials.es5.js "$OUT"/Scripts/babylonjs.proceduralTextures.es5.js \
      "$OUT"/Scripts/babylonjs.serializers.es5.js "$OUT"/Scripts/validation_native.js; rm -rf "$OUT"/ReferenceImages
ENTRY=${ENTRY:-alpha}; MINIFY=1 node "$ROOT/native/bundle.mjs" "$ROOT/native/$ENTRY.ts" "$ROOT/native/out-$ENTRY.js" >/dev/null
if [ "$MODE" = device ]; then
  BASE='app:///public/'
  D="$OUT/public"; mkdir -p "$D/cities"
  cp -R "$ROOT/public/cities/$CITY" "$D/cities/"
  for a in facades rocks patches appearance roads flags fonts; do [ -d "$ROOT/public/$a" ] && cp -R "$ROOT/public/$a" "$D/"; done
  find "$D" -name '*.ktx2' -delete
else
  BASE="file://$ROOT/public/"
fi
{ echo "globalThis.__t0=Date.now(); globalThis.__assetBase='$BASE'; globalThis.__city='$CITY';"
  [ -n "$PRELUDE" ] && cat "$PRELUDE"
  cat "$ROOT/native/out-$ENTRY.js" "$OUT/Scripts/playground_runner.js"; } > "$OUT/Scripts/experience.js"
if [ "$MODE" = device ] && [ "$PLAT" = iphoneos ]; then
  echo "unsigned device app at $OUT — sign with your team: codesign --force --sign 'Apple Development: …' --entitlements <with com.apple.developer.kernel.increased-memory-limit> $OUT"
else
  codesign --force --sign - "$OUT" 2>/dev/null
fi
du -sh "$OUT" | cut -f1 | sed "s|^|$OUT: |"
