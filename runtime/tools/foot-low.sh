#!/bin/zsh
# foot-low.sh: the table of the low footbridges anew (data/cities/<city>/places/foot-low.json), after an edit of data/bridges-sf.txt or a new bake. On builder, in its own folder; about 2 minutes.
#   zsh tools/foot-low.sh [ID,ID]     with ids: also these bridges point by point.  Full lists: build/live/foot-low/*.log
set -e
cd "$(dirname "$0")/.."
H=builder.internal; R=/scratch/ce/fb3; W=${CITY_ROOT:-/Users/dfeldman/cityengine}; D=build/live/foot-low
mkdir -p $D
rsync -a base geo tests tune data $H:$R/runtime/
rsync -aL $W/public/cities/san-francisco $W/public/cities/paris-centre $H:$R/public/cities/
ssh $H "cd $R/runtime && nice g++ -std=c++20 -O2 -w -DENGINE_REPO='\"$R\"' -ffp-contract=off -I../z -Ibase -Igeo -Igeo/ride -Igeo/sim -Iengine/include tests/foot_low_make.cpp -o bin/make -lpthread /usr/lib/x86_64-linux-gnu/libz.so.1"
for c in san-francisco paris-centre; do
  ssh $H "cd $R/runtime && FOOT_LOW_OFF=1 SHOW=$1 ENGINE_REPO=$R nice bin/make $c $c.tsv $([ $c = san-francisco ] && echo data/bridges-sf.txt) 2>$c.err" > $D/$c.log
done
scp -q $H:$R/runtime/san-francisco.tsv $H:$R/runtime/paris-centre.tsv $D/
grep -hE '^(SUM|HAND|WARNING|  )' $D/san-francisco.log $D/paris-centre.log
python3 -I tools/foot-low-pack.py $D && python3 tools/postbake.py all places
