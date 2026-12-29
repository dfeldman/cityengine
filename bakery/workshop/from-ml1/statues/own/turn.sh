#!/bin/bash
# ownstat (ml1), LAST in the queue: cd /scratch/bh/own && setsid nohup bash turn.sh > log.txt 2>&1 < /dev/null &      stop: touch /scratch/bh/own/stop
# waits without a lock until the card is quiet for 2 min and nobody else is waiting for it, then at most 30 minutes of Trellis, mlmode off, lock away; again until every line of queue.txt has its mesh
cd /scratch/bh/own; PY=~/assetkit/tools/img2glb/.venv/bin/python; BUSY=/scratch/ce/game/gpu-busy; ME="ownstat $$"; rm -f stop; cp cut/*.png /scratch/bh/cut/; END=$(( $(date +%s) + ${HOURS:-10}*3600 ))
left(){ while IFS=: read -r n m s; do [ -n "$n" ] && [ ! -e /scratch/bh/raw/$n-trel-$s.glb ] && ! grep -q "^$n:$m:$s FAILED" models.txt 2>/dev/null && echo $n:$m:$s; done < queue.txt; }
free(){ ! pgrep -f "^(timeout [0-9]+ )?/scratch/ce/game/.*cityride" >/dev/null && ! pgrep -f "^(/bin/)?bash ([^ ]*/)?(turn|props|foch-run|rest|block|night|kiosk|photo-batch)\.sh" | while read -r p; do [ "$(readlink /proc/$p/cwd)" != /scratch/bh/own ] && echo $p; done | grep -q . && [ ! -e $BUSY ] && [ "$(mlmode current)" = off ] && [ "$(nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits)" -lt 1200 ]; }
give(){ [ "$(cat $BUSY 2>/dev/null)" = "$ME" ] && { mlmode off >/dev/null; rm -f $BUSY; echo "CARD FREE $(date +%H:%M)"; }; }; trap give EXIT
while L=$(left); [ -n "$L" ]; do q=0
 while [ $q -lt 8 ]; do [ -e stop ] && exit; [ $(date +%s) -gt $END ] && { echo "GAVE UP $(date +%H:%M)"; exit; }; if free; then q=$((q+1)); else q=0; fi; sleep 15; done
 ( set -C; echo "$ME" > $BUSY ) 2>/dev/null || continue
 echo "card ours $(date +%H:%M)"; exec 9>>~/assetkit/.img2glb/gpu.lock; flock 9; echo "ownstat $(date +%H:%M)" > ~/assetkit/.img2glb/gpu.owner; mlmode 3d >/dev/null 9>&-
 for i in $(seq 60); do curl -s -m 2 http://127.0.0.1:8765/health | grep -q ok && break; sleep 5; done
 timeout 1560 $PY /scratch/bh/gen.py $L >> models.txt 2>&1 9>&-; give; flock -u 9; tail -2 models.txt; sleep 300
done
echo RUNSDONE; cd /scratch/bh; bash solid-k.sh $(sed 's/:trellis2:/-trel-/' own/queue.txt)
