#!/bin/bash
# counts on builder.internal: count.sh [city…]
set -e; H=builder.internal; R=/scratch/ce/ads; P=$(cd "$(dirname "$0")/../../.." && pwd); W=$(cd "$P/.." && pwd); S="ssh -o BatchMode=yes $H"; T=/scratch/ce/tools; Y=$T/sysroot/usr
rsync -a --delete "$P/geo" "$P/tests" "$P/tune" $H:$R/runtime/; rsync -aL "$W/src/city" $H:$R/src/
$S "cd $R && nice -n 15 $T/bin/clang++ -std=c++20 -O2 -w -ffp-contract=off -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/engine/include -idirafter $Y/include runtime/tests/kiosk_count.cpp -o runtime/bin/kiosk_count $Y/lib/x86_64-linux-gnu/libz.a -lpthread 2>&1 | grep -E 'error' | cut -c1-260 | head -12"
for c in ${@:-san-francisco paris-centre}; do for s in ${SS:-0 1}; do echo "$c settle=$s"; $S "cd $R && export ENGINE_REPO=$R $([ $s = 0 ] && echo GP_KIOSKOLD=1) && seq 0 23 | nice -n 15 xargs -P 6 -I{} runtime/bin/kiosk_count $c {} 24 2>/dev/null | grep SUM" | python3 -c "
import sys,re,collections
n=collections.Counter()
for l in sys.stdin:
  p=l[4:].split('|'); q=p[0].split(); n['kiosks']+=int(q[1]); n['bad']+=int(q[3]); n['columns']+=int(q[5])
  for x in p[1:]: a=x.rsplit(None,1); n[a[0].strip()]+=int(a[1])
print(dict(n.most_common(16)))"; done; done
