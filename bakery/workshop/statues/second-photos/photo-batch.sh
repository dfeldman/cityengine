#!/bin/bash
# PHOTO BATCH (statues): all with Trellis2. Needs the graphics card alone. Raw meshes go to /scratch/bh/raw; finished ones are skipped on a rerun.
# start:  bash /scratch/bh/photo-batch.sh > /scratch/bh/photo-batch.txt 2>&1      the caller switches modes: mlmode 3d before, mlmode off after
cd /scratch/bh; J=()
for n in g-montaigne sm-mi2 sm-dr sm-v1 sm-v2 sm-v3b sm-v4b sm-rhino g-edouard7 g-steinlen; do J+=($n:trellis2:1234); done
for n in $(ls cut | sed -n "s/^\(h-.*\)\.png$/\1/p"); do J+=($n:trellis2:1234); done     # later cut-outs, if any
J+=(g-montaigne:trellis2:7 sm-mi2:trellis2:7 sm-rhino:trellis2:7 g-edouard7:trellis2:7)     # a second try of the four that matter most
bash run.sh "${J[@]}"
