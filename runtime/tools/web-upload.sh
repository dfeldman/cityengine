#!/bin/zsh
# The browser game and the data packs to the plain R2 bucket behind dash.dfeldman.org. Keys: ../.env, as tools/r2-upload.sh.
# The folder: ~/cr-web-publish or OUT=, from bakery/bake publish packs --to OUT, then tools/web-version.sh OUT; OUT.tsv and OUT.page.tsv say how each file is sent.
#   zsh tools/web-upload.sh try     four small files, to look at the headers
#   zsh tools/web-upload.sh files   all that is named by its content (nobody sees it yet), then the check below
#   zsh tools/web-upload.sh check   does the bucket have each of them, with this content?
#   zsh tools/web-upload.sh heads   checks, then g/manifest.json and packs/index.json: from here on browsers and apps take the new files
#   zsh tools/web-upload.sh pages   ride.html, scripts, CREDITS.html, then index.html last (the old one is kept as index-old.html)
# A name with a hash stands for one content for ever: it is sent once, and other content under it is an error (--immutable). Never deletes anything in the bucket.
# TO=FOLDER: into a folder of this machine, as a test (no keys, no network).
MODE=$1; set -e; set -o pipefail; cd ${0:A:h}/../..; OUT=${OUT:-$HOME/cr-web-publish}; OUT=${OUT:A}; T=$(mktemp -d); trap 'rm -r $T' EXIT
[[ $MODE == (try|files|check|heads|pages|types) ]] || { sed -n '2,12p' $0; exit 1; }
[[ -f $OUT/g/manifest.json && -f $OUT.tsv && -f $OUT.page.tsv ]] || { echo "$OUT is not whole: bakery/bake publish packs --to $OUT, then runtime/tools/web-version.sh $OUT"; exit 1; }
if [[ -n $TO ]]; then mkdir -p $TO; B=${TO:A}; else
E=.env; [[ -f $E ]] || E=../../../.env; set -a; . $E; set +a
ACCT=$(print -r -- $DEPLOY_ENDPOINT | sed -E 's#https?://([^.]+)\..*#\1#'); SEC=$(printf %s "$CLOUDFLARE_API_TOKEN" | shasum -a 256 | cut -d' ' -f1)
KID=$(curl -s -H "Authorization: Bearer $CLOUDFLARE_API_TOKEN" "https://api.cloudflare.com/client/v4/accounts/$ACCT/tokens/verify" | python3 -c "import sys,json; print(json.load(sys.stdin)['result']['id'])")
export RCLONE_CONFIG_R2_TYPE=s3 RCLONE_CONFIG_R2_PROVIDER=Cloudflare RCLONE_CONFIG_R2_ACCESS_KEY_ID=$KID RCLONE_CONFIG_R2_SECRET_ACCESS_KEY=$SEC RCLONE_CONFIG_R2_ENDPOINT=$DEPLOY_ENDPOINT RCLONE_CONFIG_R2_NO_CHECK_BUCKET=true
B=r2:$DEPLOY_BUCKET; fi
if [[ $MODE == types ]]; then rclone lsjson $B --max-depth 1 --files-only | python3 -c 'import sys,json; [print(x["Path"], x["MimeType"], x["Size"]) for x in json.load(sys.stdin)]'; exit; fi
python3 - $MODE $T $OUT <<'P'
import sys, os
mode, t, out = sys.argv[1:]; groups, FOREVER = {}, 'immutable'
rows = [l.rstrip('\n').split('\t') for e in ('.tsv', '.page.tsv') for l in open(out + e)]
named = [r for r in rows if FOREVER in r[3]]; heads = [r for r in rows if FOREVER not in r[3] and '/' in r[0] and r[0].split('/')[0] in ('g', 'packs')]
open(t + '/named', 'w').write(''.join(r[0] + '\n' for r in named))
if mode == 'try':
    seen = set(); rows = [r for r in sorted(named, key=lambda r: os.path.getsize(f'{out}/{r[0]}')) if not (r[1] in seen or seen.add(r[1]))][:4]
else: rows = {'files': named, 'heads': heads, 'check': []}.get(mode) if mode != 'pages' else [r for r in rows if r not in named and r not in heads and r[0] != 'index.html']
for n, typ, enc, cache in rows: groups.setdefault((typ, enc, cache), []).append(n)
with open(t + '/groups', 'w') as g:
    for i, (k, v) in enumerate(groups.items()):
        open(f'{t}/list{i}', 'w').write('\n'.join(v) + '\n'); g.write('\t'.join((f'{t}/list{i}', k[0], k[1] or '-', k[2])) + '\n')
P
check() { rclone check $OUT $B --files-from $T/named --one-way --checkers 32 2>&1 | tail -4 || { echo "not all of it is there as it is here: web-upload.sh files"; exit 1; }; }   # (by content; the bucket keeps the MD5 of each file)
put() {   # LIST TYPE ENCODING CACHE: named files never over others, the rest always anew
  local a=(--header-upload "Content-Type: $2" --header-upload "Cache-Control: $4") how=(--ignore-times); [[ $3 != - ]] && a+=(--header-upload "Content-Encoding: $3"); [[ $4 == *immutable* ]] && how=(--immutable --checksum)
  rclone copy $OUT $B --files-from $1 --no-traverse --transfers 32 --checkers 32 $how --retries 5 --stats 60s --stats-one-line --stats-log-level NOTICE $a 2>&1 | tail -4 || { echo "$MODE: failed, stopping"; exit 1; }
}
[[ $MODE == heads ]] && check
while IFS=$'\t' read -r l typ enc cache; do echo "$(wc -l < $l) $typ $enc"; put $l $typ $enc $cache < /dev/null; done < $T/groups
[[ $MODE == (files|check) ]] && check
if [[ $MODE == pages ]]; then
  if rclone lsf $B/index.html 2>/dev/null | grep -q .; then
    rclone lsf $B/index-old.html 2>/dev/null | grep -q . || rclone copyto $B/index.html $B/index-old.html
    rclone lsf $B/index-old.html | grep -q . || { echo "old index.html not kept: stopping"; exit 1; }
  fi
  IFS=$'\t' read -r _ typ enc cache < <(grep $'^index.html\t' $OUT.page.tsv); a=(--header-upload "Content-Type: $typ" --header-upload "Cache-Control: $cache"); [[ -n $enc ]] && a+=(--header-upload "Content-Encoding: $enc"); rclone copyto $OUT/index.html $B/index.html --ignore-times $a
fi
echo "$MODE done"
