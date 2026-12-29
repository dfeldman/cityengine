#!/bin/zsh
# The browser game (~/cr-web-publish, made by tools/web-version.sh ~/cr-web-publish) to the plain R2 bucket behind dash.dfeldman.org. Keys: ../.env, as tools/r2-upload.sh.
#   zsh tools/web-upload.sh try     three files under g/ only, to look at the headers
#   zsh tools/web-upload.sh files   everything but the pages (nobody sees them yet)
#   zsh tools/web-upload.sh pages   ride.html, scripts, CREDITS.html, then index.html last (the old one is kept as index-old.html)
# Never deletes anything in the bucket.
MODE=$1; set -e; cd ${0:A:h}/../..; OUT=$HOME/cr-web-publish; T=$(mktemp -d); trap 'rm -r $T' EXIT
E=.env; [[ -f $E ]] || E=../../../.env; set -a; . $E; set +a
ACCT=$(print -r -- $DEPLOY_ENDPOINT | sed -E 's#https?://([^.]+)\..*#\1#'); SEC=$(printf %s "$CLOUDFLARE_API_TOKEN" | shasum -a 256 | cut -d' ' -f1)
KID=$(curl -s -H "Authorization: Bearer $CLOUDFLARE_API_TOKEN" "https://api.cloudflare.com/client/v4/accounts/$ACCT/tokens/verify" | python3 -c "import sys,json; print(json.load(sys.stdin)['result']['id'])")
export RCLONE_CONFIG_R2_TYPE=s3 RCLONE_CONFIG_R2_PROVIDER=Cloudflare RCLONE_CONFIG_R2_ACCESS_KEY_ID=$KID RCLONE_CONFIG_R2_SECRET_ACCESS_KEY=$SEC RCLONE_CONFIG_R2_ENDPOINT=$DEPLOY_ENDPOINT RCLONE_CONFIG_R2_NO_CHECK_BUCKET=true
B=r2:$DEPLOY_BUCKET
if [[ $1 == types ]]; then rclone lsjson $B --max-depth 1 --files-only | python3 -c 'import sys,json; [print(x["Path"], x["MimeType"], x["Size"]) for x in json.load(sys.stdin)]'; rclone lsjson $B/assets --files-only --no-modtime | python3 -c 'import sys,json,collections; print(collections.Counter((x["Path"].rsplit(".",1)[-1], x["MimeType"]) for x in json.load(sys.stdin)))'; exit; fi
if [[ $1 == check ]]; then rclone check $OUT/g $B/g --size-only --one-way --checkers 32 2>&1 | tail -4; exit; fi   # what of g/ is missing in the bucket
python3 - $1 $T <<'P'
import sys, os, collections
mode, t = sys.argv[1:]; groups = collections.OrderedDict()
rows = [l.rstrip('\n').split('\t') for l in open(os.path.expanduser('~/cr-web-publish.tsv'))]
rows = [r for r in rows if r[0].startswith('g/') == (mode != 'pages') and r[0] != 'index.html']
if mode == 'try':
    seen = set(); rows = [r for r in sorted(rows, key=lambda r: os.path.getsize(os.path.expanduser('~/cr-web-publish/') + r[0])) if not (r[1] in seen or seen.add(r[1]))][:4]
for n, typ, enc, cache in rows: groups.setdefault((typ, enc, cache), []).append(n)
with open(t + '/groups', 'w') as g:
    for i, (k, v) in enumerate(groups.items()):
        open(f'{t}/list{i}', 'w').write('\n'.join(v) + '\n'); g.write('\t'.join((f'{t}/list{i}', k[0], k[1] or '-', k[2])) + '\n')
P
put() { local a=(--header-upload "Content-Type: $2" --header-upload "Cache-Control: $4"); [[ $3 != - ]] && a+=(--header-upload "Content-Encoding: $3"); rclone copy $OUT $B --files-from $1 --no-traverse --transfers 32 --checkers 32 $([[ $MODE == pages ]] && echo --ignore-times || echo --size-only) --retries 5 --stats 60s --stats-one-line --stats-log-level NOTICE $a 2>&1 | tail -2; }
while IFS=$'\t' read -r l typ enc cache; do echo "$(wc -l < $l) $typ $enc"; [[ $1 == pages ]] && touch -c $OUT/*.html; put $l $typ $enc $cache < /dev/null; done < $T/groups
if [[ $1 == pages ]]; then
  rclone lsf $B/index-old.html 2>/dev/null | grep -q . || rclone copyto $B/index.html $B/index-old.html
  rclone lsf $B/index-old.html | grep -q . || { echo "old index.html not kept: stopping"; exit 1; }
  IFS=$'\t' read -r _ typ enc cache < <(grep $'^index.html\t' $HOME/cr-web-publish.tsv); a=(--header-upload "Content-Type: $typ" --header-upload "Cache-Control: $cache"); [[ -n $enc ]] && a+=(--header-upload "Content-Encoding: $enc"); rclone copyto $OUT/index.html $B/index.html --ignore-times $a
fi
echo "$1 done"
