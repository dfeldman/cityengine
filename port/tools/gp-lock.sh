#!/bin/bash
# The shared build lock /tmp/gp-build.lock, stamped with the holder's pid so a dead holder's lock is cleared, not waited on forever.
# usage: source port/tools/gp-lock.sh; gp_lock [max_wait_s=3600] || exit 1; ...; gp_unlock
GP_LOCK=/tmp/gp-build.lock
gp_lock() {
  local max=${1:-3600} t0; t0=$(date +%s)
  until mkdir "$GP_LOCK" 2>/dev/null; do
    local p; p=$(cat "$GP_LOCK/pid" 2>/dev/null)
    if [ -n "$p" ] && ! kill -0 "$p" 2>/dev/null; then echo "gp_lock: clearing stale lock of dead pid $p" >&2; rm -f "$GP_LOCK/pid"; rmdir "$GP_LOCK" 2>/dev/null; continue; fi
    [ $(( $(date +%s) - t0 )) -ge "$max" ] && { echo "gp_lock: waited ${max}s for pid ${p:-unstamped}; giving up" >&2; return 1; }
    sleep 5
  done
  echo $$ > "$GP_LOCK/pid"
}
gp_unlock() { rm -f "$GP_LOCK/pid"; rmdir "$GP_LOCK" 2>/dev/null; }
