cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
M=--mine=geo/kiosk_racks.hpp,geo/furniture_fine2.hpp,geo/city_clutter.hpp,godot/src/affiches_port.h,godot/src/ground_port.h
python3 tools/ml1-live.py stop --at=kiosk; python3 tools/ml1-live.py start paris-centre --at=kiosk --on=rent $M --view=1 && zsh build/live/kiosk/shots.sh 3
python3 tools/ml1-live.py log --at=kiosk | grep FURNCLOSE | tail -3
python3 tools/ml1-live.py stop --at=kiosk; python3 tools/ml1-live.py start paris-centre --at=kiosk --on=rent --no-build --view=1 GP_TIME=night && zsh build/live/kiosk/shots.sh 4
python3 tools/ml1-live.py stop --at=kiosk
