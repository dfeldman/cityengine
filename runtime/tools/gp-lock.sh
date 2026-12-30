#!/bin/bash
# The shared build lock /tmp/gp-build.lock, stamped with the holder's pid so a dead holder's lock is cleared, not waited on forever.
# usage: source runtime/tools/gp-lock.sh; gp_lock [max_wait_s=3600] || exit 1; ...; gp_unlock
#
# Clearing a dead holder's lock happens inside a second short lock (GP_LOCK.clear) and re-reads the pid there, so two
# waiters that both see the same dead pid cannot remove a lock one of them has just taken. Waiters leave a marker
# (GP_LOCK.wait.<pid>); gp_unlock yields GP_LOCK_YIELD seconds when anyone waits, so a script that unlocks and
# re-locks in a loop cannot starve the others (they poll every 5 s).
GP_LOCK=/tmp/gp-build.lock
GP_LOCK_YIELD=${GP_LOCK_YIELD:-7}
_gp_clear_stale() {  # $1: the dead pid seen
  mkdir "$GP_LOCK.clear" 2>/dev/null || return 0
  local now; now=$(cat "$GP_LOCK/pid" 2>/dev/null)
  if [ "$now" = "$1" ] && ! kill -0 "$1" 2>/dev/null; then
    echo "gp_lock: clearing stale lock of dead pid $1" >&2; rm -f "$GP_LOCK/pid"; rmdir "$GP_LOCK" 2>/dev/null
  fi
  rmdir "$GP_LOCK.clear" 2>/dev/null
  # a .clear left by a killed clearer: remove it when old
  return 0
}
gp_lock() {
  local max=${1:-3600} t0; t0=$(date +%s)
  local mark="$GP_LOCK.wait.$$"
  until mkdir "$GP_LOCK" 2>/dev/null; do
    touch "$mark"
    local p; p=$(cat "$GP_LOCK/pid" 2>/dev/null)
    if [ -n "$p" ] && ! kill -0 "$p" 2>/dev/null; then _gp_clear_stale "$p"; continue; fi
    if [ -d "$GP_LOCK.clear" ] && [ -n "$(find "$GP_LOCK.clear" -maxdepth 0 -mmin +1 2>/dev/null)" ]; then rmdir "$GP_LOCK.clear" 2>/dev/null; fi
    [ $(( $(date +%s) - t0 )) -ge "$max" ] && { rm -f "$mark"; echo "gp_lock: waited ${max}s for pid ${p:-unstamped}; giving up" >&2; return 1; }
    sleep 5
  done
  echo $$ > "$GP_LOCK/pid"
  rm -f "$mark"
}
gp_unlock() {
  rm -f "$GP_LOCK/pid"; rmdir "$GP_LOCK" 2>/dev/null
  # yield to live waiters (stale markers of dead waiters are dropped)
  local m w=0
  for m in $(find "$(dirname "$GP_LOCK")" -maxdepth 1 -name "$(basename "$GP_LOCK").wait.*" 2>/dev/null); do  # (find, not a glob: zsh errors on no match)
    if kill -0 "${m##*.}" 2>/dev/null; then w=1; else rm -f "$m"; fi
  done
  [ "$w" = 1 ] && sleep "$GP_LOCK_YIELD"
  return 0
}
