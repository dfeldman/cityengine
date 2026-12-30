# mt.sh build TEST | run "args" : tests on ml1 in an own folder, straight out of the tree
P=/Users/OWNER/cityengine; O=/scratch/ce/people-test; T=/scratch/ce/people-test-m
if [ "$1" = build ]; then
ssh ml1.internal "mkdir -p $T/runtime; cd $T; for d in data src public; do ln -sfn \$(readlink -f $O/\$d) \$d; done; for d in assets tools engine; do ln -sfn \$(readlink -f $O/runtime/\$d) runtime/\$d; done"
rsync -a $P/runtime/geo $P/runtime/tests $P/runtime/tune ml1.internal:$T/runtime/
ssh ml1.internal "cd $T; CX=\$(ls /scratch/ce/tools/clang/bin/clang++ 2>/dev/null || echo g++); nice -n 10 \$CX -std=c++20 -O2 -ffp-contract=off -w -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/tests -Iruntime/engine/third_party/stb runtime/tests/$2.cpp -lz -lpthread -o $T/$2 2>&1 | grep -E 'error|undefined' | head; ls -la $T/$2"
else ssh ml1.internal "cd $T; $1"; fi
