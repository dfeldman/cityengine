#!/bin/bash
# world-snap-far.sh: tools/world-snap.sh on builder.internal (Linux, 12 threads), so that this Mac stays free.
#   world-snap-far.sh save | check [--quick] | build | run CMD...     (as world-snap.sh; "run" is for any command in the far runtime/ folder)
# Float results differ between machines: the far copy has a baseline of its own (made from commit 0f33add5).
# It keeps everything in one folder there ($FAR) and touches nothing else. No GPU, no window: the GL build without its start.
set -uo pipefail
bash "$(dirname "$0")/need-binaries.sh" || exit 1   # before anything is sent there
HOST=${SNAP_HOST:-builder.internal}
SSH="ssh -o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=15 -o ServerAliveCountMax=4"
export RSYNC_RSH=$SSH
LIMIT_S=${LIMIT_S:-2400}   # the longest we wait for the work there
ASK_S=60                   # one question whether it is done
FAR=${SNAP_FAR:-snap-b}   # under the home folder there
repo="$(cd "$(dirname "$0")/../.." && pwd)"

send() {
  $SSH "$HOST" "mkdir -p $FAR/runtime $FAR/public $FAR/src" || exit 2
  # sources by content and without times: a file sent late must look new to make
  rsync -rLc --delete --exclude=/build --exclude=/golden --exclude=/assets --exclude='/godot/bin' --exclude='/godot/.godot' --exclude=node_modules \
    --exclude=__pycache__ "$repo/runtime/" "$HOST:$FAR/runtime/" || exit 2
  # data by size and time
  rsync -rLt --delete "$repo/runtime/assets/" "$HOST:$FAR/runtime/assets/" || exit 2
  rsync -rLt --delete --exclude='*.ts' "$repo/src/" "$HOST:$FAR/src/" || exit 2
  rsync -rLt --delete "$repo/data/" "$HOST:$FAR/data/" || exit 2
  rsync -rLt --delete --exclude=/devmaps --exclude=/trailer.mp4 --exclude='/cities/*-mini*' "$repo/public/" "$HOST:$FAR/public/" || exit 2
  # the two kits, which lie beside the repo in the home folder here (engine/app/kits_linux.cpp: ENGINE_KITS)
  $SSH "$HOST" "mkdir -p $FAR/kits/assetkit/public $FAR/kits/avatarkit/public/mh $FAR/kits/avatarkit/src/body"
  rsync -rLt "$HOME"/assetkit/public/{trees,plants,rocks} "$HOST:$FAR/kits/assetkit/public/" || exit 2
  rsync -rLt "$HOME/avatarkit/public/mh/" "$HOST:$FAR/kits/avatarkit/public/mh/" || exit 2
  rsync -t "$HOME/avatarkit/src/body/mhbase.json" "$HOST:$FAR/kits/avatarkit/src/body/" || exit 2
}

# the GL libraries are only linked, never used: they lie in a folder of their own, without the C library beside them there
send
if [ "${1:-check}" = run ]; then shift; $SSH "$HOST" "cd $FAR/runtime && $*"; exit; fi
# Detached there, with a log: a connection that dies neither stops the work nor holds us. We ask again until it is done or the time is up.
work="cd $FAR && mkdir -p lib && ln -sf /scratch/ce/tools/sysroot/usr/lib/x86_64-linux-gnu/lib{EGL,OpenGL,GLdispatch}.so.* lib/ && export LD_LIBRARY_PATH=\$PWD/lib ENGINE_KITS=\$PWD/kits CC_JOBS=12 CC_ROOM=4 PATH=/scratch/ce/tools/bin:/scratch/ce/tools/cmake/bin:\$PATH CC=clang CXX=clang++ J=${J:-12} CMAKE_FLAGS='-DENGINE_NULL=OFF -DGL_SYS=/scratch/ce/tools/sys' CITIES='${CITIES:-san-francisco paris-centre}'; bash runtime/tools/world-snap.sh $*"
$SSH "$HOST" "rm -f $FAR/far.done; { setsid nohup bash -s > $FAR/far.log 2>&1 < /dev/stdin & } ; sleep 1" <<< "($work); echo \$? > ~/$FAR/far.done" || exit 2
end=$((SECONDS + LIMIT_S))
until rc=$($SSH "$HOST" "timeout $ASK_S sh -c 'until [ -s $FAR/far.done ]; do sleep 2; done; cat $FAR/far.done'") && [ -n "$rc" ]; do
  [ $SECONDS -lt $end ] || { echo "world-snap-far: not done after $LIMIT_S s; its log: $HOST:$FAR/far.log"; exit 2; }
  sleep 2
done
$SSH "$HOST" "tail -${LINES_MOST:-40} $FAR/far.log"
exit "$rc"
