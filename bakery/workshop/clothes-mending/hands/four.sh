cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port; H=build/live/hands; M="python3 tools/ml1-live.py"; rm -f $H/t.jpg
for r in 0 1 2 4; do $M stop --at=hands; $M start paris-centre --at=hands --on=rent --no-build --view=1 --size=900x560 GP_TIME=day GP_RIDER=$r
$M ride $H/f$r.jpg "keys=H wait=6" --at=hands
[ $r = 0 ] && $M shot $H/t.jpg "ll=48.8606,2.3376 who=cast nth=0 dist=1.3 up=1.6 aim=1.0 bearing=150 fov=40" --at=hands; done; $M stop --at=hands; echo ALLDONE
