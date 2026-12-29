#!/bin/bash
# run.sh jobs... (under img2glb's GPU lock)
cd ~/assetkit; exec 9>>.img2glb/gpu.lock; flock -w 3600 9; echo "bh $(date +%H:%M)" > .img2glb/gpu.owner
curl -s -m 2 http://127.0.0.1:8765/health | grep -q ok || mlmode 3d
tools/img2glb/.venv/bin/python /scratch/bh/gen.py "$@"
mkdir -p /scratch/bh/pic; ~/apps/blender-4.5.15-linux-x64/blender -b -P /scratch/bh/turn.py -- /scratch/bh/pic /scratch/bh/raw/*.glb 2>&1 | grep -E "BOX|Error"
echo ALLDONE
