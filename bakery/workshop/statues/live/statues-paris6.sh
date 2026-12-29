cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port; rm -f build/live/sr6*
zsh build/live/statues-go.sh paris-centre; grep "^built\|failed" build/live/statues-build.log | tail -2
python3 build/live/statue-shots.py paris-centre build/live/sr6.jpg monument-a-eugene-flachat l-histoire enfants-du-monde-01::2 jean-leclaire l-epopee-de-defense-polonaise lion-au-serpent
python3 tools/ml1-live.py stop --at=statues
