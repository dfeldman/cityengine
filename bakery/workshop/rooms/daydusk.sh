# daydusk.sh: the places of vn.txt by day and at dusk, one start each, the room memory of each start
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port; R=build/live/rooms-tools
for t in 14 dusk; do
  python3 tools/ml1-live.py start san-francisco --view=1 --no-build GP_SHOPDEBUG=1 GP_TIME=$t --at=rooms > $R/dd.$t.txt 2>&1
  python3 - $t <<'P'
import subprocess,sys
v=[l.strip() for l in open('build/live/rooms-tools/vn.txt') if l.strip()]
subprocess.run([sys.executable,'tools/ml1-live.py','shot',f'build/live/rooms-tools/dd.{sys.argv[1]}.jpg',*v,'--at=rooms','--w=860'],capture_output=True)
P
  python3 tools/ml1-live.py log --at=rooms --n=100000 2>&1 | tee build/live/rooms-tools/dd.log | grep -a 'on the GPU' | tail -1 >> $R/dd.$t.txt
  python3 tools/ml1-live.py stop --at=rooms >> $R/dd.$t.txt 2>&1
done; echo ALL >> $R/dd.dusk.txt
