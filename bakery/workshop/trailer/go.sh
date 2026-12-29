#!/bin/zsh
# freeze (only when the program is to be made again), then a pass of small pictures
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
R=(ssh -p RENTED_PORT root@RENTED_HOST); T=/scratch/ce/game/trailer
scp -q -P RENTED_PORT build/live/trailer/{rec.py,shots.txt} root@RENTED_HOST:$T/
$R "cd $T && nice python3 rec.py ${1:-still} ${2:-640x360} ${3:-1} ${4:-all} $5"
