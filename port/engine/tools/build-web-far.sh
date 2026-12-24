#!/bin/bash
# The web build of a frozen copy (~/cr-web-frozen, refreshed by rsync from here) compiled on builder.internal; ls shows the new files. Without times (-c, no -t): a file sent late must look new to make.
cd ~/cr-web-frozen; rsync -rlc --delete --exclude=build --exclude=/assets --exclude=/golden port/ builder.internal:web/port/; rsync -rlt port/assets/ui builder.internal:web/port/assets/
ssh -o BatchMode=yes builder.internal 'cd ~/web; source ~/tools/emsdk/emsdk_env.sh >/dev/null 2>&1; export PATH=/scratch/ce/tools/cmake/bin:$PATH; [ -f port/build/engine-web/CMakeCache.txt ] || emcmake cmake -S port/engine -B port/build/engine-web 2>&1 | tail -3; cd port/build/engine-web && make -j12 > ../web.log 2>&1; echo BUILD $?; grep -E "error|undefined" ../web.log | cut -c1-300 | head -6; tail -1 ../web.log'
rsync -t "builder.internal:web/port/build/engine-web/cityride.*" port/build/engine-web/ && ls -la port/build/engine-web | grep "cityride\." | cut -c30-110
