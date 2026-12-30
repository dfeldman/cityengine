#!/bin/bash
# tsan-run.sh: the game with ThreadSanitizer: every value that two threads touch without a lock, one of them writing. Runs on builder.internal, in the far copy of
# the repo (tools/world-snap-far.sh sends it): SNAP_FAR=snap-x bash tools/world-snap-far.sh run bash tools/tsan-run.sh [CITY] [SECONDS]
# clang's runtime for it is in the package libclang-rt-18-dev. J=6 compilers. Prints each pair of places in our code once, with how often; the full reports: build/tsan/f.*
set -uo pipefail
port="$(cd "$(dirname "$0")/.." && pwd)"; root="$(cd "$runtime/.." && pwd)"; out=$runtime/build/tsan; bin=$runtime/build/engine-tsan
city=${1:-san-francisco}; seconds=${2:-1}
export TZ=UTC CC=clang CXX=clang++ PATH=/scratch/ce/tools/bin:/scratch/ce/tools/cmake/bin:$PATH LD_LIBRARY_PATH=$root/lib ENGINE_KITS=$root/kits CC_JOBS=${J:-6} CC_ROOM=4
mkdir -p "$out"; rm -f "$out"/f.*
{ cmake -S "$runtime/engine" -B "$bin" -DSANITIZE=thread -DENGINE_NULL=OFF -DGL_SYS=/scratch/ce/tools/sys && cmake --build "$bin" --target world_snap -j "${J:-6}"; } > "$out/build.log" 2>&1 ||
  { grep -E "error|Error" "$out/build.log" | sort -u | head; echo "tsan: does not build ($out/build.log)"; exit 2; }
export SNAP_WAIT=1500
export TSAN_SYMBOLIZER_PATH=${TSAN_SYMBOLIZER_PATH:-$HOME/asan-rt/llvm/llvm-symbolizer}
TSAN_OPTIONS="halt_on_error=0:exitcode=0:history_size=4:log_path=$out/f:external_symbolizer_path=$TSAN_SYMBOLIZER_PATH" \
  "$bin/world_snap" ride "$city" "$seconds" > "$out/ride.txt" 2> "$out/ride.log" || { tail -2 "$out/ride.log"; echo "tsan: the ride failed"; }
python3 - "$out" <<'P'
import collections, glob, re, sys
c = collections.Counter()
for f in glob.glob(sys.argv[1] + "/f.*"):
    for rep in open(f, errors="replace").read().split("==================\n"):
        if "WARNING: ThreadSanitizer" not in rep: continue
        kind = re.search(r"ThreadSanitizer: ([^(\n]*)", rep)[1].strip(); places = []
        for part in re.split(r"\n\s*\n", rep)[:2]:   # the two accesses: the first line of each in our own sources
            m = [q for q in re.findall(r"/runtime/([\w./-]+:\d+)", part) if "third_party" not in q]; places.append(m[0] if m else "?")
        c[(kind, *sorted(places))] += 1
for k, n in c.most_common(): print(n, *k)
print("tsan:", sum(c.values()), "reports,", len(c), "pairs of places")
P
