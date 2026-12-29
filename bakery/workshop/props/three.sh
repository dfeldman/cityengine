# three.sh: SF, then Paris: opens each, visits the places, reads GP_PROPSLOG for a crate, flowers, rocks; pictures at 3 to 6 m -> build/live/props/now/CITY-N.jpg
cd "$(dirname "$0")/../../.." || exit 1; O=build/live/props/now; mkdir -p $O; L() { python3 tools/ml1-live.py "$@"; }
for c in ${=CITIES:-san-francisco paris-centre}; do
 L start $c --at=props --on=rent GP_PROPSLOG=1 GP_GOODSLOG=1 --mine=geo/props.hpp,godot/src/veg_port.h,godot/src/goods_port.cpp | tail -1 || exit 1
 if [ $c = san-francisco ]; then a=("ll=37.7600,-122.4213 bearing=0 dist=30 up=3 aim=1" "ll=37.7955,-122.4082 bearing=0 dist=30 up=3 aim=1" "ll=37.7868,-122.5060 bearing=200 dist=60 up=12 aim=1" "ll=37.7683,-122.4415 bearing=0 dist=50 up=9 aim=1" "ll=37.7686,-122.4755 bearing=0 dist=60 up=9 aim=1")
 else a=("ll=48.8536,2.3385 bearing=0 dist=30 up=3 aim=1" "ll=48.8420,2.3495 bearing=0 dist=30 up=3 aim=1"); fi
 for i in {1..${#a}}; do L shot $O/$c-v$i.jpg "${a[$i]}" --at=props --w=800 | tail -1; L log --at=props --n=300000 | grep -E '^(PROP|ROCK|CRATES)' | sort -u >> $O/$c.log; done
 sort -u $O/$c.log -o $O/$c.log
 python3 -I - $c $O <<'P' > $O/cams
import sys
R=[l.split() for l in open(f'{sys.argv[2]}/{sys.argv[1]}.log')]
def cam(r,d): print(f'x={r[2]} z={r[3]} bearing={(float(r[4])+180)%360:.0f} dist={d} up=1.6 aim=0.5')
for x,z in((-8268,-810),(-2596,-2746),(-5592,-2712)):   # Lands End, Buena Vista, Golden Gate Park (m from the middle of the city)
    v=sorted((r for r in R if r[0]=='ROCK' and float(r[4])>.7),key=lambda r:(float(r[2])-x)**2+(float(r[3])-z)**2)
    if v and sys.argv[1]!='paris-centre': r=v[0]; print(f'x={r[2]} z={r[3]} bearing=20 dist=7 up=2.2 aim=0.4')
v=[r for r in R if r[0]=='PROP' and r[-1]=='park' and any(w in r[1] for w in('statue','season','bust','faun'))]
for r in v[:1]: cam(r,4.5)
for w in('prop-crate','prop-flower'):
    v=[r for r in R if r[0]=='PROP' and r[1].startswith(w) and r[-1]=='shop']
    for r in v[:1]: cam(r,4.5)
P
 n=0; while read -r l; do n=$((n+1)); L shot $O/$c-c$n.jpg "$l" --at=props --w=800 < /dev/null | tail -1; done < $O/cams
 L stop --at=props
done
for k in GP_NOPROPS=0 GP_NOPROPS=1; do [ $k = GP_NOPROPS=0 ] && e=GP_X=1 || e=$k; L start paris-centre --at=props --on=rent --no-build --size=1280x590 --phone=low GP_TIME=day ENGINE_GPUTIME=1 $e | tail -1; sleep 40; L shot $O/low-$k.jpg "ll=48.8536,2.3385 bearing=0 dist=6 up=1.6 aim=1" --at=props --w=800 | tail -1; L do 'wait 1' 'bench 190 props' --at=props > /dev/null; echo "LOW $k $(L log --at=props --n=400 | grep '^BENCH' | tail -1 | cut -c1-300)"; L stop --at=props; done; echo ALLDONE
