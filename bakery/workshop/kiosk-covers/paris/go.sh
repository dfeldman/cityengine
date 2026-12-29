cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
python3 tools/ml1-live.py start paris-centre --at=kiosk --on=rent --mine=geo/kiosk_racks.hpp,geo/furniture_fine2.hpp,geo/city_clutter.hpp,godot/src/affiches_port.h,godot/src/ground_port.h && python3 tools/ml1-live.py who NEWSSTAND 6000 ll=48.8566,2.3445 --at=kiosk
