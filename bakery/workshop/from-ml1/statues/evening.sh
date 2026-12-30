#!/bin/bash
# evening.sh (on ml1): the graphics card's long jobs one after another, no games meanwhile. Log: /scratch/bh/evening.txt
G=/scratch/ce/game; echo "photo models, building parts, FLUX pictures, since $(date '+%H:%M') UTC" > $G/gpu-busy
trap 'mlmode off; rm -f $G/gpu-busy; echo "END $(date)"' EXIT
for i in $(seq 60); do pgrep -f "^$G/.*cityride" >/dev/null || break; sleep 10; done; pkill -f "^$G/.*cityride"; sleep 5
echo "photo $(date)"; mlmode 3d; bash /scratch/bh/photo-batch.sh > /scratch/bh/photo-batch.txt 2>&1; tail -2 /scratch/bh/photo-batch.txt
echo "spike $(date)"; cd /scratch/ce/spike && timeout 7200 venv/bin/python jobs/gpu-round.py > jobs/gpu.txt 2>&1; tail -2 jobs/gpu.txt
echo "photo again, for later cut-outs $(date)"; bash /scratch/bh/photo-batch.sh > /scratch/bh/photo-batch-2.txt 2>&1; tail -2 /scratch/bh/photo-batch-2.txt
echo "flux $(date)"; cd /scratch/bh/flux/runtime && python3 tools/flux-round.py /scratch/bh/flux/out > /scratch/bh/flux/log.txt 2>&1; tail -3 /scratch/bh/flux/log.txt
