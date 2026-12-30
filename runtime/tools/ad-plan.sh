#!/bin/bash
# ad-plan.sh — which ad hangs where, for the whole of both cities (geo/ad_plan.hpp, tests/ad_plan_city.cpp): built and run on builder.internal, the files come back to assets/ad-plan-<city>.bin.
#   tools/ad-plan.sh            all of it. Needed after a new bake, new street furniture, or many new ads; without it a place the file does not know picks for itself
#   tools/ad-plan.sh ride       only the check: 3 km in each city from both ends
set -e; H=${H:-builder.internal}; R=/scratch/ce/ads; D=${CITIES_AT:-/scratch/ce/fb3/public/cities}; N=${N:-6}; P=$(cd "$(dirname "$0")/.." && pwd); W=$(cd "$P/.." && pwd); SSH="ssh -o BatchMode=yes $H"
$SSH "mkdir -p $R/runtime/bin $R/runtime/assets $R/public $R/data $R/src; [ -e $R/public/cities ] || { [ -d $D ] && ln -s $D $R/public/cities || mkdir $R/public/cities; }"
rsync -a --delete "$P/base" "$P/geo" "$P/tests" "$P/tune" "$P/data" $H:$R/runtime/; rsync -aL "$P/engine/include" $H:$R/runtime/engine/; rsync -aL "$W/src/city" $H:$R/src/; rsync -aL --include='*/' --include='*.json' --exclude='*' "$W/src/render" $H:$R/src/; rsync -aL "$W/data/appearance" $H:$R/data/
rsync -aL --prune-empty-dirs --max-size=20m --exclude='/cities' --include='*/' --include='*.json' --exclude='*' "$W/public/" $H:$R/public/; rsync -aL "$P"/assets/ad-plan-*.bin $H:$R/runtime/assets/ 2>/dev/null || true
C="cd $R && export ENGINE_REPO=$R && B=runtime/bin/ad_plan_city"; T=/scratch/ce/tools; Y=$T/sysroot/usr
$SSH "$C && nice -n 15 $T/bin/clang++ -std=c++20 -O2 -w -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/engine/include -idirafter $Y/include runtime/tests/ad_plan_city.cpp -o \$B $Y/lib/x86_64-linux-gnu/libz.a -lpthread"
for c in san-francisco paris-centre; do
  [ "$1" = ride ] || { $SSH "$C && seq 0 $((N * 8 - 1)) | nice -n 15 xargs -P $N -I{} sh -c \"\$B places $c {} $((N * 8)) > places-$c-{}.txt 2> places-$c-{}.err\"; cat places-$c-?.txt places-$c-??.txt | \$B make $c runtime/assets/ad-plan-$c.bin 2>/dev/null"; rsync -a $H:$R/runtime/assets/ad-plan-$c.bin "$P/assets/"; }
  case $c in san-francisco) L=${SF:-"0 0 2100 -2100"};; *) L=${PARIS:-"-1500 0 1500 0"};; esac
  $SSH "$C && nice -n 15 \$B ride $c runtime/assets/ad-plan-$c.bin $L 2>/dev/null" || bad=1
done
[ -z "$bad" ]
