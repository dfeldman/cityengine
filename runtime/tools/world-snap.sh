#!/bin/bash
# world-snap.sh — proves that a refactor left both cities as they were (tests/world_snap.cpp).
#   world-snap.sh save              builds and writes the baseline to build/world-snap/base
#   world-snap.sh check [--quick]   builds, runs and compares: prints at most 30 lines that differ, exits 1 if any does
#   world-snap.sh build             only builds
# CITIES="paris-centre" for one city. New results stay in build/world-snap/now. A city needs tests/snap/tiles-<city>.txt.
set -uo pipefail
port="$(cd "$(dirname "$0")/.." && pwd)"
out="$runtime/build/world-snap"; bin="$runtime/build/engine/world_snap"
cities=${CITIES:-"san-francisco paris-centre"}
RIDE_S=10   # seconds of the ride; a quick one: 1
what=${1:-check}; quick=${2:-}
export TZ=UTC

build() {
  mkdir -p "$out"
  { cmake -S "$runtime/engine" -B "$runtime/build/engine" ${CMAKE_FLAGS:-} && cmake --build "$runtime/build/engine" --target cityride world_snap -j "${J:-3}" -- -k; } > "$out/build.log" 2>&1 ||
    { grep -E "error|Error" "$out/build.log" | sort -u | head -20; echo "world-snap: does not build ($out/build.log)"; exit 2; }
}

run() {   # run DIR: both cities at once, into DIR/<city>-{tiles,ride}.txt
  local dir=$1 city bad=0 pids=()
  rm -rf "$dir"; mkdir -p "$dir"
  for city in $cities; do
    (
      "$bin" tiles "$city" "$runtime/tests/snap/tiles-$city.txt" $quick > "$dir/$city-tiles.txt" 2> "$dir/$city-tiles.log" || { echo "$city tiles: failed"; tail -3 "$dir/$city-tiles.log"; exit 1; }
      "$bin" ride "$city" "$([ -n "$quick" ] && echo 1 || echo $RIDE_S)" > "$dir/$city-ride.txt" 2> "$dir/$city-ride.log" || { echo "$city ride: failed"; tail -3 "$dir/$city-ride.log"; exit 1; }
    ) & pids+=($!)
  done
  for p in "${pids[@]}"; do wait "$p" || bad=1; done
  return $bad
}

# a list the post-bake did not write is an empty list, and the city another one: no comparison before it is right
fresh() { python3 "$runtime/tools/postbake.py" --check $cities || { echo "world-snap: post-bake first"; exit 2; }; }

case $what in
  build) build ;;
  save) fresh; build; quick=; run "$out/new" || exit 2; rm -rf "$out/base"; mv "$out/new" "$out/base"
    { git -C "$port" rev-parse HEAD; git -C "$port" status --short -- . | head -20; } > "$out/base/commit.txt"; wc -l "$out"/base/*-tiles.txt "$out"/base/*-ride.txt ;;
  check) [ -d "$out/base" ] || { echo "no baseline: world-snap.sh save first"; exit 2; }
    fresh; build; run "$out/now" || exit 2; python3 "$runtime/tools/world_snap_diff.py" "$out/base" "$out/now" ;;
  *) sed -n 2,6p "$0"; exit 2 ;;
esac
