#!/bin/sh
# every (city, seed) in its own process (crowd.ts's module-global nextWalkerId): runtime/golden/sim-traffic.sh [steps=3000]
for c in cite-mini sf-mini; do for s in 1 2; do npx vite-node runtime/golden/sim-traffic.ts -- cities=$c seed0=$s seeds=1 "$@" | tail -1; done; done
