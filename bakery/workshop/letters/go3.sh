# go3.sh CITY TAG day|night names...
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port; C=$1; O=$2; T=$3; shift 3; D=build/live/letters
while pgrep -f "ml1-live.py build --at=letters" >/dev/null; do sleep 3; done
grep -q "build failed" $D/build.txt && { grep "error:" $D/build.txt | cut -c1-300; echo ALLDONE; exit 1; }
X=GP_LETTERLOG=1; [ $T = night ] && X="GP_LETTERLOG=1 GP_TIME=night"
python3 tools/ml1-live.py start $C --at=letters --view=1 --no-build $X 2>&1 | tail -2 | cut -c1-300
touch $D/lp-$C.txt; cat $D/lp-$C.txt > $D/log.tmp
python3 $D/shoot.py $D/$O.jpg $C $D/log.tmp "$@"
ssh ml1.internal "cat /scratch/ce/game/letters/port/build/live/$C/log" | grep "\[letters\]\|rror" > $D/new.txt; cat $D/new.txt >> $D/lp-$C.txt
python3 tests/letters_check.py $C < $D/new.txt | sed 's/(unnamed) //'
python3 tools/ml1-live.py stop --at=letters; echo ALLDONE
