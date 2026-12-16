#!/bin/sh
# every (city, seed) in its own process (crowd.ts's module-global nextWalkerId): port/golden/sim-transit.sh [steps=2400]
for c in sf-mini seguin-mini debussy-mini; do npx vite-node port/golden/sim-transit.ts -- cities=$c seed0=1 seeds=1 "$@" | tail -1; done
