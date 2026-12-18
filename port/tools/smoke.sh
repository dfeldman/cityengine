#!/bin/bash
# Ride smokes with the exit code: a ride can print PASS then crash in teardown (2026-12-15: a static Ref released at library unload).
# usage: bash port/tools/smoke.sh [seconds=60] [city:quality ...]   (default: paris-centre/san-francisco x mobile/desktop, cite-mini mobile)
cd "$(dirname "$0")/../godot" || exit 1
G=${GODOT:-~/godot-tools/Godot.app/Contents/MacOS/Godot}
S=${1:-60}; shift
runs=("$@"); [ ${#runs[@]} -eq 0 ] && runs=(paris-centre:mobile paris-centre:desktop san-francisco:mobile san-francisco:desktop cite-mini:mobile)
bad=0
for r in "${runs[@]}"; do
  c=${r%%:*}; q=${r##*:}
  log=../build/smoke-$c-$q.log  # kept for diagnosis; watchdog: smoke + 300s, or 180s with no output
  bash ../tools/capped.sh $((S + 300)) 180 "$log" $G --headless --path . -- --ride-smoke=$S --city=$c --quality=$q; code=$?; out=$(cat "$log")
  line=$(echo "$out" | grep RIDE-SMOKE | tail -1 | grep -oE 'max_frame_ms=[0-9.]+|hold_s=[0-9.]+|nan=[0-9]+|stalls=[0-9]+|PASS|FAIL' | tr '\n' ' ')
  err=$(echo "$out" | grep -oE 'libc\+\+abi.*|Segmentation.*|FATAL.*' | head -1)
  ok=OK; { [ $code -ne 0 ] || ! echo "$line" | grep -q PASS; } && { ok=BAD; bad=1; }
  echo "$ok $c $q exit=$code $line $err"
done
exit $bad
