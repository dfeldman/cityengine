#!/usr/bin/env bash
# From our side: puts the kit, the cut-outs and the list on the rented machine, starts the work there, and brings every finished model back while it runs. The rented machine gets no key and never calls us.
#   go.sh setup HOST [PORT]     copy the kit and run setup.sh there (10 to 20 minutes)
#   go.sh run   HOST [PORT]     send new cut-outs, start the batch if it is not running, then fetch results every 30 s until BATCHDONE (stop and start as you like; only what is new is copied)
#   go.sh paint HOST [PORT]     the same for the colour pass (clean/*.glb -> paint/*.glb)
# HOST = user@address. Needs only ssh and rsync. Local folder: WORK (default /scratch/bh/rent on ml1, with cut/, list.txt, clean/); results in WORK/raw, WORK/paint, WORK/log.txt
set -euo pipefail
WHAT=$1; HOST=$2; PORT=${3:-22}; HERE=$(cd "$(dirname "$0")" && pwd); WORK=${WORK:-/scratch/bh/rent}; R=${REMOTE:-photo3d}
SSH="ssh -p $PORT -o StrictHostKeyChecking=accept-new -o ServerAliveInterval=20 -o ForwardAgent=no"; RS() { rsync -a --partial-dir=.part -e "$SSH" "$@"; }
mkdir -p "$WORK"/{cut,raw,clean,paint}
if [ "$WHAT" = setup ]; then $SSH "$HOST" "mkdir -p $R/kit"; RS "$HERE"/{setup.sh,batch.py,cutg.py} "$HOST:$R/kit/"; $SSH "$HOST" "QUANT=${QUANT:-Q5_K_M} bash $R/kit/setup.sh \$HOME/$R 2>&1 | tee $R/setup.txt | tail -n 25"; exit; fi
P=""; [ "$WHAT" = paint ] && P=--paint
RS "$HERE/batch.py" "$HOST:$R/"
START="cd $R; rm -f STOP; if [ -f pid ] && kill -0 \$(cat pid) 2>/dev/null; then echo already running; else : > batch.txt; nohup ext/venv/bin/python batch.py $P > batch.txt 2>&1 < /dev/null & echo \$! > pid; echo started; fi"
FIRST=1
while :; do
  { RS "$WORK/cut/" "$HOST:$R/cut/"; RS "$WORK/clean/" "$HOST:$R/clean/"; [ -f "$WORK/list.txt" ] && RS "$WORK/list.txt" "$HOST:$R/"; } || { echo "no link, trying again"; sleep 30; continue; }
  if [ $FIRST = 1 ]; then $SSH "$HOST" "$START" && FIRST=0; sleep 5; fi
  END=$($SSH "$HOST" "grep -c BATCHDONE $R/batch.txt; kill -0 \$(cat $R/pid) 2>/dev/null && echo alive || echo dead" | tr '\n' ' ') || END=""
  RS --exclude='.*' "$HOST:$R/raw" "$HOST:$R/paint" "$HOST:$R/log.txt" "$WORK/" 2>/dev/null || true
  echo "$(date +%H:%M:%S) raw $(find "$WORK/raw" -name '*.glb' ! -path '*/.part/*' | wc -l) painted $(find "$WORK/paint" -name '*.glb' ! -path '*/.part/*' | wc -l) | $(tail -n 1 "$WORK/log.txt" 2>/dev/null)"
  case "$END" in *dead*) case "$END" in 1*) echo ALLDONE; exit 0;; *) echo "the batch stopped early; the end of its output:"; $SSH "$HOST" "tail -n 15 $R/batch.txt"; exit 1;; esac;; esac
  sleep 30
done
