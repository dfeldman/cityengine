# run.sh CITY OUT [build] -- cameras...   builds if asked, opens, photographs, closes
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port; C=$1; O=$2; B=$3; shift 3; D=build/live/letters; E=""; [ -n "$T" ] && E="GP_TIME=$T"
if [ "$B" = build ]; then python3 tools/ml1-live.py build --at=letters > $D/build.txt 2>&1; grep -q "error:" $D/build.txt && { grep "error:" $D/build.txt | head -5 | cut -c1-300; echo BUILD FAILED; exit 1; }; tail -2 $D/build.txt | cut -c1-200; fi
python3 tools/ml1-live.py start $C --at=letters --view=1 --no-build GP_GOODSLOG=1 $E 2>&1 | tail -3 | cut -c1-300
python3 $D/gs.py $C $D/$O.jpg "$@"
python3 tools/ml1-live.py stop --at=letters 2>&1 | tail -1; echo ALLDONE
