#!/bin/bash
# on builder.internal, the only thing ml1's key may run there: preprocessed text in, object out (tools/cc.py). Asked with: compiler, language, flags. 75: no room now, compile at home
LEAST_GB=5   # memory that must be free before one more compiler starts here
set -f; set -- $SSH_ORIGINAL_COMMAND
[ "$1" = ping ] && { echo pong; exit 0; }
case "$1" in clang|clang++) ;; *) echo "far-cc: no" >&2; exit 76;; esac
[ $(( $(awk '/MemAvailable/{print $2}' /proc/meminfo) >> 20 )) -ge $LEAST_GB ] || exit 75
t=$(mktemp -d /scratch/ce/tmp.XXXXXX) || exit 75; trap 'rm -rf $t' EXIT
cc=$1; lang=$2; shift 2
cat > $t/in; nice /scratch/ce/tools/bin/$cc "$@" -x $lang -c $t/in -o $t/o; r=$?; [ $r = 0 ] && cat $t/o; exit $r
