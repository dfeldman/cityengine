# mt.sh build | run "args" ... : the motion test on ml1 out of the scratch copy
cd /private/tmp/claude-501/s/488744139080/scratchpad/riders2; P=/Users/OWNER/cityengine; T=/scratch/ce/people-test; G=/scratch/ce/game/people
if [ "$1" = build ]; then t=${2:-motion_test}
rsync -a --exclude crd.cpp wc/runtime/geo wc/runtime/tests wc/runtime/tune ml1.internal:$T/runtime/; [ -n "$FIRST" ] && rsync -aL $P/public/cities/sf-mini $P/public/cities/cite-mini ml1.internal:$T/public/cities/
ssh ml1.internal "cd $T && ln -sfn $G/runtime/engine/third_party runtime/engine/third_party; ln -sfn $G/runtime/assets runtime/assets; ln -sfn $G/src src; ln -sfn $G/data data; cp -r $G/runtime/tools runtime/ ; CX=\$(ls /scratch/ce/tools/clang/bin/clang++ 2>/dev/null || echo g++); CC_DIR=/scratch/ce/game/cc CC_JOBS=9 nice -n 15 python3 runtime/tools/cc.py \$CX -std=c++20 -O2 -ffp-contract=off -w -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/tests -Iruntime/engine/third_party/stb runtime/tests/$t.cpp -lz -lpthread -o $T/$t 2>&1 | grep -E 'error|undefined' | head; ls -la $T/$t"
else ssh ml1.internal "cd $T; $1"; fi
