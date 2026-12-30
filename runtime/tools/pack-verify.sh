#!/bin/bash
# TEST: rides from the built packs alone (packs.sh), with an empty folder for the repo: whatever is missing on the disk's
# side and lies in the repo is a hole in the packs. Statue models are in the advanced pack: a phone's ride without it may miss them.
# PACKS/index.json says which file is which pack: of tools/packs.sh, or FOLDER/packs of bakery/bake publish (named by content).
#   bash runtime/tools/pack-verify.sh [PACKS] [city ...]    (default runtime/build/packs, every city; SECS=60 a ride)
cd "$(dirname "$0")/../godot" || exit 1
B=../build; P=$(cd "${1:-$B/packs}" && pwd) || exit 1; shift; want=" $* "; empty=$(mktemp -d); bad=0
while IFS=$'\t' read -r c id _; do
  [ "$want" != "  " ] && [[ "$want" != *" $c "* ]] && continue
  for q in mobile desktop; do
    packs_="shared $id-basic"; [ $q = desktop ] && packs_="$packs_ $id-advanced"
    zips=$(python3 -c 'import json,os,sys; f={p["id"]: p.get("file") or os.path.basename(p["url"]) for p in json.load(open(sys.argv[1]+"/index.json"))["packs"]}; print(":".join(sys.argv[1]+"/"+f[i] for i in sys.argv[2:]))' "$P" $packs_) || { echo "BAD $c $q: not all in $P/index.json: $packs_"; bad=1; continue; }
    log=$B/packs-only-$c-$q.log; tc=$(mktemp -d)
    GP_TEXCACHE=$tc GP_FILELOG=1 bash ../tools/capped.sh $((${SECS:-60} + 300)) 180 "$log" $B/engine/cityride --headless --ride-smoke="${SECS:-60}" --city="$c" --quality=$q --packs="$zips" --packs-only --repo="$empty"; code=$?
    rm -rf "$tc"; holes=$(python3 ../tools/files.py holes "$log" "$q"); ok=OK
    { [ $code -ne 0 ] || [ -n "$holes" ]; } && { ok=BAD; bad=1; echo "$holes" | head -40; }
    echo "$ok $c $q exit=$code $(grep -oE 'RIDE-SMOKE.*(PASS|FAIL)' "$log" | grep -oE 'dist=[0-9]+m|PASS|FAIL' | tr '\n' ' ')"
  done
done < <(python3 ../tools/files.py cities)
rmdir "$empty"
exit $bad
