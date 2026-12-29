cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
grep -E '^#|^(powell|powell2|hyde|truck|truck2)\|' build/live/trailer/shots.txt > build/live/trailer/shots_dbg.txt
scp -q -P RENTED_PORT build/live/trailer/shots_dbg.txt root@RENTED_HOST:/scratch/ce/game/trailer/
ssh -p RENTED_PORT root@RENTED_HOST "cd /scratch/ce/game/trailer; SHOTS=shots_dbg.txt nice python3 rec2.py cars 640x360 4 all"
