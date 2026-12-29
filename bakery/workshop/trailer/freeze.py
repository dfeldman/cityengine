# builds the frozen program with the trailer's camera in ml1:/scratch/ce/game/trailer (nothing else is sent) and carries it to the rented machine
import sys, runpy, os
os.chdir('/Users/OWNER/cityengine/.claude/worktrees/port-traced/port'); sys.argv = ['ml1-live.py', 'status', '--at=trailer']; g = runpy.run_path('tools/ml1-live.py'); g['goto'](False)
g['rsync']('-c', 'build/live/trailer/film.cpp', f"{g['ML1_'][0]}:/scratch/ce/game/trailer/port/engine/app/film.cpp"); g['rsync']('-c', 'build/live/trailer/ride_port.cpp', f"{g['ML1_'][0]}:/scratch/ce/game/trailer/port/godot/src/ride_port.cpp"); print(g['make']()[-300:]); g['carry'](); print('carried')
