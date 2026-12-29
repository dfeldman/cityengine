#!/bin/zsh
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
git log -1 --format='%h %ci' > build/live/trailer/COMMIT.txt; git status --short . | grep -v '^??' | wc -l >> build/live/trailer/COMMIT.txt
python3 tools/ml1-live.py start paris-centre --at=trailer --on=rent --mine=none 2>&1 | tail -5
python3 tools/ml1-live.py stop --at=trailer 2>&1 | tail -2
python3 build/live/trailer/freeze.py 2>&1 | tail -6
