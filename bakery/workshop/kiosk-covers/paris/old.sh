cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
python3 tools/ml1-live.py start paris-centre --at=kioskold --on=rent --no-build --view=1
sed 's/--at=kiosk/--at=kioskold/; s/nth=1/nth=1/' build/live/kiosk/shots.sh > build/live/kiosk/shots-old.sh; zsh build/live/kiosk/shots-old.sh 0
python3 tools/ml1-live.py stop --at=kioskold
ssh -p RENTED_PORT root@RENTED_HOST "rm -rf /scratch/ce/game/kioskold"; ssh ml1.internal "rm -rf /scratch/ce/game/kioskold"
