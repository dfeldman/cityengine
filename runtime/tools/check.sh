#!/bin/bash
# Rebuild every port test from scratch and run it; fail on any compile error,
# any nonzero mismatch line, or any "0/0" (a comparison that compared nothing).
# Run from the repo root:  bash runtime/tools/check.sh [-j N]
set -u
cd "$(dirname "$0")/../.."
J=${J:-4}
CXX="${CLANG:-clang++} -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests -Iruntime/godot/src -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/engine/third_party/stb -Iruntime/engine/include -Iruntime/tools/people -Iruntime/engine/third_party/meshoptimizer/src -fno-access-control -w"
# The goldens come from node on arm64, whose sin/cos/atan2/exp round a*b+c once: x86 needs the same (geo/v8_fma.hpp), or 0.4% of the sines are 1 ulp off
[ "$(uname -m)" = x86_64 ] && CXX="$CXX -DGEO_EXACT_FMA -mfma"
LIBS=${LIBS:--lz}
export ENGINE_REPO="$PWD"   # the sources and maps every test reads: this copy, never another checkout
B=runtime/build
# SAN=address: the same tests with AddressSanitizer, in a folder of their own (all of it with the game: tools/asan-far.sh)
if [ -n "${SAN-}" ]; then
  B=runtime/build/tests-$SAN; CXX="$CXX -g -fno-omit-frame-pointer -fsanitize=$SAN -fsanitize-recover=$SAN -D_GLIBCXX_SANITIZE_VECTOR"
  export ASAN_OPTIONS=${ASAN_OPTIONS:-halt_on_error=0:detect_leaks=0:handle_abort=1}
fi
mkdir -p "$B"
# test name | args (one run per line); env prefix allowed
RUNS=(
  "caps_test|" "tiles_test|" "facade_test|" "roofs_test|" "terrain_test|" "grade_test|" "open_ground_test|"
  "rec_building_test|" "rec_callsite_test|" "callsite_extra_test|" "rec_city_helpers_test|"
  "city_buildings_test|" "city_state_test|cite-mini" "city_state_test|sf-mini"
  "city_ground_test|cite-mini" "city_roads_test|cite-mini" "city_roads_test|maillot-mini"
  "PREPARE=1 city_roads_test|tuileries-mini" "city_bridges_test|cite-mini"
  "city_furniture_test|cite-mini" "city_street_test|cite-mini" "city_street_test|sf-mini"
  "datafs_test|" "profile_test|" "values_test|" "words_test|" "upright_test|" "places_test|" "roof_slabs_test|" "decks_ask_test|" "stand_on_deck_test|" "surfaces_test|" "tunnel_fit_test|" "tunnel_room_test|" "holes_cut_test|" "terrain_same_test|" "models_test|" "landmarks_test|" "ride_graph_test|cite-mini" "start_place_test|" "city_twice_test|" "nameless_test|cite-mini" "ride_run_test|" "ride_run_test|bir-hakeim-mini" "model_walks_test|bir-hakeim-mini" "model_walks_test|paris-centre"
  "sim_traffic_test|" "sim_traffic_test|sf-mini 1" "sim_transit_test|sf-mini 1" "sim_transit_test|seguin-mini 1" "sim_transit_test|debussy-mini 1" "veg_test|cite-mini" "veg_test|jtg-mini" "plants_test|" "veg_palms_test|" "deck_plantings_test|" "treekit_test|detail" "quays_test|cite-mini" "bridge_structures_test|cite-mini" "stairs_test|montmartre-mini" "stairs_test|san-francisco" "game_loop_test|" "game_loop_test|bir-hakeim-mini" "tunnels_test|neuilly-mini" "tunnels_test|san-francisco sf" "covers_test|neuilly-mini" "covers_test|louvre-mini" "covers_test|bir-hakeim-mini" "covers_test|sf-mini" "grass_test|cite-mini" "delivery_test|cite-mini" "delivery_test|sf-mini" "carkit_test|" "daylight_test|" "shadows_test|" "lampglow_test|cite-mini" "lampglow_test|sf-mini" "distant_tile_test|louvre-mini" "distant_tile_test|sf-mini" "distant_tile_test|cite-mini"
  "avatarkit_test|" "avatarkit_anim_test|" "avatarkit_bike_test|" "holds_test|" "shop_names_test|" "players_test|" "people_test|" "zoo_test|" "skinned_glb_test|" "trig_test|" "extras_test|"
  "roses_test|" "garden_roses_test|" "trains_test|" "quickmarks_test|" "clocks_test|" "two_wheelers_test|" "boats_test|seine-centre-mini" "boats_test|cite-mini" "boats_test|san-francisco"
  "traffic_test|" "arcades_test|louvre-mini" "arcades_test|paris-centre" "road_signs_test|cite-mini" "road_signs_test|sf-mini" "road_signs_test|paris-centre" "vases_test|" "statues_test|cite-mini"
  "statues_test|paris-centre" "statues_test|san-francisco" "flags_test|paris-centre" "flags_test|san-francisco" "flags_test|fontenoy-mini paris-centre-placed" "terraces_test|cite-mini"
  "terraces_test|paris-centre" "cafe_diners_test|" "ride_clips_test|" "ride_fit_test|" "pois_test|" "signs_test|cite-mini" "signs_test|paris-centre" "signs_test|sf-mini" "signs_test|san-francisco"
  "paris_houses_test|versailles-mini" "paris_houses_test|sevres-mini" "paris_houses_test|paris-centre" "cemeteries_test|montmartre-mini" "cemeteries_test|paris-centre" "cemeteries_test|san-francisco"
  "overhead_test|sf-mini" "overhead_test|porte-versailles-mini" "overhead_test|san-francisco" "overhead_test|paris-centre" "fringe_test|cite-mini" "fringe_test|paris-centre" "fringe_test|san-francisco"
  "shore_test|san-francisco" "shore_test|sf-mini" "beach_surf_test|san-francisco" "beach_surf_test|sf-mini"
  "aircraft_test|" "birds_test|" "critters_test|" "dogs_test|" "dogkit_test|" "far_clusters_test|" "golf_test|" "golf_fence_test|" "balloons_test|"
  "street_entertainers_test|spots cite-mini" "street_entertainers_test|spots paris-centre" "street_entertainers_test|spots san-francisco" "street_entertainers_test|props" "street_entertainers_test|layout" "street_entertainers_test|clips"
  "hud_test|" "ferris_test|" "transit_test|" "tour_test|" "collide_test|" "trace_grid_test|paris-centre" "trace_grid_test|san-francisco" "free_rider_test|" "building_ivy_test|paris-centre" "building_ivy_test|sf-mini" "street_mosaics_test|paris-centre" "street_mosaics_test|cite-mini" "shop_interiors_test|cite-mini" "shop_interiors_test|paris-centre" "stairway_test|" "polygon_clipping_test|"
  # tests of 23/24 December (the ones with a city argument run where public/ and data/ are: ".")
  "arms_test|" "beach_life_test|" "cast_follow_test|" "cast_riding_test|" "cast_sitting_test|" "child_traffic_test|" "cloth_test|" "far_form_test|runtime/assets /tmp/far.ppm 380 240"
  "fences_test|. paris-centre 48.8530 2.3400 900 2" "fences_test|. san-francisco 37.7760 -122.4330 900 2" "foot_low_test|san-francisco" "foot_low_test|paris-centre" "fpv_test|grips=1" "free_watch_test|"
  "front_fences_test|. san-francisco 2" "CITY=san-francisco front_life_test|37.7600,-122.4200,300" "CITY=paris-centre front_life_test|48.8735,2.3400,300" "front_styles_test|. paris-centre"
  "green_wave_test|" "hands_test|" "jam_test|paris-centre rand 30 0/1 1" "kerb_test|. san-francisco 2" "kerb_test|. paris-centre 2" "lane_doors_test|count san-francisco 37.7600 -122.4200 300"
  "marin_test|37.7600,-122.4200,300" "mem_ladder_test|" "motion_test|" "night_lights_test|. san-francisco 2" "night_lights_test|. paris-centre 2" "paris_furniture_test|" "poi_bays_test|"
  "pots_test|. san-francisco 2" "pots_test|. paris-centre 2" "roof_posts_test|" "ride_big_test|" "square_benches_test|" "street_rails_test|" "strollers_test|" "traffic_flow_test|" "traffic_flow_test|sides=1 minutes=10 seeds=12" "left_side_test|paris-centre" "left_side_test|san-francisco" "trams_test|san-francisco track" "trams_test|paris-centre track"
  "transit_speed_test|san-francisco streetcar 3" "transit_speed_test|san-francisco cable 3" "us_furniture_test|" "waterfowl_test|public/cities/paris-centre/v3 paris" "works_test|. san-francisco 2" "works_test|. paris-centre 2"
)
# Runs that no longer say anything, with the reason: "test args: why"
RETIRED=(
  "tsport_lm_test: was landmarks_test under a second name (the same source)"
)
fail=0
[ -n "${FAR-}" ] || python3 runtime/tools/files.py check || fail=1        # every data path in the sources is declared (runtime/data/files), every declared file is there
[ -n "${FAR-}" ] || python3 runtime/tools/files.py start --check >/dev/null || fail=1  # the page's start lists are what the declarations say
python3 runtime/tools/loose-loops.py || fail=1  # a loop over part of a temporary: empty on one machine, fine on another
python3 runtime/tools/city-words.py || fail=1   # a word drawn in the world stands in runtime/data, not in the code
python3 runtime/tools/same-names.py || fail=1   # one name defined in two files: the linker keeps one of them without a word
[ -f runtime/build/trig.bin ] || node runtime/golden/trig.mjs >/dev/null 2>&1  # trig_test input (1M Math.sin/cos samples)
[ -f runtime/golden/out/people.json ] || npx vite-node runtime/golden/people.ts >/dev/null 2>&1  # people_test golden
[ -f runtime/golden/out/zoo.json ] || npx vite-node runtime/golden/zoo.ts >/dev/null 2>&1  # zoo_test golden 
[ -f runtime/golden/out/players.json ] || npx vite-node runtime/golden/players.ts >/dev/null 2>&1  # players_test golden
[ -f runtime/golden/out/holds.json ] || npx vite-node runtime/golden/holds.ts >/dev/null 2>&1  # holds_test golden (lounge clips, beachwear)
[ -f runtime/golden/out/tour.jsonl ] || npx vite-node runtime/golden/tour.ts >/dev/null 2>&1  # tour_test golden
[ -f runtime/golden/out/collide.jsonl ] || npx vite-node runtime/golden/collide.ts >/dev/null 2>&1  # collide_test golden (the rider's pedestrian bump)
# ONLY='regex': only the runs whose line matches it. KEEP=1: do not build again what stands there (a second round). J: compilers and runs at once.
if [ -n "${ONLY-}" ]; then R2=(); for r in "${RUNS[@]}"; do [[ "$r" =~ $ONLY ]] && R2+=("$r"); done; RUNS=("${R2[@]}"); fi
built=()
for r in "${RUNS[@]}"; do
  t=${r%%|*}; t=${t##* }
  [[ " ${built[*]-} " == *" $t "* ]] && continue
  built+=("$t")
  [ -f "runtime/tests/$t.cpp" ] || { echo "MISSING runtime/tests/$t.cpp"; fail=1; continue; }
  [ -n "${KEEP-}" ] && [ -x "$B/$t" ] && continue
  rm -f "$B/$t"
  X=""; [ $t = far_form_test ] && X="runtime/engine/third_party/meshoptimizer/src/*.cpp"
  [ $t = tunnel_room_test ] && X="runtime/godot/src/landmarks_port.cpp"   # (a unit of its own: its headers and the tiles' have names in common)
  ( $CXX $X "runtime/tests/$t.cpp" $LIBS -o "$B/$t" 2> "$B/$t.err" || $CXX -std=c++20 $X "runtime/tests/$t.cpp" $LIBS -lpthread -o "$B/$t" 2> "$B/$t.err" || echo "COMPILE FAIL $t" ) &
  while [ "$(jobs -rp | wc -l)" -ge "$J" ]; do sleep 0.2; done
done
wait
one() {  # one run: its verdict goes to $2
  local r=$1 pre args t env="" log rc out bad
  pre=${r%%|*}; args=${r#*|}; t=${pre##* }
  [ "$pre" != "$t" ] && env=${pre% *}
  if [ ! -x "$B/$t" ]; then echo "FAIL  $t: did not compile ($(grep -m1 error $B/$t.err))"; return; fi
  log=$2.log  # watchdog: ${CHECK_MAX:-900}s per run, or 300s with no output
  local d=. bin="$B/$t"; case $t in beach_life_test|cast_follow_test|cast_riding_test|fpv_test|hands_test) d=runtime; bin="${B#runtime/}/$t" ;; esac  # these read assets/ from runtime/
  ( cd $d && exec bash "$OLDPWD/runtime/tools/capped.sh" "${CHECK_MAX:-900}" "${CHECK_IDLE:-300}" "$OLDPWD/$log" env $env "$bin" $args ); rc=$?; out=$(cat "$log")
  bad=$(echo "$out" | grep -aE " 0/0 |[1-9][0-9]* (failed|failures|mismatch)|FAIL|ERROR: AddressSanitizer" | grep -avE " 0 (failed|failures|mismatch)" | head -${LINES_BAD:-3})
  if [ $rc -ne 0 ] || [ -n "$bad" ]; then echo "FAIL  $env $t $args (rc=$rc)"; echo "$bad" | sed 's/^/      /'
  else echo "ok    $env $t $args: $(echo "$out" | tail -1 | cut -c1-90)"; fi
}
mkdir -p $B/check; n=0
for r in "${RUNS[@]}"; do
  n=$((n + 1)); ( t0=$SECONDS; one "$r" "$B/check/$n" > "$B/check/$n.txt" 2>&1; echo "      [$((SECONDS - t0))s] $r" >> "$B/check/$n.txt" ) &
  while [ "$(jobs -rp | wc -l)" -ge "$J" ]; do sleep 0.2; done
done
wait
for i in $(seq $n); do cat "$B/check/$i.txt"; grep -q '^FAIL' "$B/check/$i.txt" && fail=1; done
for r in ${RETIRED[@]+"${RETIRED[@]}"}; do echo "retired  $r"; done
exit $fail
