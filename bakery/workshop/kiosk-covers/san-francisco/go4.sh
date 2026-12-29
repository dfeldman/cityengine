cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
SS=1 bash build/live/kiosk2/count.sh > build/live/kiosk2/count.txt 2>&1 &
G="python3 tools/ml1-live.py"; F="--mine=geo/kiosk_racks.hpp,geo/kiosk_spots.hpp,geo/furniture_fine2.hpp,geo/city_clutter.hpp,geo/city_state.hpp"; D="up=-.3 aim=-.4"
$G start san-francisco --at=kiosk2 --on=rent $F GP_TIME=day || exit 1; sleep 70
$G shot build/live/kiosk2/c.jpg "ll=37.7862,-122.4052 what=SF_STAND dist=5 $D bearing=8" "ll=37.7845,-122.4079 what=SF_STAND dist=6 $D bearing=-25" "ll=37.7938,-122.3960 what=SF_STAND dist=8 $D bearing=30" "ll=37.7905,-122.4000 what=SF_STAND dist=6 $D bearing=20" --at=kiosk2 --w=1000
$G stop --at=kiosk2
$G start san-francisco --at=kiosk2 --on=rent --no-build GP_TIME=night || exit 1; sleep 70
$G shot build/live/kiosk2/n.jpg "ll=37.7845,-122.4079 what=SF_STAND dist=5 $D bearing=8" --at=kiosk2 --w=1000; $G stop --at=kiosk2; wait
