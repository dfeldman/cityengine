#!/bin/bash
# props.sh (ml1): start  cd /scratch/bh/genstat && setsid nohup bash props.sh > log.txt 2>&1 < /dev/null &     stop after the running model: touch /scratch/bh/genstat/stop
# one FLUX round, ONE switch, one Modly run. models only: props.sh models [2] [NAME...]
cd /scratch/bh/genstat; PY=~/assetkit/tools/img2glb/.venv/bin/python; BUSY=/scratch/ce/game/gpu-busy; export PYTHONUNBUFFERED=1; rm -f stop
MINE=$($PY -c 'import common;print(common.MINE)')
until [ "$(mlmode current)" = off ] && ( set -C; echo "$MINE" > $BUSY ) 2>/dev/null; do sleep 30; done
trap 'if [ "$(cat $BUSY 2>/dev/null)" = "$MINE" ]; then case "$(mlmode current)" in image|3d) mlmode off >/dev/null;; esac; rm -f $BUSY; fi; echo "CARD FREE $(date)"' EXIT
while pgrep -f "^/scratch/ce/game/.*cityride" >/dev/null; do sleep 20; done     # games already running may finish; new ones are refused while gpu-busy is there
echo "card ours $(date)"
if [ "$1" != models ]; then mlmode image | tail -1; $PY pictures.py > pictures.txt 2>&1; tail -1 pictures.txt; [ -e stop ] && exit; else shift; fi
exec 9>>~/assetkit/.img2glb/gpu.lock; flock 9; echo "genstat $(date +%H:%M)" > ~/assetkit/.img2glb/gpu.owner
[ -s models.txt ] && cat models.txt >> models-old.txt; : > models.txt; setsid nohup $PY skins.py > skins.txt 2>&1 < /dev/null 9>&- &
echo "switch $(date)"; mlmode 3d > /dev/null 9>&-; echo "models $(date)"; $PY models.py "$@" >> models.txt 2>&1; echo "MODELSDONE" >> models.txt; tail -2 models.txt
