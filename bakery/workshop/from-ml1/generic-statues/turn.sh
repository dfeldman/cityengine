#!/bin/bash
# waits WITHOUT the lock until the card has been quiet (no game, no gpu-busy, mode off) for 1 minute, after foch-run.sh, then runs props.sh; gives up after 3 h
cd /scratch/bh/genstat; q=0; for i in $(seq 1 720); do
 if pgrep -f "^(timeout [0-9]+ )?/scratch/ce/game/.*cityride" >/dev/null || pgrep -f "^bash foch-run.sh" >/dev/null || [ -e /scratch/ce/game/gpu-busy ] || [ "$(mlmode current)" != off ]; then q=0; else q=$((q+1)); fi
 [ $q -ge 4 ] && { echo "start $(date)"; exec bash props.sh "$@"; }; sleep 15; done; echo "GAVE UP $(date)"
