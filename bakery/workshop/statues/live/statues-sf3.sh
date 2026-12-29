cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
zsh build/live/statues-go.sh san-francisco > build/live/so.txt 2>&1
S() { python3 build/live/statue-shots.py san-francisco "$@"; }
S build/live/f1.jpg "ll=37.7731029,-122.4414836 bearing=90 dist=22 up=1.7 aim=5" "ll=37.788,-122.40751 bearing=200 dist=45 up=2 aim=16" sf-thinker sf-el-cid sf-jeanne-darc
S build/live/f2.jpg "ll=37.7320,-122.5015 who=zoo.lion bearing=200 dist=10 up=2 aim=1" "ll=37.7327,-122.4987 who=zoo.bear bearing=200 dist=8 up=2 aim=0.8" "ll=37.7325,-122.5000 who=zoo.giraffe bearing=160 dist=16 up=2 aim=2" "ll=37.7325,-122.5000 who=zoo.flamingo bearing=160 dist=7 up=1.7 aim=0.7"
python3 tools/ml1-live.py who zoo 500 --at=statues > build/live/f-who.txt 2>&1
scp -q ml1.internal:/scratch/ce/game/statues/at-san-francisco.tsv build/live/; scp -q ml1.internal:/scratch/ce/game/statues/at-san-francisco.tsv.hosts build/live/
echo PDONE
