cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
while pgrep -f "^zsh build/live/statues-sf3.sh" >/dev/null; do sleep 3; done
zsh build/live/statues-open.sh paris-centre
python3 build/live/statue-shots.py paris-centre build/live/sr3.jpg jean-leclaire l-epopee-de-defense-polonaise lion-au-serpent monument-a-eugene-flachat sainte-germaine l-histoire statue-equestre-du-duc-d-orleans:60 "ll=48.857955,2.341934 bearing=306 dist=13 up=8 aim=8.5" "ll=48.857955,2.341934 bearing=290 dist=45 up=4 aim=6" charles-baudelaire enfants-du-monde-01::2 la-grande-ombre-l-ombre
python3 tools/ml1-live.py stop --at=statues
