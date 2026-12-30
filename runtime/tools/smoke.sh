#!/bin/bash
# Ride smokes with the exit code: a ride can print PASS then crash in teardown (2026-12-15: a static Ref released at library unload).
# usage: bash runtime/tools/smoke.sh [seconds=60] [city:quality ...]   (default: paris-centre/san-francisco x mobile/desktop, cite-mini mobile)
# RUN=godot (default) | engine (Metal, no window) | headless (the engine without a GPU) | web (Chromium; starts serve.mjs when nothing answers on :5230)
cd "$(dirname "$0")/../godot" || exit 1
G=${GODOT:-~/godot-tools/Godot.app/Contents/MacOS/Godot}
S=${1:-60}; shift; RUN=${RUN:-godot}
if [ $RUN = web ] && ! curl -so /dev/null localhost:5230; then node ../engine/tools/serve.mjs >/dev/null & srv=$!; trap 'kill $srv' EXIT; sleep 1; fi
runs=("$@"); [ ${#runs[@]} -eq 0 ] && runs=(paris-centre:mobile paris-centre:desktop san-francisco:mobile san-francisco:desktop cite-mini:mobile)
bad=0; cities=$(python3 ../tools/postbake/city_list.py --ids | tr '\n' ' ')
for r in "${runs[@]}"; do
  c=${r%%:*}; q=${r##*:}
  log=../build/smoke-$RUN-$c-$q.log  # kept for diagnosis; watchdog: smoke + 300s, or 180s with no output
  export GP_DECLARED=  # a read that no declaration covers (runtime/data/files) is BAD; a small test city has none
  case " $cities " in *" $c "*) GP_DECLARED=$PWD/../build/declared-$c-$q.txt; python3 ../tools/files.py guard "$c" "$q" "$GP_DECLARED" || bad=1;; esac
  case $RUN in
    engine) cmd=(../build/engine/cityride --offscreen --size=1280x800 --ride-smoke=$S --city=$c --quality=$q);;
    headless) cmd=(../build/engine/cityride --headless --ride-smoke=$S --city=$c --quality=$q);;
    web) cmd=(node ../engine/tools/web-run.mjs "ride-smoke=$S&city=$c&quality=$q&size=1280x800" --s=$((S + 280)));;
    *) cmd=($G --headless --path . -- --ride-smoke=$S --city=$c --quality=$q);;
  esac
  bash ../tools/capped.sh $((S + 300)) 180 "$log" "${cmd[@]}"; code=$?; out=$(cat "$log")
  line=$(echo "$out" | grep RIDE-SMOKE | tail -1 | grep -oE 'max_frame_ms=[0-9.]+|hold_s=[0-9.]+|nan=[0-9]+|stalls=[0-9]+|PASS|FAIL' | tr '\n' ' ')
  err=$(echo "$out" | grep -oE 'libc\+\+abi.*|PAGE (ERROR|CRASHED).*|RIDE-GPUERR.*|RIDE-SHADERS.*|Segmentation.*|FATAL.*' | head -1)
  ok=OK; { [ $code -ne 0 ] || ! echo "$line" | grep -q PASS; } && { ok=BAD; bad=1; }
  holes=$(echo "$out" | grep GP_UNDECLARED | sort -u)
  [ -n "$holes" ] && { ok=BAD; bad=1; echo "$holes" | head -20; }
  echo "$ok $c $q exit=$code $line $err"
done
exit $bad
