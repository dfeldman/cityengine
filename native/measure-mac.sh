#!/bin/sh
# Run the native alpha headless on macOS and sample process memory.
# usage: native/measure-mac.sh <city> <seconds> [log] [extra prelude js]   (env NOJIT=1 for iOS-like JS)
CITY=${1:-sausalito-mini}; SECS=${2:-120}; LOG=${3:-/tmp/alpha-$CITY.log}; ROOT=$(cd "$(dirname "$0")/.." && pwd)
APP=${APP:-$ROOT/../BabylonNative/build/macOS/Apps/Playground/RelWithDebInfo/Playground.app}
MINIFY=1 node "$ROOT/native/bundle.mjs" "$ROOT/native/alpha.ts" "$ROOT/native/out-alpha.js" >/dev/null || exit 1
PRE=$(mktemp -t alpha).js
echo "globalThis.__t0=Date.now(); globalThis.__assetBase='file://$ROOT/public/'; globalThis.__city='$CITY'; globalThis.__speed=${SPEED:-6}; globalThis.__tier='${TIER:-desktop}';" > "$PRE"
[ -n "$4" ] && cat "$4" >> "$PRE"
[ -n "$NOJIT" ] && export JSC_useJIT=false
script -q "$LOG" "$APP/Contents/MacOS/Playground" --headless "$PRE" "$ROOT/native/out-alpha.js" >/dev/null 2>&1 &
sleep 3; PID=$(pgrep -nx Playground); t=0
DT=${SAMPLE:-15}
while [ $t -lt "$SECS" ]; do sleep $DT; t=$((t+DT))
  CPU=$(ps -o time= -p "$PID" | awk -F'[:.]' '{print ($1*60+$2)+("0."$3)}')
  echo "mem t=${t}s at=$(date +%s) cpu=${CPU}s $(footprint "$PID" 2>/dev/null | awk '/phys_footprint:/{f=$2$3} /WebKit malloc/{j=$1$2} /IOAccelerator \(graphics\)/{g=$1$2} END{print "footprint="f" jsheap="j" gpu="g}')"
done
kill "$PID" 2>/dev/null; pkill -x Playground 2>/dev/null; sleep 1
tr -d '\r' < "$LOG" | grep -a '\[alpha\]\|mem t=\|FATAL\|TILE FAIL' | cut -c1-220
