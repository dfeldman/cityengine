# rooms-shots.sh TAG [times] [cities]: the streets of the glass-and-rooms check, in the game on ml1 (ON=rent: on a rented machine) -> runtime/build/live/rooms-t/TAG-CITY-TIME-K.jpg (+ -full)
T=$1; cd "$(dirname "$0")/../../../runtime"; D=build/live/rooms-t; mkdir -p $D
S=("ll=37.792282,-122.401352 bearing=187 dist=14 up=2 aim=5 fov=65" "ll=37.790868,-122.405226 bearing=101 dist=30 up=8 aim=6 fov=65" "ll=37.760283,-122.421327 bearing=-94 dist=11 up=1.7 aim=3.5 fov=65" "ll=37.794938,-122.407625 bearing=-9 dist=9 up=1.7 aim=3 fov=65")
P=("ll=48.871249,2.315764 bearing=30 dist=11 up=1.7 aim=3.5 fov=65" "ll=48.864398,2.346409 bearing=20 dist=9 up=1.7 aim=3 fov=65" "ll=48.852715,2.333366 bearing=177 dist=11 up=1.7 aim=3.5 fov=65")
for c in ${3:-san-francisco paris-centre}; do [ $c = san-francisco ] && V=("${S[@]}") || V=("${P[@]}")
 for t in ${2:-day dusk night}; do python3 tools/ml1-live.py start $c --at=rooms ${ON:+--on=$ON} --view=1 GP_TIME=$t $NB 2>&1 | tail -2
  python3 tools/ml1-live.py log --at=rooms --n=400 2>/dev/null | grep "^FAIL" | cut -c1-300 | head -4
  k=0; for v in "${V[@]}"; do k=$((k+1)); python3 tools/ml1-live.py shot $D/$T-$c-$t-$k.jpg "$v" --at=rooms --w=1100 2>&1 | tail -1 | cut -c1-160; done
  python3 tools/ml1-live.py stop --at=rooms 2>&1 | tail -1; NB=--no-build
 done; done
