# all.sh CITY [ids]: on the builder, called by make.sh
export ENGINE_REPO=$PWD W=$PWD/w CT=$1 P=port/tools/upper/upper.py; IDS=${2:-$(awk '{print $2}' w/lids.txt)}; N=${N:-9}
one() { i=$1; st=$2; l=$(grep "^LID $i " w/lids.txt | awk '{printf "%s,%d", $3, $5+26}'); : > w/$i.$st.txt
  case $st in a) v=GP_NOUPPER=1;; b) v=GP_UPPER_BIN=none;; c) v=GP_UPPER_BIN=$W/$i.bin;; d) v=GP_UPPER_BIN=$W/final.bin;; esac
  env $v LIDID=$i MAP=.5 DUMP=w/$i.$st.txt PITS=1 NOBACK=1 nice port/bin/dump $CT $l > w/$i.$st.log 2>&1; }
p1() { i=$1; [ -n "$GO" ] || { one $i a; one $i b; }; python3 $P trial $i && for t in 0 1 2 3 4; do one $i c; TRY=$t python3 $P judge $i; [ $? = 5 ] || break; done; }
p2() { one $1 d; python3 $P check $1; }; export -f one p1 p2
run() { echo $IDS | tr ' ' '\n' | xargs -P $N -I{} bash -c "$1 {}" 2>> w/err.txt | sort; }
: > w/err.txt; run p1 > w/judge.txt; python3 $P final; run p2 > w/check.txt; if grep -q WORSE w/check.txt; then export OFF="$(python3 $P harm)"; echo "off through a neighbour: $OFF"; python3 $P final; run p2 > w/check.txt; fi; tail -3 w/err.txt | cut -c1-300; grep -c 'ok$' w/check.txt; grep WORSE w/check.txt
