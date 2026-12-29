# builds, then opens CITY with the statue print
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
for t in 1 2 3 4; do python3 tools/ml1-live.py build --at=statues > build/live/statues-build.log 2>&1 && break; echo "build failed"; sleep 60; done
tail -3 build/live/statues-build.log | cut -c1-300
python3 -c "
import sys; sys.argv=['x','status','--at=statues']
g={'__file__':'/Users/OWNER/cityengine/.claude/worktrees/port-traced/port/tools/ml1-live.py','__name__':'x'}; src=open('tools/ml1-live.py').read().split('if a[0] == ')[0]; exec(compile(src,'l','exec'),g); g['data']('$1')"
zsh build/live/statues-open.sh $1
echo ALLDONE
