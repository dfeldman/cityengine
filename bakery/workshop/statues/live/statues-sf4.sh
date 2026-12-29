cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
for i in $(seq 200); do grep -q PDONE build/live/sf3.log && break; sleep 10; done
python3 build/live/statue-shots.py san-francisco build/live/f3.jpg "ll=37.785213,-122.500396 bearing=230 dist=11 up=2 aim=4" "ll=37.78469,-122.499822 bearing=319 dist=11 up=2 aim=4" "ll=37.78475,-122.50055 who=sf-thinker bearing=45 dist=9 up=2 aim=2.5" "ll=37.78475,-122.50055 bearing=45 dist=30 up=2 aim=4"
echo F3DONE
