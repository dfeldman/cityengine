#!/bin/bash
# Build and run the runtime/tests that check.sh runs, on wasm32 under node (or natively, for a baseline).
# Run from anywhere:  bash runtime/engine/tools/wasm-geo-tests.sh [name-regex]
#   MODE=wasm|native   wasm (default) or a clang++ baseline in runtime/build/wasm-tests/native
#   J=4                builds/runs in parallel
#   FMA=0              wasm without -DGEO_EXACT_FMA, i.e. as the game ships: ~9 tests then fail on last-bit differences (geo/v8_fma.hpp); output in wasm-tests/nofma/
#   EXTRA=1            also run building_test and ride_big_test (not in check.sh's list)
# Outputs: runtime/build/wasm-tests/[native/]{<test>.cjs,<test>.err,<test>[_args].log,results.txt}
# The run list, arguments and pass/fail rule are check.sh's; goldens are not generated here (check.sh does that).
set -u
cd "$(dirname "$0")/../../.."
J=${J:-4}
MODE=${MODE:-wasm}
ONLY=${1:-.}
STACK=8MB          # main thread shadow stack (native main thread: 8 MB)
THREAD_STACK=2MB   # emscripten's default is 64 KB, too small for tile parsing on workers
NODE_STACK=${NODE_STACK:-}  # V8 call stack in KB (--stack-size). Empty = node default (~1 MB, like a browser)
POOL=8             # city_data.hpp uses up to 8 loader threads
INC="-Iruntime/base -Iruntime/geo -Iruntime/tests -Iruntime/godot/src"
OUT=runtime/build/wasm-tests
[ "$MODE" = native ] && OUT=$OUT/native
[ "$MODE" = wasm ] && [ "${FMA:-1}" != 1 ] && OUT=$OUT/nofma
mkdir -p "$OUT"

if [ "$MODE" = wasm ]; then
  [ -n "${EMSDK:-}" ] || source "$HOME/sokol-tools/emsdk/emsdk_env.sh" >/dev/null 2>&1
  command -v em++ >/dev/null || { echo "em++ not found"; exit 2; }
  CXX="em++ -std=c++17 -O2 -ffp-contract=off -fwasm-exceptions -pthread -sUSE_ZLIB=1 -sNODERAWFS=1 -sEXIT_RUNTIME=1
    -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4GB -sSTACK_SIZE=$STACK -sDEFAULT_PTHREAD_STACK_SIZE=$THREAD_STACK
    -sPTHREAD_POOL_SIZE=$POOL -sSTACK_OVERFLOW_CHECK=1 -Wno-pthreads-mem-growth $INC"
  [ "${FMA:-1}" = 1 ] && CXX="$CXX -DGEO_EXACT_FMA"
  EXT=.cjs   # the repo's package.json says "type": "module"
  RUN="node${NODE_STACK:+ --stack-size=$NODE_STACK}"
  # datafs_test builds its packs with std::system(), which wasm does not have: route it through node's child_process.
  cat > "$OUT/system_shim.hpp" <<'EOF'
#include <cstdlib>
#include <emscripten.h>
EM_JS_DEPS(geo_sh_deps, "$UTF8ToString");
EM_JS(int, geo_sh, (const char* c), {
  try { require('child_process').execSync(UTF8ToString(c), {stdio: 'inherit'}); return 0; } catch (e) { return e.status || 1; }
});
namespace std { using ::geo_sh; }
#define system(x) geo_sh(x)
EOF
else
  CXX="clang++ -std=c++17 -O2 -ffp-contract=off $INC"
  EXT=""
  RUN=""
fi

eval "$(sed -n '/^RUNS=(/,/^)/p' runtime/tools/check.sh)"
[ "${EXTRA:-0}" = 1 ] && RUNS+=("building_test|" "ride_big_test|paris-centre" "ride_big_test|san-francisco")
sel=()
for r in "${RUNS[@]}"; do t=${r%%|*}; t=${t##* }; echo "$t ${r#*|}" | grep -Eq -- "$ONLY" && sel+=("$r"); done
[ ${#sel[@]} -gt 0 ] || { echo "no test matches $ONLY"; exit 2; }

throttle() { while [ "$(jobs -rp | wc -l)" -ge "$J" ]; do sleep 0.2; done; }

built=" "
for r in "${sel[@]}"; do
  t=${r%%|*}; t=${t##* }
  case "$built" in *" $t "*) continue ;; esac
  built="$built$t "
  rm -f "$OUT/$t$EXT" "$OUT/$t.err"
  extra=""; [ "$MODE" = wasm ] && [ "$t" = datafs_test ] && extra="-include $OUT/system_shim.hpp"
  lz="-lz"; [ "$MODE" = wasm ] && lz=""
  ( $CXX $extra "runtime/tests/$t.cpp" $lz -o "$OUT/$t$EXT" 2> "$OUT/$t.err" || { echo "COMPILE FAIL $t"; rm -f "$OUT/$t$EXT"; } ) &
  throttle
done
wait

one() {  # index run
  local r=$2 pre args t env="" key log rc bad stat line
  pre=${r%%|*}; args=${r#*|}; t=${pre##* }
  [ "$pre" != "$t" ] && env=${pre% *}
  if [ ! -f "$OUT/$t$EXT" ]; then
    echo "FAIL  $t $args: did not compile ($(grep -m1 'error' "$OUT/$t.err"))" > "$OUT/.res.$1"; return
  fi
  key=$t$(echo "${env:+_$env}${args:+_$args}" | tr -c 'A-Za-z0-9_=\n-' '_')
  log=$OUT/$key.log
  # shellcheck disable=SC2086
  /usr/bin/time -l -o "$OUT/$key.time" true 2>/dev/null
  bash runtime/tools/capped.sh "${CHECK_MAX:-1800}" "${CHECK_IDLE:-900}" "$log" \
    /usr/bin/time -l -o "$OUT/$key.time" env $env $RUN "$OUT/$t$EXT" $args; rc=$?
  stat=$(awk '/ real /{s=$1} /maximum resident set size/{m=$1} END{printf "%ss %dMB", s, m/1048576}' "$OUT/$key.time")
  bad=$(grep -E " 0/0 |[1-9][0-9]* (failed|failures|mismatch)|FAIL" "$log" | grep -vE " 0 (failed|failures|mismatch)" | head -1 | cut -c1-200)
  if [ $rc -ne 0 ] || [ -n "$bad" ]; then
    line=${bad:-$(grep -vE '^ *at |^$' "$log" | grep -iE -m1 'abort|error|exceeded|out of bounds' | cut -c1-200)}
    echo "FAIL  ${env:+$env }$t $args (rc=$rc, $stat): ${line:-$(tail -1 "$log" | cut -c1-200)}" > "$OUT/.res.$1"
  else
    echo "ok    ${env:+$env }$t $args ($stat): $(tail -1 "$log" | cut -c1-90)" > "$OUT/.res.$1"
  fi
  cat "$OUT/.res.$1"
}

rm -f "$OUT"/.res.*
i=0
for r in "${sel[@]}"; do
  one $i "$r" &
  i=$((i + 1))
  throttle
done
wait

: > "$OUT/results.txt"
for ((k = 0; k < i; k++)); do cat "$OUT/.res.$k" >> "$OUT/results.txt"; done
rm -f "$OUT"/.res.*
nfail=$(grep -c '^FAIL' "$OUT/results.txt")
echo "$MODE: $((i - nfail)) passed, $nfail failed of $i runs ($OUT/results.txt)"
[ "$nfail" -eq 0 ]
