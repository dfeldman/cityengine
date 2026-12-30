#!/bin/bash
# The web program compiled on builder.internal: bash runtime/engine/tools/build-web-far.sh [SOURCE, a checkout or a frozen copy: this checkout]; WEB_FAR=folder there (web); ls shows the new files in SOURCE/runtime/build/engine-web.
# Without times (-c, no -t): a file sent late must look new to make. cmake runs each time: it lists the sources.
W=${WEB_FAR:-web}; cd "${1:-$(dirname "$0")/../../..}" || exit 1; mkdir -p runtime/build/engine-web
rsync -rlc --delete --exclude=/build --exclude=/assets --exclude=/golden --exclude=__pycache__ runtime/ builder.internal:$W/runtime/ && rsync -rlt runtime/assets/ui builder.internal:$W/runtime/assets/ || exit 1
ssh -n -o BatchMode=yes -o ServerAliveInterval=15 builder.internal "cd $W"'; source ~/tools/emsdk/emsdk_env.sh >/dev/null 2>&1; export PATH=/scratch/ce/tools/cmake/bin:$PATH; emcmake cmake -S runtime/engine -B runtime/build/engine-web 2>&1 | tail -2; cd runtime/build/engine-web && nice make -k -j12 > ../web.log 2>&1; r=$?; grep -E "error|undefined" ../web.log | cut -c1-300 | head -8; tail -1 ../web.log; echo BUILD $r; exit $r' || exit 1
rsync -t "builder.internal:$W/runtime/build/engine-web/cityride*.{html,js,wasm}" runtime/build/engine-web/ && ls -la runtime/build/engine-web | grep cityride | cut -c30-110
