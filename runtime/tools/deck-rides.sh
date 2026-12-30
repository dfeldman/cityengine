#!/bin/bash
# deck-rides.sh OUT [BIN]: the rides that every change of what a wheel stands on is measured by. Runs beside runtime/ (cwd: the repo), JOBS at a time.
# 20 seeds a city hands off for MIN minutes, then rides started on every deck of free_rider_test's list; one log a run in OUT.
set -u
out=$1; bin=${2:-port/build/free_rider_test}; MIN=${MIN:-20}; mkdir -p "$out"
{ for c in san-francisco paris-centre; do
    for s in $(seq 1 20); do echo "$bin ride $c $MIN $s > $out/ride-$c-$s.txt 2>&1"; done
    for s in $(seq 0 "${DECK_SEEDS:-5}"); do echo "DECK_SEED=$s $bin decks $c > $out/decks-$c-$s.txt 2>&1"; done
  done; } | xargs -P "${JOBS:-10}" -I{} sh -c '{}'
for c in san-francisco paris-centre; do
  cat "$out"/ride-$c-*.txt | grep -a '^SOAK' | python3 -c '
import re, sys
keys = ["tumbles", "through", "put back", "walls", "biggest step", "still", "stood over 4 s"]; rows = [[float(re.search(k + r" ([\d.]+)", l).group(1)) for k in keys] for l in sys.stdin]
most = ("biggest step", "still")
print(sys.argv[1], len(rows), "rides;", ", ".join("%s %g" % (k, (max if k in most else sum)(c)) for k, c in zip(keys, zip(*rows))))' "$c"
  cat "$out"/decks-$c-*.txt | grep -a '^DECK' | python3 -c '
import re, sys
sums = {}
for l in sys.stdin:
    m = re.match(r"DECK (.{22}).*fell (\d+), down a joint of two streets (\d+), under the ground (\d+) steps, no ground ([\d.]+) s, put back (\d+)", l)
    if m: sums[m[1]] = [a + float(b) for a, b in zip(sums.get(m[1], [0] * 5), m.groups()[1:])]
sums["all"] = [sum(c) for c in zip(*sums.values())]
for k, v in sums.items(): print("  %-22s fell %g, joints %g, under the ground %g, no ground %.1f s, put back %g" % (k, *v))'
done
