#!/bin/bash
# guard.sh (on ml1): while evening.sh has the card, a game of ours that slips in is closed again
G=/scratch/ce/game
while [ -e $G/gpu-busy ]; do [ "$(mlmode current)" != off ] && pkill -f "^$G/.*cityride"; sleep 20; done
