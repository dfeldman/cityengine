#!/bin/zsh
# One hands-off ride timeline per config (tools/perf/ab-headful.mjs --timeline): the summary line of each into $OUT.
#   tools/perf/ab-sweep.sh out.txt "base|" "life|without=life" ...      (label|query)
#   EXTRA="--evalfile=x.js" passes more ab-headful flags to every ride
OUT=$1; shift
: ${SECS:=300}; : ${CITY:=paris-centre}; : ${AT:=48.8606,2.3376}
for c in "$@"; do
  label=${c%%|*}; q=${c#*|}
  echo $label >> ${OUT%.txt}.order
  log=${OUT%.txt}.$label.log
  node tools/perf/ab-headful.mjs --city=$CITY --at=$AT --settle=2 --timeline=$SECS --win=5 ${q:+--q=$q} ${=EXTRA} > $log 2>&1
  echo "$(printf '%-16s' $label) $(grep 'timeline median' $log | sed 's/timeline median: //') | $(grep '^foreground' $log | sed 's/ measurements.*in front/ fg/') | end $(tail -n +3 $log | grep -E '^ +[0-9]+ ' | tail -1 | awk '{print $2","$3}')" >> $OUT
done
