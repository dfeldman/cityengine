# go.sh CITY OUT [day|night] names...
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
while pgrep -f "ml1-live.py build --at=letters" >/dev/null; do sleep 4; done
grep -q "build failed" build/live/letters/build.txt && { grep "error:" build/live/letters/build.txt | cut -c1-300; exit 1; }
C=$1; O=$2; T=$3; shift 3
X=""; [ $T = night ] && X="GP_TIME=night"
python3 tools/ml1-live.py start $C --at=letters --view=1 --no-build GP_LETTERLOG=1 $X 2>&1 | tail -3 | cut -c1-500
R=paris; [ $C = san-francisco ] && R=san-francisco
python3 build/live/letters/shoot.py build/live/letters/$O.jpg $R "$@"
echo DONE
