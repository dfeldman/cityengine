#!/bin/zsh
# phone.sh — the game on an iPhone, step by step; every step stands alone (IOS.md). Xcode by DEVELOPER_DIR only.
#   tools/phone.sh build [commit]                 frozen copy of that commit in build/ios/src, compiled for the phone (HEAD; "keep": the copy as it is)
#   tools/phone.sh pack                           the first test's data, San Francisco: build/ios/sf-phone.zip
#   tools/phone.sh sign IDENTITY PROFILE          signs a copy: build/ios/signed/cityride.app   (IDENTITY "auto": the only one there is)
#   tools/phone.sh install | data
#   tools/phone.sh run NAME SECONDS [switches]    one hands-off ride; log and small picture to build/ios/runs/
#   tools/phone.sh ladder [FILE] [SECONDS]        every line of FILE (tune/phone/ladder.txt: NAME switches) one after another, LOW again at the end; the table: build/ios/runs/table.txt
#   tools/phone.sh still NAME SPEC [switches]     what one switch costs, standing still, A B A B at four places (engine/app/still.cpp); SPEC "scale60:scale3d=0.6/0.5;passes"; the table of all such rides so far: tools/phone-still.py
#   tools/phone.sh shaders                        fetches the code of shaders the phone lacked (then: build keep, sign, install)
#   tools/phone.sh fetch NAME | table | play [switches]
# PHONE=<name or udid> when more than one device is paired. SIM=<udid> takes a simulator instead (its app: build-ios.sh sim).
setopt no_nomatch; P=${0:A:h:h}; B=$P/build/ios; R=$B/runs; ID=org.cityengine.cityride; export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}; mkdir -p $R
APP=$B/signed/cityride.app; ZIP=$B/sf-phone.zip; BASE=(--city=san-francisco --fresh --free=0 --seed=1 --rider=0 --cap=30 --without=transit,travel,observe)
die() { print -u2 "$*"; exit 1; }
phone() { if [[ -z $PHONE ]]; then PHONE=$(xcrun devicectl list devices -q -j $B/devices.json >/dev/null 2>&1; python3 -I -c 'import json,sys
d=[x for x in json.load(open(sys.argv[1]))["result"]["devices"] if x.get("hardwareProperties",{}).get("platform")=="iOS"]; d=[x for x in d if x.get("connectionProperties",{}).get("tunnelState")!="unavailable"] or d
print(d[0]["identifier"] if len(d)==1 else "")' $B/devices.json); fi; [[ -n $PHONE ]] || die "no phone, or several: PHONE=<udid> (xcrun devicectl list devices)"; }
json() { TURN=$TURN python3 -I -c 'import json,sys; print(json.dumps({"GP_ARGS": " ".join(sys.argv[1:]), "GP_TIME": "day", "GP_WEATHER": "clear", **({"GP_TURN": __import__("os").environ["TURN"]} if __import__("os").environ.get("TURN") else {})}))' "$@"; }
docs() { xcrun simctl get_app_container $SIM $ID data; }
put() { if [[ -n $SIM ]]; then cp -c $1 "$(docs)/Documents/$2"; else phone; xcrun devicectl device copy to -d $PHONE --source $1 --destination Documents/$2 --domain-type appDataContainer --domain-identifier $ID; fi; }
get() { if [[ -n $SIM ]]; then cp "$(docs)/Documents/$1" $2 2>/dev/null; else phone; xcrun devicectl device copy from -q -d $PHONE --source Documents/$1 --destination $2 --domain-type appDataContainer --domain-identifier $ID >/dev/null 2>&1; fi; }
fetch() { set -- ${1//[^A-Za-z0-9._-]/_}; rm -f $R/ride-$1.log $R/ride-$1.png; get ride-$1.log $R/ride-$1.log || print "no log for $1"; get ride-$1.png $R/ride-$1.png && { sips -Z 700 -s format jpeg $R/ride-$1.png --out $R/$1.jpg >/dev/null; rm -f $R/ride-$1.png; }; grep -h '^PHONE-SUM' $R/ride-$1.log 2>/dev/null || { print "NOT FINISHED (ended by the system, or a crash). Its last line:"; tail -1 $R/ride-$1.log 2>/dev/null; }; }
run() { local n=${1//[^A-Za-z0-9._-]/_} s=$2; shift 2; local a=($BASE --measure=$s --measure-skip=${SKIP:-10} --label=$n "$@")
  if [[ -n $SIM ]]; then SIMCTL_CHILD_GP_TIME=day SIMCTL_CHILD_GP_WEATHER=clear SIMCTL_CHILD_GP_ARGS="$a" xcrun simctl launch --console-pty --terminate-running-process $SIM $ID > $R/$n.out 2>&1
  else phone; xcrun devicectl device process launch -d $PHONE --terminate-existing --console -t $(( ${s%.*} + 300 )) -e "$(json $a)" $ID > $R/$n.out 2>&1; fi; fetch $n; }
table() { python3 -I - $R <<'PY'
import glob, os, re, sys
R = sys.argv[1]; order = [l.strip() for l in open(R + '/order.txt')] if os.path.exists(R + '/order.txt') else []; rows = []; T = []
for n in order:
    try: L = open(f'{R}/ride-{n}.log').read().splitlines()
    except OSError: rows.append((n, None, 'no log')); continue
    s = [l for l in L if l.startswith('PHONE-SUM')]; l = s[-1] if s else next((x for x in reversed(L) if x.startswith('PHONE t=')), ''); rows.append((n, dict(re.findall(r'(\w+)=(\S+)', l)), '' if s and ' ok ' in l else 'NOT FINISHED'))
low = [float(r[1]['gpu']) for r in rows if r[1] and r[0].startswith('low') and not r[2]]; base = low[0] if low else None
T.append(f"{'switch':22}{'GPU ms':>8}{'+/- low':>9}{'frame':>7}{'p95':>7}{'worst':>7}{'CPU':>7}{'mem MB':>8}{'left':>7}{'stalls':>7}  heat")
for n, d, bad in rows:
    if not d: T.append(f'{n:22}  {bad}'); continue
    g = float(d.get('gpu', 0)); cpu = float(d.get('step', 0)) + float(d.get('draw', 0)); T.append(f"{n:22}{g:8.2f}{(f'{g - base:+9.2f}' if base else '        -')}{d.get('frame','-'):>7}{d.get('p95','-'):>7}{d.get('worst','-'):>7}{cpu:7.1f}{d.get('mem','-'):>8}{d.get('left','-'):>7}{d.get('stalls','-'):>7}  {d.get('heat','-')} {bad}")
if len(low) > 1: T.append(f'low first {low[0]:.2f}, last {low[-1]:.2f} GPU ms: a difference that small, or heat, is no feature\'s cost')
open(R + '/table.txt', 'w').write('\n'.join(T) + '\n'); print('\n'.join(T))
PY
}
c=$1; shift 2>/dev/null
case $c in
 build) S=$B/src; if [[ ${1:-HEAD} != keep ]]; then mkdir -p $S; (cd $P/.. && git archive ${1:-HEAD} runtime) | tar -x -C $S; mkdir -p $S/runtime/assets/ui; cp -c $P/assets/ui/*.png $S/runtime/assets/ui/ || { bash $P/tools/need-binaries.sh; die "no runtime/assets/ui pictures to compile in"; }; git -C $P log -1 --format=%h ${1:-HEAD} > $B/COMMIT; fi; J=${J:-5} nice -n 15 bash $S/runtime/engine/tools/build-ios.sh $([[ -n $SIM ]] && print sim || print device) 2>&1 | grep -E 'baked|error|^built' ;;
 pack) nice -n 15 python3 $P/tools/phone-pack.py $ZIP ;;
 sign) [[ $# == 2 ]] || die "sign IDENTITY PROFILE"; I=$1; [[ $I == auto ]] && I=$(security find-identity -v -p codesigning | awk '/^ *1\)/{print $2}'); rm -rf $APP; mkdir -p $APP:h; cp -cR $B/src/runtime/build/engine-ios-device/cityride.app $APP; cp $2 $APP/embedded.mobileprovision
   security cms -D -i $2 > $B/p.plist 2>/dev/null; plutil -extract Entitlements xml1 -o $B/ent.plist $B/p.plist; print "profile good until $(plutil -extract ExpirationDate raw $B/p.plist)"; rm -f $B/p.plist
   codesign --force --sign $I --entitlements $B/ent.plist --timestamp=none $APP 2>/dev/null || die "codesign failed (a keychain question?)"; rm -f $B/ent.plist; codesign --verify --deep --strict $APP && print "signed: $APP ($(du -sm $APP | cut -f1) MB)" ;;
 install) if [[ -n $SIM ]]; then xcrun simctl install $SIM $B/src/runtime/build/engine-ios-sim/cityride.app; else phone; xcrun devicectl device install app -d $PHONE $APP; fi ;;
 data) [[ -f $ZIP ]] || die "first: $0 pack"; put $ZIP sf-phone.zip ;;
 run) run "$@" ;;
 still) n=$1 spec=$2; shift 2; run $n 1500 --cap=60 "--still=$spec" "$@"; python3 -I $P/tools/phone-still.py $n ;;
 ladder) F=${1:-$P/tune/phone/ladder.txt}; T=${2:-40}; : > $R/order.txt; print "warm-up ride (first shaders and pictures; not counted)"; run warm-up 60 --phone=low
   while read -r n a; do [[ -z $n || $n == \#* ]] && continue; n=${n//[^A-Za-z0-9._-]/_}; [[ $n == cool ]] && { print "cooling ${a} s"; sleep $a; continue; }; print $n >> $R/order.txt; run $n $T ${=a} </dev/null; done < $F; table ;;
 shaders) rm -f $R/shaders.txt; get shaders.txt $R/shaders.txt; python3 -I - $R/shaders.txt $P/engine/shaders/variants $B/src/runtime/engine/shaders/variants <<'PY'
import re, sys, os
t = re.split(r'\n//////// ([0-9a-f]{16})\n', open(sys.argv[1]).read()); n = 0
for k, c in zip(t[1::2], t[2::2]):
    for d in sys.argv[2:]:
        f = f'{d}/{k}.gdshader'
        if not os.path.exists(f): open(f, 'w').write(c); n += d == sys.argv[-1]
print(n, 'new shaders of', len(t) // 2)
PY
  ;;
 fetch) fetch $1 ;; table) table ;;
 play) phone; xcrun devicectl device process launch -d $PHONE --terminate-existing -e "$(json --city=san-francisco "$@")" $ID ;;
 *) sed -n 2,13p $0 ;;
esac
