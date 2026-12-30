#!/bin/bash
# asan-run.sh: the part of asan-far.sh that runs on the Linux machine, in the far copy of the repo. Args: all | game | tests.
# The full reports stay in runtime/build/asan/faults, one file per program; tools/asan-faults.py sorts them.
set -uo pipefail
cd "$(dirname "$0")/../.."
what=${1:-all}; root=$PWD; out=$root/runtime/build/asan; bin=$root/runtime/build/engine-asan
RIDE=${RIDE:-600}; J=${J:-4}; bad=0
CHECK=$out/check.log
BOTH_GB=20   # free memory from which both cities may run at once
mkdir -p lib; ln -sf /scratch/ce/tools/sysroot/usr/lib/x86_64-linux-gnu/lib{EGL,OpenGL,GLdispatch}.so.* lib/
export TZ=UTC CC=clang CXX=clang++ PATH=/scratch/ce/tools/bin:/scratch/ce/tools/cmake/bin:$PATH
export LD_LIBRARY_PATH=$root/lib ENGINE_KITS=$root/kits ENGINE_REPO=$root CC_JOBS=$J CC_ROOM=4 CC_KEEP_GB=6 SNAP_WAIT=900
export ASAN_SYMBOLIZER_PATH=${ASAN_SYMBOLIZER_PATH:-$HOME/asan-rt/llvm/llvm-symbolizer}
[ -x "$ASAN_SYMBOLIZER_PATH" ] || { echo "asan: no llvm-symbolizer at $ASAN_SYMBOLIZER_PATH (package llvm-18)"; exit 2; }
rm -rf "$out"; mkdir -p "$out/faults"
# One fault must not hide the next (halt_on_error=0). handle_abort: an exception nobody caught shows its place too. hard_rss_limit: others work on that machine. Leaks are not looked for.
export ASAN_OPTIONS=symbolize=0:halt_on_error=0:detect_leaks=0:detect_stack_use_after_return=1:detect_container_overflow=1:handle_abort=1:hard_rss_limit_mb=14000:log_exe_name=1:log_path=$out/faults/f

# the Mac's home folder stands in some sources as a default: there it means this folder (the next send puts them back)
grep -rlI /Users/dfeldman/ runtime/tests runtime/base runtime/geo runtime/data runtime/tools | grep -v asan-run | xargs -r sed -i -e "s,/Users/dfeldman/cityengine,$root,g" \
  -e "s,/Users/dfeldman/assetkit,$root/kits/assetkit,g" -e "s,/Users/dfeldman/avatarkit,$root/kits/avatarkit,g"

run() {   # run NAME CMD...: into its log, with its time
  local name=$1 t0=$SECONDS rc; shift
  bash runtime/tools/capped.sh 3600 1500 "$out/$name.log" "$@"; rc=$?
  echo "asan: $name $((SECONDS - t0)) s, rc $rc"
  [ $rc -eq 0 ] || { tail -2 "$out/$name.log" | cut -c1-300; touch "$out/failed"; }
}
city() {   # everything of one city, one after the other
  run "$1-tiles" "$bin/world_snap" tiles "$1" "runtime/tests/snap/tiles-$1.txt" ${QUICK-}
  run "$1-snapride" "$bin/world_snap" ride "$1" 10
  run "$1-ride" "$bin/cityride" --headless --ride-smoke="$RIDE" --city="$1" --quality=desktop
}
if [ "$what" != tests ]; then
  t0=$SECONDS
  { cmake -S runtime/engine -B "$bin" -DSANITIZE=address -DENGINE_NULL=OFF -DGL_SYS=/scratch/ce/tools/sys && cmake --build "$bin" --target cityride world_snap -j "$J" -- -k; } > "$out/build.log" 2>&1 ||
    { grep -E "error|Error" "$out/build.log" | sort -u | head -20; echo "asan: does not build ($out/build.log)"; exit 2; }
  echo "asan: build $((SECONDS - t0)) s"
  for c in ${CITIES:-san-francisco paris-centre}; do
    if [ "$(free -g | awk '/^Mem/{print $7}')" -ge $BOTH_GB ]; then city "$c" & sleep 60; else wait; city "$c"; fi
  done; wait
fi
if [ "$what" != game ]; then
  t0=$SECONDS
  SAN=address CLANG="python3 $root/runtime/tools/cc.py clang++" CHECK_MAX=2400 CHECK_IDLE=1500 J=$J bash runtime/tools/check.sh > "$CHECK" 2>&1
  echo "asan: tests $((SECONDS - t0)) s, $(grep -ac '^ok ' "$CHECK") ok, $(grep -ac '^FAIL' "$CHECK") failed (a failed test is check.sh's matter, a fault is ours)"
  grep -a '^COMPILE\|did not compile\|CAPPED' "$CHECK" | sort -u | head -20
fi
python3 runtime/tools/asan-faults.py "$out/faults" runtime/tools/asan-known.txt || bad=1
[ $bad = 0 ] && [ -e "$out/failed" ] && bad=2
exit $bad
