cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port; S() { python3 build/live/statue-shots.py paris-centre "$@"; }
W() { python3 tools/ml1-live.py who zoo 260 --at=statues; }
S build/live/s1.jpg "ll=48.8455,2.3617 who=zoo.giraffe bearing=200 dist=16 up=2 aim=2" "ll=48.8455,2.3617 bearing=250 dist=45 up=9 aim=2" "ll=48.8439,2.3593 who=zoo.flamingo bearing=20 dist=7 up=1.7 aim=0.7"
W > build/live/r-who1.txt 2>&1; sleep 25; W > build/live/r-who2.txt 2>&1
S build/live/s2.jpg "ll=48.8322,2.4180 who=zoo.giraffe bearing=200 dist=14 up=2 aim=2" "ll=48.8322,2.4165 who=zoo.elephant bearing=90 dist=14 up=2 aim=1.5" "ll=48.8311,2.4193 who=zoo.lion bearing=250 dist=9 up=2 aim=0.8"
W > build/live/r-who3.txt 2>&1; sleep 25; W > build/live/r-who4.txt 2>&1
S build/live/s3.jpg "ll=48.8669,2.35525 bearing=120 dist=16 up=1.7 aim=3" "ll=48.865965,2.355606 bearing=200 dist=7 up=1.7 aim=2" "ll=48.862685,2.316718 bearing=0 dist=12 up=1.7 aim=2" 48.864233,2.321251,330,8
echo PDONE
