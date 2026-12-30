#!/bin/bash
# check-far.sh: tools/check.sh on builder.internal (Linux, 12 threads), so that this Mac stays free.
#   [ONLY='regex'] [REMAKE=1] [J=10] check-far.sh        the run; prints what is not "ok" and the totals
#   LINES_ALL=1 check-far.sh                             prints every line
# world-snap-far.sh sends the tree; this adds what it leaves out: the small test maps (*-mini) and the old goldens.
# REMAKE=1 brings the remade records of runtime/tests/golden back here: look at git diff before you keep them.
set -uo pipefail
bash "$(dirname "$0")/need-binaries.sh" || exit 1   # before anything is sent there
here="$(cd "$(dirname "$0")" && pwd)"; repo="$(cd "$here/../.." && pwd)"
HOST=${SNAP_HOST:-builder.internal}
export SNAP_FAR=${SNAP_FAR:-snap-d}   # a folder of our own there
GOLDEN_MOST=${GOLDEN_MOST:-60m}       # an old golden above this size stays here
LIMIT_S=${LIMIT_S:-3000}              # the longest we wait
export RSYNC_RSH="ssh -o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=15 -o ServerAliveCountMax=4"
cd "$repo"; near=0; python3 runtime/tools/files.py check || near=1; python3 runtime/tools/files.py start --check > /dev/null || near=1   # these ask for files that only this machine has
bash "$here/world-snap-far.sh" run true || exit 2
rsync -rLt --include='/*-mini*/***' --exclude='*' "$repo/public/cities/" "$HOST:$SNAP_FAR/public/cities/" || exit 2
rsync -rLt --max-size="$GOLDEN_MOST" "$repo/runtime/golden/" "$HOST:$SNAP_FAR/runtime/golden/" || exit 2
# the Mac's home folder stands in some sources as a default: there it means this folder (world-snap-far.sh sends a changed file again)
fix="grep -rlI /Users/dfeldman/ runtime/tests runtime/base runtime/geo runtime/data runtime/tools | xargs sed -i -e s,/Users/dfeldman/cityengine,\$PWD,g -e s,/Users/dfeldman/assetkit,\$PWD/kits/assetkit,g -e s,/Users/dfeldman/avatarkit,\$PWD/kits/avatarkit,g"
# input of trig_test (made by node, which is not there) and the species files of treekit_test
[ -f runtime/build/trig.bin ] || node runtime/golden/trig.mjs > /dev/null
$RSYNC_RSH "$HOST" "mkdir -p $SNAP_FAR/runtime/build $SNAP_FAR/kits/assetkit/tools"
rsync -t runtime/build/trig.bin "$HOST:$SNAP_FAR/runtime/build/" || exit 2
rsync -rLtm --include='/*gen/' --include='/*gen/species/' --include='/*gen/*.json' --include='/*gen/species/*.json' --exclude='*' "$HOME/assetkit/tools/" "$HOST:$SNAP_FAR/kits/assetkit/tools/" || exit 2
work="cd $SNAP_FAR && $fix; export FAR=1 PATH=/scratch/ce/tools/bin:\$PATH ENGINE_KITS=\$PWD/kits J=${J:-10} KEEP=${KEEP-} REMAKE=${REMAKE-} LIBS='${LIBS--lz}' ONLY='${ONLY-}'; [ -n \"\$REMAKE\" ] || unset REMAKE; [ -n \"\$KEEP\" ] || unset KEEP; bash runtime/tools/check.sh"
# Detached there, with a log: a connection that dies does not stop it. We ask again until it is done or the time is up.
$RSYNC_RSH "$HOST" "rm -f $SNAP_FAR/check.done; { setsid nohup bash -s > $SNAP_FAR/check.log 2>&1 < /dev/stdin & } ; sleep 1" <<< "($work); echo \$? > ~/$SNAP_FAR/check.done" || exit 2
end=$((SECONDS + LIMIT_S))
until rc=$($RSYNC_RSH "$HOST" "timeout 60 sh -c 'until [ -s $SNAP_FAR/check.done ]; do sleep 2; done; cat $SNAP_FAR/check.done'") && [ -n "$rc" ]; do
  [ $SECONDS -lt $end ] || { echo "check-far: not done after $LIMIT_S s; its log: $HOST:$SNAP_FAR/check.log"; exit 2; }
  sleep 2
done
mkdir -p "$repo/runtime/build"; log="$repo/runtime/build/check-far.log"
rsync -t "$HOST:$SNAP_FAR/check.log" "$log"
[ -z "${REMAKE-}" ] || rsync -rc "$HOST:$SNAP_FAR/runtime/tests/golden/" "$repo/runtime/tests/golden/"
if [ -n "${LINES_ALL-}" ]; then cat "$log"; else grep -aE '^(FAIL|COMPILE|MISSING|retired)|^       *[^ [].*' "$log" | cut -c1-200; fi
echo "check-far: $(grep -ac '^ok ' "$log") ok, $(grep -ac '^FAIL' "$log") failed; all of it in $log"
exit $((rc | near))
