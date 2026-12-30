#!/bin/bash
# scan.sh KIND TAG [city …] — a check of runtime/tests over whole cities, on ml1 in 40 parts: sums, and the worst places of each kind, to build/scan/KIND-TAG-CITY.txt
#   KIND: spikes (tests/spikes.cpp) | ground (tests/ground_scan.cpp) | under (tests/ride_under.cpp: paving over a wheel's head, 6 parts)
#   STEP=n: only every nth part of the city, for a quick look.   KEEP=1: do not build again.   default: both cities
set -e; k=$1 tag=$2; [ -n "$tag" ] || { sed -n 2,4p "$0"; exit 1; }; shift 2; cd "$(dirname "$0")/.."; mkdir -p build/scan; S=${STEP:-1}
case $k in spikes) t=spikes ;; ground) t=ground_scan ;; under) t=ride_under ;; *) sed -n 2,4p "$0"; exit 1 ;; esac
[ -n "$KEEP" ] || tools/ml1.sh build $t
for c in ${*:-paris-centre san-francisco}; do o=build/scan/$k-$tag-$c; d=build/scan-$k-$tag-$c
  if [ $k = under ]; then
    tools/ml1.sh run "rm -rf $d; mkdir -p $d; seq 0 5 | xargs -P 6 -I@ sh -c 'ENGINE_REPO=/scratch/ce PART=\$((@*$S))/$((6*S)) bin/$t $c $d/@.tsv > $d/@.log 2>&1 || echo FAILED @ >> $d/@.log'; cat $d/*.log | grep -E '^(ALL|FAILED)'; cat $d/*.tsv | sort -t\"\$(printf '\\t')\" -k3,3nr | head -40 | sed 's/^/AT /'" > $o.raw
  else
    tools/ml1.sh run "rm -rf $d; mkdir -p $d; seq 0 39 | xargs -P 20 -I@ sh -c 'ENGINE_REPO=/scratch/ce EVERY=$((40*S)) PART=@ bin/$t $c > $d/@.txt 2>/dev/null || echo FAILED @ >> $d/@.txt'; cat $d/*.txt | grep -E '^(SUM|AT|FAILED)'" > $o.raw
  fi
  python3 -I - $k $c $o.raw > $o.txt <<'P'
import sys, collections
k, city, raw = sys.argv[1:]; S = collections.defaultdict(lambda: [0, 0, 0]); A = collections.defaultdict(list); T = collections.Counter(); print(city)
for l in open(raw):
    f = l.rstrip('\n').split('\t')
    if l.startswith('FAILED'): print(l.strip())
    elif k == 'under':
        if l.startswith('ALL'): w = l.split(); [T.update({a: float(b)}) for a, b in zip(w[0::2], w[1::2])]
        else: A['worst'].append((0, l.strip()))
    elif k == 'ground':
        if l.startswith('SUM'): T[f[0][4:]] += float(f[1])
        else: A[f[1]].append((float(f[0][3:]), f[2]))
    elif f[0] == 'SUM': s = S[f[1]]; s[0] += int(f[2]); s[1] += float(f[3]); s[2] = max(s[2], float(f[4]))
    elif f[0] == 'AT': A[f[5][:5]].append((float(f[1]), f'{float(f[2]):5.1f} m high  x {f[3]} z {f[4]}  {f[5][:60]}'))
for n in sorted(S): print(f'  {n:28} triangles {S[n][0]:7} metres {S[n][1]:9.1f} highest {S[n][2]:.1f}')
for n in T: print(f'  {n} {T[n]:.0f}')
for n in A:
    print(f'-- {n}: {len(A[n])} places')
    for m, w in sorted(A[n], key=lambda a: -a[0])[:20]: print(f'   {m:8.1f}  {w}' if m else '   ' + w)
P
  cat $o.txt; rm $o.raw
done
