#!/bin/bash
# game.sh today|mixed   on ml1: the real game (copy of dr2 in /scratch/tear/game/today) with that cast; six people of GP_LINEUP's row at 2.6 and 12 m -> /scratch/tear/game/NAME-<person>-<near|far>.png
N=$1; G=/scratch/tear/game/today; PY=/home/dfeldman/apps/ComfyUI/.venv/bin/python; cd $G/runtime; python3 tools/live.py stop --at=san-francisco 2>/dev/null; sleep 3
S=/scratch/tear/today; [ $N = mixed ] && S=/scratch/tear/mix/people; rm -f assets/people/*; cp $S/* assets/people/; md5sum assets/people/cast.bin | cut -c1-8
export GP_TEXCACHE=/scratch/tear/game/tex SOKOL_SHDC=/scratch/ce/tools/shdc/sokol-shdc ENGINE_KITS=/scratch/ce/game/share/kits GP_TEXROOT=$G __GL_SHADER_DISK_CACHE_SKIP_CLEANUP=1 LIVE_BIN=$G/runtime/build/traced/run
X=${X:-0}; Z=${Z:-0}; python3 tools/live.py start san-francisco --view=1 --size=600x700 GP_TIME=day GP_LINEUP=$X,$Z,0,5,78 | tail -1
W="5 12 34 25 9 28"; V=(); for d in 2.6 12; do for w in $W; do k=$(( ((w - 5 + 86) * 37) % 86 )); x=$(python3 -c "print($X+($k-77/2)*.62)"); [ $d = 12 ] && f=14 || f=60; V+=("x=$x z=$Z bearing=${B:-0} dist=$d up=1.25 aim=.95 fov=$f"); done; done
$PY tools/live.py shot /scratch/tear/game/$N.jpg "${V[@]}" | tail -1; i=0; for d in near far; do for w in $W; do cp build/live/san-francisco/$i.png /scratch/tear/game/$N-$w-$d.png; i=$((i+1)); done; done
grep -iE 'cast|people' build/live/san-francisco/log | tail -3 | cut -c1-200
