#!/bin/bash
# TEST ONLY: takes every tile of a city through the ride's own tile build (--pack-sweep, no GPU) and fails when the game
# reads a file that no declaration covers (runtime/data/files). It adds nothing to the packs: close a hole with a declaration.
#   bash runtime/tools/pack-sweep.sh [city ...]     (default: every city with a map; mobile and desktop; 8 to 40 min each)
cd "$(dirname "$0")/../godot" || exit 1
B=../build; cities=("$@"); [ ${#cities[@]} -eq 0 ] && cities=($(python3 ../tools/postbake/city_list.py --ids))
bad=0
for c in "${cities[@]}"; do for q in mobile desktop; do
  log=$B/sweep-$c-$q.log; tc=$(mktemp -d)
  python3 ../tools/files.py guard "$c" "$q" "$PWD/$B/declared-$c-$q.txt" || bad=1
  GP_DECLARED=$PWD/$B/declared-$c-$q.txt GP_TEXCACHE=$tc bash ../tools/capped.sh "${SWEEP_MAX:-14400}" 600 "$log" $B/engine/cityride --headless --pack-sweep --city="$c" --quality="$q"; code=$?
  rm -rf "$tc"; holes=$(grep GP_UNDECLARED "$log" | sort -u); ok=OK
  { [ $code -ne 0 ] || [ -n "$holes" ]; } && { ok=BAD; bad=1; echo "$holes" | head -40; }
  echo "$ok $c $q exit=$code $(grep -oE 'SWEEP done.*' "$log" | cut -c1-160)"
done; done
exit $bad
