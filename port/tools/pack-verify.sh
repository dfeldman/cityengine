#!/bin/bash
# Verify the data packs in port/build/packs (ASSETS.md Inventory). Fails when a pack-only run reads a file that is not in
# the packs while it exists on disk, or reads outside them (`outside`, `corrupt`).
#   bash port/tools/pack-verify.sh [city ...]     (default: paris-centre san-francisco; takes the gp lock per Godot run)
#   env: SECS=120 soak seconds per seed, SEEDS="3 11" (SEEDS=" " none), NO_SWEEP=1 soaks only
# Per city and quality (mobile: shared + basic; desktop: shared + basic + advanced):
#   1. static: every file the disk sweep logs read (port/build/packs/logs/<city>-<quality>*.txt) is an entry of those packs;
#   2. the sweep (main.gd --pack-sweep), then a short soak per seed, with --packs-only and --repo at an empty folder
#      (so nothing falls back to loose files), GP_FILELOG=1 and an empty GP_TEXCACHE.
# A mobile run (no advanced pack) may miss what the city's advanced pack holds (placed statue models: by design, bare
# pedestals); those are counted as `advanced_only`, not failures. Logs: port/build/packs/verify/. Exit 1 with the missing paths listed.
cd "$(dirname "$0")/../godot" || exit 1
source ../tools/gp-lock.sh
G=${GODOT:-~/godot-tools/Godot.app/Contents/MacOS/Godot}
P=$(cd ../build/packs && pwd); V=$P/verify; mkdir -p $V
cities=("$@"); [ ${#cities[@]} -eq 0 ] && cities=(paris-centre san-francisco)
empty=$(mktemp -d); bad=0
for c in "${cities[@]}"; do
  id=$([ $c = paris-centre ] && echo paris || echo sf)
  for q in mobile desktop; do
    zips=$P/shared.zip:$P/$id-basic.zip; [ $q = desktop ] && zips=$zips:$P/$id-advanced.zip
    export ADV=$([ $q = mobile ] && echo $P/$id-advanced.zip)
    python3 - "$zips" $P/logs/$c-$q <<'PY' || bad=1
import glob, os, sys, zipfile
names = set()
for z in sys.argv[1].split(':'): names |= set(zipfile.ZipFile(z).namelist())
adv = set(zipfile.ZipFile(os.environ['ADV']).namelist()) if os.environ.get('ADV') else set()
need = set()
for f in glob.glob(sys.argv[2] + '*.txt'):
    for line in open(f, errors='replace'):
        p = line.split()
        if len(p) >= 3 and p[0] == 'GP_FILE' and p[2] not in ('missing', 'outside', 'corrupt'): need.add(p[1])
miss = sorted(need - names - adv)
print(f'static {sys.argv[2].split("/")[-1]}: {len(need)} logged files, {len(miss)} not in the packs, {len(need & adv - names)} advanced_only')
for m in miss[:40]: print('  NOT-IN-PACKS', m)
sys.exit(1 if miss else 0)
PY
    runs=(); [ -z "$NO_SWEEP" ] && runs+=(sweep); for s in ${SEEDS:-3 11}; do runs+=(seed$s); done
    for r in "${runs[@]}"; do
      log=$V/$c-$q-$r.log; gp_lock 7200 >/dev/null || exit 1; tc=$(mktemp -d); t0=$(date +%s)
      if [ $r = sweep ]; then a=(--pack-sweep); else a=(--ride-smoke=${SECS:-120} --seed=${r#seed}); fi
      GP_TEXCACHE=$tc GP_FILELOG=1 bash ../tools/capped.sh ${VERIFY_MAX:-14400} 600 $log $G --headless --path . -- "${a[@]}" --city=$c --quality=$q --packs=$zips --packs-only --repo=$empty; code=$?
      gp_unlock; rm -rf "$tc"
      res=$(python3 - $log <<'PY'
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath('.')), 'tools'))
from importlib import import_module
import zipfile
bp = import_module('build-packs')
adv = set(zipfile.ZipFile(os.environ['ADV']).namelist()) if os.environ.get('ADV') else set()
bad, opt, ao = [], 0, 0
for line in open(sys.argv[1], errors='replace'):
    p = line.split()
    if len(p) < 3 or p[0] != 'GP_FILE': continue
    if p[2] in ('outside', 'corrupt'): bad.append(f'{p[2]} {p[1]}')
    elif p[2] == 'missing':
        if p[1] in adv: ao += 1
        elif os.path.isfile(bp.source(p[1])): bad.append('missing ' + p[1])
        else: opt += 1  # optional: not on disk either
print(f'{len(bad)} {opt} {ao}')
for b in bad[:40]: print('  ' + b)
PY
)
      n=${res%% *}; n=${n%%$'\n'*}
      line=$(grep -oE 'SWEEP done.*(PASS|FAIL)|RIDE-SMOKE.*(PASS|FAIL)' $log | grep -oE 'built=[0-9]+|unbuilt=[0-9]+|dist=[0-9]+m|PASS|FAIL' | tr '\n' ' ')
      # the verdict is about files: a ride's own FAIL (exit 1 with a RIDE-SMOKE ... FAIL line: a stall) is reported, not counted; any other non-zero exit (crash, RIDE error, unreadable data, watchdog) is
      # a ride FAIL (stall) counts as BAD too, unless PACKVERIFY_FILES_ONLY=1 (2026-12-18: the Paris desktop start stall did not reproduce; it was machine load)
      ridefail=$([ -n "${PACKVERIFY_FILES_ONLY:-}" ] && [ $code -eq 1 ] && [ $r != sweep ] && grep -q '^RIDE-SMOKE.*FAIL' $log && echo y)
      ok=OK; { [ "$n" != 0 ] || { [ $code -ne 0 ] && [ -z "$ridefail" ]; }; } && { ok=BAD; bad=1; }
      echo "$ok $c $q $r exit=$code $(( $(date +%s) - t0 ))s missing=$n optional_absent=$(echo "$res" | head -1 | cut -d' ' -f2) advanced_only=$(echo "$res" | head -1 | cut -d' ' -f3) $line"
      echo "$res" | tail -n +2
    done
  done
done
rmdir "$empty"
exit $bad
