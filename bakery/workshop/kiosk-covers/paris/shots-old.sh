cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
L="ll=48.8713,2.3430 nth=1 what=NEWSSTAND"
python3 tools/ml1-live.py shot build/live/kiosk/s$1.jpg "$L dist=4.2 up=-.5 aim=-.7 bearing=0" "$L dist=9 up=-.5 aim=-.4 bearing=20" "$L dist=6 up=-.5 aim=-.4 bearing=150" "$L dist=2.4 up=-.5 aim=-.8 bearing=-12" --at=kioskold --w=1000 $2
