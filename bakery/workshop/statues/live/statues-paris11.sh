cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
for i in $(seq 400); do grep -q PDONE build/live/sf5.log && break; sleep 10; done
zsh build/live/statues-open.sh paris-centre
S() { python3 build/live/statue-shots.py paris-centre "$@"; }
V=("ll=48.8322,2.4180 who=zoo.giraffe bearing=200 dist=12 up=2 aim=2" "ll=48.8312,2.4188 who=zoo.elephant bearing=90 dist=13 up=2 aim=1.5" "ll=48.8311,2.4193 who=zoo.lion bearing=250 dist=8 up=2 aim=0.8" "ll=48.8455,2.3617 bearing=250 dist=40 up=9 aim=2")
S build/live/z1.jpg $V
python3 tools/ml1-live.py do "env GP_TIME=night" "wait 4" --at=statues
S build/live/z2.jpg $V[1] $V[3] "ll=48.85326,2.34361 bearing=10 dist=26 up=1.7 aim=11" "ll=48.849933,2.343998 bearing=160 dist=7 up=1.7 aim=2"
python3 tools/ml1-live.py stop --at=statues
echo PDONE
