cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
while pgrep -f "ml1-live.py start paris-centre --at=genstat" >/dev/null; do sleep 3; done
A=(); while IFS= read -r l || [ -n "$l" ]; do A+=("$l"); done < build/live/genstat/cams.txt
python3 tools/ml1-live.py shot build/live/genstat/after5.jpg "${A[@]}" --at=genstat --w=1200
python3 tools/ml1-live.py stop --at=genstat
echo SHOTSDONE
