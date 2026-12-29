cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
zsh build/live/statues-go.sh san-francisco > build/live/so.txt 2>&1
python3 build/live/statue-shots.py san-francisco build/live/f4.jpg "ll=37.785213,-122.500396 bearing=230 dist=12 up=2 aim=4" "ll=37.78469,-122.499822 bearing=319 dist=12 up=2 aim=4" "ll=37.788,-122.40751 bearing=200 dist=40 up=14 aim=17" "ll=37.7731029,-122.4414836 bearing=60 dist=16 up=1.7 aim=5"
python3 tools/ml1-live.py who zoo 900 --at=statues > build/live/f-who.txt 2>&1
python3 tools/ml1-live.py stop --at=statues
echo PDONE
