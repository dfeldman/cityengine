#!/bin/bash
# Foch: waits for a free card (no game, no picture batch, no speed test), then five Trellis runs under the common lock
cd ~/assetkit; exec 9>>.img2glb/gpu.lock; flock -w 20000 9; n=0
echo "foch $(date +%H:%M)" > .img2glb/gpu.owner; echo "CARD FREE $(date +%H:%M)"
curl -s -m 2 http://127.0.0.1:8765/health | grep -q ok || mlmode 3d >/dev/null 2>&1; for i in $(seq 60); do curl -s -m 2 http://127.0.0.1:8765/health | grep -q ok && break; sleep 5; done
tools/img2glb/.venv/bin/python /scratch/bh/gen.py foch-b:trellis2:1234 foch-a:trellis2:1234 foch-a:trellis2:7 foch-b:trellis2:7 foch-c:trellis2:1234
mlmode off >/dev/null 2>&1; echo "RUNS DONE $(date +%H:%M)"; flock -u 9
cd /scratch/bh; export CUDA_VISIBLE_DEVICES=
for f in raw/foch-*-trel-*.glb; do n=$(basename $f .glb); n=${n/-trel/}; nice -n 15 ~/apps/blender-4.5.15-linux-x64/blender -b -P solid.py -- $f raw/$n-solid.glb .003 2 45,90,135,180,225,270,315 pic/$n 2>&1 | grep PART | tail -1; done
echo ALLDONE
