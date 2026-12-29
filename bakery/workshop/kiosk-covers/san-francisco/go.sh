cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
G="python3 tools/ml1-live.py"; F="--mine=geo/kiosk_racks.hpp,geo/kiosk_spots.hpp,geo/furniture_fine2.hpp"
while pgrep -f "^.*Python.* tools/kiosk/covers_sf.py" >/dev/null; do sleep 3; done
$G start san-francisco --at=kiosk2 --on=rent $F || exit 1; sleep 75
A="ll=37.7862,-122.4052 what=SF_STAND"
$G shot build/live/kiosk2/a.jpg "$A dist=4.4 up=-.3 aim=-.5 bearing=0" "$A nth=1 dist=6 up=-.3 aim=-.3 bearing=30" "$A nth=2 dist=5 up=-.3 aim=-.4 bearing=-15" "$A nth=3 dist=5 up=-.3 aim=-.4 bearing=15" "ll=37.7862,-122.4052 what=SF_COLUMN dist=8 up=-.3 aim=.5" "$A dist=2.2 up=-.4 aim=-.6 bearing=8" --at=kiosk2 --w=1000
