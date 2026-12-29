cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
while pgrep -f "^zsh build/live/statues-paris4.sh" >/dev/null; do sleep 3; done
zsh build/live/statues-open.sh paris-centre
python3 build/live/statue-shots.py paris-centre build/live/sr5.jpg "ll=48.8540,2.3446 bearing=298 dist=40 up=2 aim=-3" "ll=48.8540,2.3446 bearing=298 dist=22 up=-1 aim=-3" "ll=48.8540,2.3446 bearing=118 dist=40 up=2 aim=-3"
python3 tools/ml1-live.py stop --at=statues
