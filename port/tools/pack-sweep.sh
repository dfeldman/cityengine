#!/bin/bash
# Data-pack inventory (ASSETS.md Inventory): the pack sweep for each city and quality, then the lists, then the packs.
#   bash port/tools/pack-sweep.sh [city ...]        (default: paris-centre san-francisco; takes the gp lock per Godot run)
# Each sweep (main.gd --pack-sweep) runs every tile of the city through the ride's own tile build with GP_FILELOG=1 and
# an empty GP_TEXCACHE; the logs go to port/build/packs/logs/<city>-<quality>-sweep.txt (rides' GP_FILE logs dropped in
# the same folder as <city>-<quality>-<anything>.txt are read too). Then pack-lists.py and build-packs.py write
# port/build/packs. Nothing is uploaded. SKIP_SWEEP=1 rebuilds lists and packs from the logs already there.
cd "$(dirname "$0")/../godot" || exit 1
source ../tools/gp-lock.sh
G=${GODOT:-~/godot-tools/Godot.app/Contents/MacOS/Godot}
OUT=../build/packs; LOGS=$OUT/logs; mkdir -p $LOGS
cities=("$@"); [ ${#cities[@]} -eq 0 ] && cities=(paris-centre san-francisco)
bad=0
if [ -z "$SKIP_SWEEP" ]; then
  for c in "${cities[@]}"; do for q in mobile desktop; do
    gp_lock 7200 >/dev/null || exit 1; tc=$(mktemp -d); t0=$(date +%s)
    GP_TEXCACHE=$tc GP_FILELOG=1 bash ../tools/capped.sh ${SWEEP_MAX:-14400} 600 $LOGS/$c-$q-sweep.log $G --headless --path . -- --pack-sweep --city=$c --quality=$q; code=$?
    gp_unlock; rm -rf "$tc"
    grep '^GP_FILE' $LOGS/$c-$q-sweep.log > $LOGS/$c-$q-sweep.txt
    echo "sweep $c $q exit=$code $(( $(date +%s) - t0 ))s files=$(wc -l < $LOGS/$c-$q-sweep.txt) $(grep -oE 'SWEEP done.*' $LOGS/$c-$q-sweep.log | cut -c1-160)"
    [ $code -ne 0 ] && bad=1
  done; done
fi
python3 ../tools/pack-lists.py --logs $LOGS --out $OUT/lists || exit 1
L=$OUT/lists; B="python3 ../tools/build-packs.py pack --out $OUT"
$B --id shared --kind shared --city "" --name Shared --list $L/shared.txt | tail -1 || bad=1
$B --id paris-basic --kind basic --city paris-centre --name Paris --list $L/paris-centre-basic.txt --requires shared | tail -1 || bad=1
$B --id paris-advanced --kind advanced --city paris-centre --name Paris --list $L/paris-centre-advanced.txt --requires paris-basic | tail -1 || bad=1
$B --id sf-basic --kind basic --city san-francisco --name "San Francisco" --list $L/san-francisco-basic.txt --requires shared | tail -1 || bad=1
$B --id sf-advanced --kind advanced --city san-francisco --name "San Francisco" --list $L/san-francisco-advanced.txt --requires sf-basic | tail -1 || bad=1
python3 ../tools/build-packs.py index --out $OUT | tail -1
exit $bad
