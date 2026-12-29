cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
python3 build/live/trailer/freeze.py 2>&1 | tail -3
scp -q -P RENTED_PORT build/live/trailer/{shots.txt,shots_t.txt,rec.py} root@RENTED_HOST:/scratch/ce/game/trailer/
ssh -p RENTED_PORT root@RENTED_HOST "cd /scratch/ce/game/trailer; SHOTS=shots_t.txt nice python3 rec.py tun 640x360 4 all"
