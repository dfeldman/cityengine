#!/bin/bash
# asan-far.sh: the game and the tests with AddressSanitizer on builder.internal. It finds every use of freed memory, of a
# dead temporary and of a place outside its array, also where the result happens to look right on one machine.
#   asan-far.sh            all: build, world_snap and a hands-off ride in both cities, the tests
#   asan-far.sh game       without the tests;  asan-far.sh tests: only they (ONLY='regex' as in check.sh)
# RIDE=600 seconds of each ride, J=4 compilers and tests at once, CITIES="paris-centre", QUICK=--quick for fewer tiles.
# Prints each fault once with its place; ends with 1 if there is any, with 2 if something did not build or run.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; repo="$(cd "$here/../.." && pwd)"
HOST=${SNAP_HOST:-builder.internal}
export SNAP_FAR=${SNAP_FAR:-snap-asan}   # a folder of our own there; new ones start as a copy of $SEED
SEED=${SEED:-snap-b}
ROOM_THERE=/scratch/ce                   # where the folder really lies (15 GB: the home disk there is too small), with a link in the home folder
LIMIT_S=${LIMIT_S:-10800}                # the longest we wait
SSH="ssh -o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=15 -o ServerAliveCountMax=4"
export RSYNC_RSH=$SSH
F=$SNAP_FAR

$SSH "$HOST" "test -d $F || { cp -a $SEED $ROOM_THERE/$F && rm -rf $ROOM_THERE/$F/runtime/build && ln -s $ROOM_THERE/$F $F; }" || exit 2
bash "$here/world-snap-far.sh" run true || exit 2
# what world-snap-far.sh leaves out and the tests read: the small maps and the goldens
rsync -rLt --include='/*-mini*/***' --exclude='*' "$repo/public/cities/" "$HOST:$F/public/cities/" || exit 2
rsync -rLt --max-size=60m "$repo/runtime/golden/" "$HOST:$F/runtime/golden/" || exit 2
# input of trig_test (made by node, which is not there) and the species files of treekit_test
(cd "$repo" && mkdir -p runtime/build && { [ -f runtime/build/trig.bin ] || node runtime/golden/trig.mjs > /dev/null; } && $SSH "$HOST" "mkdir -p $F/runtime/build" && rsync -t runtime/build/trig.bin "$HOST:$F/runtime/build/") || exit 2
(cd "$HOME/assetkit" && rsync -rLtR tools/*gen/species tools/*gen/*.json "$HOST:$F/kits/assetkit/") || exit 2
(cd "$repo" && rsync -rLtR --exclude=node_modules --include='*/' --include='*.json' --exclude='*' tools/sftrees "$HOST:$F/") || exit 2
# Detached there, with a log: a connection that dies does not stop it.
work="cd $F && RIDE=${RIDE:-600} J=${J:-4} QUICK=${QUICK-} CITIES='${CITIES:-san-francisco paris-centre}' ONLY='${ONLY-}' KEEP='${KEEP-}' bash runtime/tools/asan-run.sh ${1:-all}"
$SSH "$HOST" "rm -f $F/asan.done; { setsid nohup bash -s > $F/asan.log 2>&1 < /dev/stdin & } ; sleep 1" <<< "($work); echo \$? > ~/$F/asan.done" || exit 2
end=$((SECONDS + LIMIT_S))
until rc=$($SSH "$HOST" "timeout 60 sh -c 'until [ -s $F/asan.done ]; do sleep 2; done; cat $F/asan.done'") && [ -n "$rc" ]; do
  [ $SECONDS -lt $end ] || { echo "asan-far: not done after $LIMIT_S s; its log: $HOST:$F/asan.log"; exit 2; }
  sleep 2
done
$SSH "$HOST" "tail -${LINES_MOST:-150} $F/asan.log"
exit "$rc"
