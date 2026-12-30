#!/bin/bash
# Long hands-off rides (the game must run forever with no input): several seeds per city, exit code and stats per run.
# usage: bash runtime/tools/soak.sh [seconds=900] [quality=mobile] [city ...]   (default cities: paris-centre san-francisco)
cd "$(dirname "$0")/../godot" || exit 1
G=${GODOT:-~/godot-tools/Godot.app/Contents/MacOS/Godot}
S=${1:-900}; Q=${2:-mobile}; shift 2 2>/dev/null
cities=("$@"); [ ${#cities[@]} -eq 0 ] && cities=(paris-centre san-francisco)
bad=0
for c in "${cities[@]}"; do for seed in ${SEEDS:-3 11}; do
  log=../build/soak-$c-$Q-$seed.log  # kept; watchdog: ride + 600s, or 300s with no output
  bash ../tools/capped.sh $((S + 600)) 300 "$log" $G --headless --path . -- --ride-smoke=$S --city=$c --quality=$Q --seed=$seed; code=$?; out=$(cat "$log")
  line=$(echo "$out" | grep RIDE-SMOKE | tail -1 | grep -oE 'dist=[0-9]+m|max_frame_ms=[0-9.]+|hold_s=[0-9.]+|nan=[0-9]+|stalls=[0-9]+|still_max_s=[0-9]+|PASS|FAIL' | tr '\n' ' ')
  mem=$(echo "$out" | grep -oE 'footprint_mb=[0-9]+' | tail -1)
  err=$(echo "$out" | grep -oE 'libc\+\+abi.*|Segmentation.*|FATAL.*' | head -1)
  ok=OK; { [ $code -ne 0 ] || ! echo "$line" | grep -q PASS; } && { ok=BAD; bad=1; }
  echo "$ok $c seed=$seed exit=$code $line $mem $err"
done; done
exit $bad
