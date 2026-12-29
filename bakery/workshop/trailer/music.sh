#!/bin/bash
# on ml1: takes the card's own lock (as own/turn.sh does), makes three pieces, gives the card back
O=/scratch/ce/trailer-music; mkdir -p $O; BUSY=/scratch/ce/game/gpu-busy; ME="trailer-music $$"; t=0
until ! pgrep -f "^(timeout [0-9]+ )?/scratch/ce/game/.*cityride" >/dev/null && ( set -C; echo "$ME" > $BUSY ) 2>/dev/null; do sleep 10; t=$((t+1)); [ $t -gt 540 ] && { echo NOPLACE $(cat $BUSY); exit 1; }; done
trap '[ "$(cat $BUSY 2>/dev/null)" = "$ME" ] && { mlmode off >> $O/mode.txt 2>&1; rm -f $BUSY; echo "CARD FREE $(date +%H:%M)"; }' EXIT
exec 9>>~/assetkit/.img2glb/gpu.lock; flock -w 1800 9 || { echo NOLOCK; exit 1; }; echo "card ours $(date +%H:%M)"
mlmode music > $O/mode.txt 2>&1 9>&-; sleep 5
gen() { curl -s -m 600 -o $O/$1.wav -H 'Content-Type: application/json' -d "$2" http://localhost:9000/api/music 9>&-; echo "$1 $(stat -c %s $O/$1.wav) $(file -b $O/$1.wav | cut -c1-80)"; }
T='"lyrics":"[instrumental]","duration":34,"format":"wav"'
gen a '{"caption":"instrumental, upbeat light indie pop, 120 bpm, bright plucked electric guitar, marimba, handclaps, punchy kick, round bass, starts at once with full rhythm, sunny bike ride, clean modern mix, no vocals",'"$T"',"seed":11}'
gen b '{"caption":"instrumental, playful nu-disco, 116 bpm, funky clean guitar, warm bass line, crisp drums, claps, airy synth, starts at once with full rhythm, joyful city trip, clean modern mix, no vocals",'"$T"',"seed":23}'
gen c '{"caption":"instrumental, cheerful acoustic folk pop, 124 bpm, strummed ukulele and acoustic guitar, accordion colour, stomps and claps, glockenspiel, starts at once with full rhythm, happy travel film, no vocals",'"$T"',"seed":37}'
echo DONE
