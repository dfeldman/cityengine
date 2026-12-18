#!/bin/bash
# Run a command with a watchdog (macOS has no `timeout`). Kills the command and its children when it runs past MAX
# seconds, or when LOG has not grown for IDLE seconds (0 = no idle check). Exit 124 when killed; a CAPPED line goes to LOG.
# Sanitizer runs default to symbolize=0: macOS atos hangs for hours after a crash (2026-12-18); resolve pcs with
#   atos -o <bin> -l 0x100000000 <offsets from the "(bin:arm64+0x...)" frames>
# usage: bash port/tools/capped.sh MAX IDLE LOG cmd args...
MAX=$1 IDLE=$2 LOG=$3; shift 3
export ASAN_OPTIONS=${ASAN_OPTIONS:-symbolize=0} UBSAN_OPTIONS=${UBSAN_OPTIONS:-symbolize=0}
"$@" > "$LOG" 2>&1 &
pid=$!
t0=$(date +%s); last=$t0; size=-1; why=""
while kill -0 $pid 2>/dev/null; do
  sleep 2; now=$(date +%s)
  s=$(stat -f %z "$LOG" 2>/dev/null || echo 0)
  [ "$s" != "$size" ] && { size=$s; last=$now; }
  [ $((now - t0)) -ge "$MAX" ] && why="ran ${MAX}s"
  [ "$IDLE" -gt 0 ] && [ $((now - last)) -ge "$IDLE" ] && why="log idle ${IDLE}s"
  if [ -n "$why" ]; then
    pkill -TERM -P $pid 2>/dev/null; kill -TERM $pid 2>/dev/null; sleep 3
    pkill -KILL -P $pid 2>/dev/null; kill -KILL $pid 2>/dev/null
    wait $pid 2>/dev/null; echo "CAPPED: killed after $((now - t0))s ($why): $*" >> "$LOG"; exit 124
  fi
done
wait $pid
