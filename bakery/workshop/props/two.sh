# two.sh: builds, opens each city, takes a park piece and a shop piece each -> build/live/pv-CITY.jpg
cd "$(dirname "$0")/../../.." || exit 1; L() { python3 tools/ml1-live.py "$@"; }
L stop --at=props
for c in san-francisco paris-centre; do
 L start $c --at=props --on=rent GP_PROPSLOG=1 --mine=geo/props.hpp,geo/garden_parts.hpp,godot/src/veg_port.h,godot/src/goods_port.cpp || exit 1
 sleep 60; L log --at=props --n=90000 | grep "^PROP " | sort -u > build/live/props/$c.log
 python3 -I - $c <<'P' > build/live/props/cams
import sys
R=[l.split() for l in open(f'build/live/props/{sys.argv[1]}.log')]
def pick(w,order):
    v=[r for r in R if r[-1]==w]
    v.sort(key=lambda r:min([i for i,o in enumerate(order) if o in r[1]]+[99])); return v[:1]
for r in pick('park',['rockgroup','rock','hare','urn','heron'])+pick('shop',['crate','flowers','orangery','urn','pot']):
    print(f'x={r[2]} z={r[3]} bearing={(float(r[4])+180)%360:.0f} dist=5 up=1.6 aim=0.4')
P
 a=("${(@f)$(cat build/live/props/cams)}"); L shot build/live/pv-$c.jpg "${a[@]}" --at=props --w=900 || L shot build/live/pv-$c.jpg "${a[@]}" --at=props --w=900
 L stop --at=props
done
