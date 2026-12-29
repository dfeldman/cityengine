# mt.sh build TEST | run "args" : tests on ml1 in an own folder, straight out of the tree
P=/Users/OWNER/cityengine/.claude/worktrees/port-traced; O=/scratch/ce/people-test; T=/scratch/ce/people-test-m
if [ "$1" = build ]; then
ssh ml1.internal "mkdir -p $T/port; cd $T; for d in data src public; do ln -sfn \$(readlink -f $O/\$d) \$d; done; for d in assets tools engine; do ln -sfn \$(readlink -f $O/port/\$d) port/\$d; done"
rsync -a $P/port/geo $P/port/tests $P/port/tune ml1.internal:$T/port/
ssh ml1.internal "cd $T; CX=\$(ls /scratch/ce/tools/clang/bin/clang++ 2>/dev/null || echo g++); nice -n 10 \$CX -std=c++20 -O2 -ffp-contract=off -w -Iport/geo -Iport/geo/ride -Iport/geo/sim -Iport/tests -Iport/engine/third_party/stb port/tests/$2.cpp -lz -lpthread -o $T/$2 2>&1 | grep -E 'error|undefined' | head; ls -la $T/$2"
else ssh ml1.internal "cd $T; $1"; fi
