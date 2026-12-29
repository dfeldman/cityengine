# opens the statues game as soon as a place is free: statues-open.sh CITY
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
for i in $(seq 60); do
  ssh ml1.internal 'D=/scratch/ce/game/statues; grep -q STATUE_PRINT $D/port/build/traced/run || sed -i "2i export GP_STATUE_PRINT=$D/at-'$1'.tsv" $D/port/build/traced/run; sed -i "s/at-.*tsv/at-'$1'.tsv/" $D/port/build/traced/run'
  python3 tools/ml1-live.py start $1 --at=statues --no-build > build/live/statues-open.log 2>&1 && { echo OPEN; exit; }
  sleep 20
done; echo GAVE UP
