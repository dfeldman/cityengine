#!/bin/bash
# make.sh DIR [render.py options] -- the shop rooms from nothing: renders what DIR lacks (a few rooms a Blender, one Blender at a time, in the machine's queue for heavy jobs), then tones them. Then: pack.py DIR
H=$(cd "$(dirname "$0")" && pwd); B=${BLENDER:-/opt/homebrew/bin/blender}; P=${BPY:-$(ls -d /Applications/Blender.app/Contents/Resources/*/python/bin/python3.?? | head -1)}; D=$1; shift
Q="python3 $H/../../runtime/tools/heavy.py 2"; [ -f "$H/../../runtime/tools/heavy.py" ] || Q=
# On ml1: SHOP_SCANS=.../traced BLENDER=/scratch/blender/now/blender BPY=$(ls /scratch/blender/now/*/python/bin/python3.??) ./make.sh DIR --threads=16 --spp=160   (--gpu=optix if nothing else holds its GPU; CYCLES_CONCURRENT_STATES_FACTOR=0.3 keeps that small)
while :; do
  O=$($Q nice -n 19 "$B" -b --factory-startup -P "$H/render.py" -- --out="$D" "$@" 2>&1); echo "$O" | grep -E "^ROOM |FAILED|Error"
  echo "$O" | grep -q "^MORE" || break
done
nice -n 19 "$P" "$H/tone.py" --in="$D" | grep -c TONED
