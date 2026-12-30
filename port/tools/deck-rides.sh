#!/bin/bash
# deck-rides.sh OUT [BIN]: the rides that every change of what a wheel stands on is measured by. Runs beside port/ (cwd: the repo), JOBS at a time.
# 20 seeds a city hands off for MIN minutes, then rides started on every deck of free_rider_test's list; one log a run in OUT.
set -u
out=$1; bin=${2:-port/build/free_rider_test}; MIN=${MIN:-20}; mkdir -p "$out"
{ for c in san-francisco paris-centre; do
    for s in $(seq 1 20); do echo "$bin ride $c $MIN $s > $out/ride-$c-$s.txt 2>&1"; done
    echo "$bin decks $c > $out/decks-$c.txt 2>&1"
  done; } | xargs -P "${JOBS:-10}" -I{} sh -c '{}'
for c in san-francisco paris-centre; do
  cat "$out"/ride-$c-*.txt | grep -a '^SOAK' | python3 -c '
import re, sys
keys = ["tumbles", "through", "put back", "walls", "biggest step", "still", "stood over 4 s"]; rows = [[float(re.search(k + r" ([\d.]+)", l).group(1)) for k in keys] for l in sys.stdin]
print(sys.argv[1], len(rows), "rides;", ", ".join(f"{k} {(max if k in (\"biggest step\", \"still\") else sum)(c):.6g}" for k, c in zip(keys, zip(*rows))))' "$c"
  grep -a -c 'FELL\|UNDER' "$out/decks-$c.txt"
done
