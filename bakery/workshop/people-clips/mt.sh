# mt.sh build | run "args" ... : the motion test on ml1 out of the scratch copy
cd /private/tmp/claude-501/s/488744139080/scratchpad/riders2; P=/Users/OWNER/cityengine/.claude/worktrees/port-traced; T=/scratch/ce/people-test; G=/scratch/ce/game/people
if [ "$1" = build ]; then t=${2:-motion_test}
rsync -a --exclude crd.cpp wc/port/geo wc/port/tests wc/port/tune ml1.internal:$T/port/; [ -n "$FIRST" ] && rsync -aL $P/public/cities/sf-mini $P/public/cities/cite-mini ml1.internal:$T/public/cities/
ssh ml1.internal "cd $T && ln -sfn $G/port/engine/third_party port/engine/third_party; ln -sfn $G/port/assets port/assets; ln -sfn $G/src src; ln -sfn $G/data data; cp -r $G/port/tools port/ ; CX=\$(ls /scratch/ce/tools/clang/bin/clang++ 2>/dev/null || echo g++); CC_DIR=/scratch/ce/game/cc CC_JOBS=9 nice -n 15 python3 port/tools/cc.py \$CX -std=c++20 -O2 -ffp-contract=off -w -Iport/geo -Iport/geo/ride -Iport/geo/sim -Iport/tests -Iport/engine/third_party/stb port/tests/$t.cpp -lz -lpthread -o $T/$t 2>&1 | grep -E 'error|undefined' | head; ls -la $T/$t"
else ssh ml1.internal "cd $T; $1"; fi
