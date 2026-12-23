#!/bin/bash
# Rebuild every port test from scratch and run it; fail on any compile error,
# any nonzero mismatch line, or any "0/0" (a comparison that compared nothing).
# Run from the repo root:  bash port/tools/check.sh [-j N]
set -u
cd "$(dirname "$0")/../.."
J=${J:-4}
CXX="${CLANG:-clang++} -std=c++17 -O1 -ffp-contract=off -Iport/geo -Iport/tests -Iport/godot/src"
LIBS=${LIBS:--lz}
mkdir -p port/build
# test name | args (one run per line); env prefix allowed
RUNS=(
  "caps_test|" "tiles_test|" "facade_test|" "roofs_test|" "terrain_test|" "grade_test|"
  "rec_building_test|" "rec_callsite_test|" "callsite_extra_test|" "rec_city_helpers_test|"
  "city_buildings_test|" "city_state_test|cite-mini" "city_state_test|sf-mini"
  "city_ground_test|cite-mini" "city_roads_test|cite-mini" "city_roads_test|maillot-mini"
  "PREPARE=1 city_roads_test|tuileries-mini" "city_bridges_test|cite-mini"
  "city_furniture_test|cite-mini" "city_street_test|cite-mini" "city_street_test|sf-mini"
  "datafs_test|" "models_test|" "landmarks_test|" "ride_graph_test|cite-mini" "ride_run_test|" "ride_run_test|bir-hakeim-mini" "model_walks_test|bir-hakeim-mini" "model_walks_test|paris-centre"
  "overrides_test|louvre-mini" "overrides_test|tuileries-mini" "overrides_test|seine-centre-mini" "overrides_test|sf-mini" "overrides_test|paris-centre"
  "sim_traffic_test|" "sim_traffic_test|sf-mini 1" "sim_transit_test|sf-mini 1" "sim_transit_test|seguin-mini 1" "sim_transit_test|debussy-mini 1" "veg_test|cite-mini" "veg_test|jtg-mini" "plants_test|" "veg_palms_test|" "deck_plantings_test|" "treekit_test|detail" "quays_test|cite-mini" "bridge_structures_test|cite-mini" "stairs_test|montmartre-mini" "stairs_test|san-francisco" "game_loop_test|" "game_loop_test|bir-hakeim-mini" "tunnels_test|neuilly-mini" "tunnels_test|san-francisco sf" "covers_test|neuilly-mini" "covers_test|louvre-mini" "covers_test|bir-hakeim-mini" "covers_test|sf-mini" "grass_test|cite-mini" "delivery_test|cite-mini" "delivery_test|sf-mini" "carkit_test|" "daylight_test|" "shadows_test|" "lampglow_test|cite-mini" "lampglow_test|sf-mini" "distant_tile_test|louvre-mini" "distant_tile_test|sf-mini" "distant_tile_test|cite-mini"
  "avatarkit_test|" "avatarkit_anim_test|" "avatarkit_bike_test|" "holds_test|" "shop_names_test|" "players_test|" "people_test|" "zoo_test|" "skinned_glb_test|" "trig_test|" "extras_test|" "roses_test|" "garden_roses_test|" "trains_test|" "quickmarks_test|" "clocks_test|" "guimard_sites_test|paris-centre" "guimard_sites_test|cite-mini" "two_wheelers_test|" "boats_test|seine-centre-mini" "boats_test|cite-mini" "boats_test|san-francisco" "traffic_test|" "arcades_test|louvre-mini" "arcades_test|paris-centre" "road_signs_test|cite-mini" "road_signs_test|sf-mini" "road_signs_test|paris-centre" "vases_test|" "statues_test|cite-mini" "statues_test|paris-centre" "statues_test|san-francisco" "flags_test|paris-centre" "flags_test|san-francisco" "flags_test|fontenoy-mini paris-centre-placed" "terraces_test|cite-mini" "terraces_test|paris-centre" "cafe_diners_test|" "ride_clips_test|" "ride_fit_test|" "pois_test|" "signs_test|cite-mini" "signs_test|paris-centre" "signs_test|sf-mini" "signs_test|san-francisco" "paris_houses_test|versailles-mini" "paris_houses_test|sevres-mini" "paris_houses_test|paris-centre" "cemeteries_test|montmartre-mini" "cemeteries_test|paris-centre" "cemeteries_test|san-francisco" "overhead_test|sf-mini" "overhead_test|porte-versailles-mini" "overhead_test|san-francisco" "overhead_test|paris-centre" "fringe_test|cite-mini" "fringe_test|paris-centre" "fringe_test|san-francisco" "shore_test|san-francisco" "shore_test|sf-mini" "beach_surf_test|san-francisco" "beach_surf_test|sf-mini"
  "aircraft_test|" "birds_test|" "critters_test|" "dogs_test|" "dogkit_test|" "far_clusters_test|" "golf_test|" "balloons_test|"
  "street_entertainers_test|spots cite-mini" "street_entertainers_test|spots paris-centre" "street_entertainers_test|spots san-francisco" "street_entertainers_test|props" "street_entertainers_test|layout" "street_entertainers_test|clips"
  "ferris_test|" "transit_test|" "tour_test|" "collide_test|" "trace_grid_test|paris-centre" "trace_grid_test|san-francisco" "free_rider_test|" "building_ivy_test|paris-centre" "building_ivy_test|sf-mini" "street_mosaics_test|paris-centre" "street_mosaics_test|cite-mini" "shop_interiors_test|cite-mini" "shop_interiors_test|paris-centre" "stairway_test|" "polygon_clipping_test|"
)
# Runs that no longer say anything, with the reason: "test args: why"
RETIRED=(
)
fail=0
[ -f port/build/trig.bin ] || node port/golden/trig.mjs >/dev/null 2>&1  # trig_test input (1M Math.sin/cos samples)
[ -f port/golden/out/polygon_clipping.txt ] || npx vite-node port/golden/polygon-clipping.ts >/dev/null 2>&1  # polygon_clipping_test golden
[ -f port/golden/out/transit.jsonl ] || npx vite-node port/golden/transit.ts >/dev/null 2>&1  # transit_test golden (reads the ferris and balloons mirrors in out/)
[ -f port/golden/out/people.json ] || npx vite-node port/golden/people.ts >/dev/null 2>&1  # people_test golden
[ -f port/golden/out/zoo.json ] || npx vite-node port/golden/zoo.ts >/dev/null 2>&1  # zoo_test golden (and geo/zoo_herds.hpp)
[ -f port/golden/out/players.json ] || npx vite-node port/golden/players.ts >/dev/null 2>&1  # players_test golden
[ -f port/golden/out/holds.json ] || npx vite-node port/golden/holds.ts >/dev/null 2>&1  # holds_test golden (lounge clips, beachwear)
[ -f port/golden/out/tour.jsonl ] || npx vite-node port/golden/tour.ts >/dev/null 2>&1  # tour_test golden
[ -f port/golden/out/collide.jsonl ] || npx vite-node port/golden/collide.ts >/dev/null 2>&1  # collide_test golden (the rider's pedestrian bump)
[ -f port/golden/out/veg-jtg-mini.jsonl ] || npx vite-node -c port/golden/veg.vite.config.ts port/golden/veg.ts -- city=jtg-mini tiles=20 >/dev/null 2>&1  # veg_test jtg-mini golden (succulent zones)
[ -f port/golden/out/plants.jsonl ] || npx vite-node -c port/golden/veg.vite.config.ts port/golden/plants.ts >/dev/null 2>&1  # plants_test golden (landmark named plants)
# ONLY='regex': only the runs whose line matches it. KEEP=1: do not build again what stands there (a second round). J: compilers and runs at once.
if [ -n "${ONLY-}" ]; then R2=(); for r in "${RUNS[@]}"; do [[ "$r" =~ $ONLY ]] && R2+=("$r"); done; RUNS=("${R2[@]}"); fi
built=()
for r in "${RUNS[@]}"; do
  t=${r%%|*}; t=${t##* }
  [[ " ${built[*]-} " == *" $t "* ]] && continue
  built+=("$t")
  [ -f "port/tests/$t.cpp" ] || { echo "MISSING port/tests/$t.cpp"; fail=1; continue; }
  [ -n "${KEEP-}" ] && [ -x "port/build/$t" ] && continue
  rm -f "port/build/$t"
  ( $CXX "port/tests/$t.cpp" $LIBS -o "port/build/$t" 2> "port/build/$t.err" || echo "COMPILE FAIL $t" ) &
  while [ "$(jobs -rp | wc -l)" -ge "$J" ]; do sleep 0.2; done
done
wait
one() {  # one run: its verdict goes to $2
  local r=$1 pre args t env="" log rc out bad
  pre=${r%%|*}; args=${r#*|}; t=${pre##* }
  [ "$pre" != "$t" ] && env=${pre% *}
  if [ ! -x "port/build/$t" ]; then echo "FAIL  $t: did not compile ($(grep -m1 error port/build/$t.err))"; return; fi
  log=$2.log  # watchdog: ${CHECK_MAX:-900}s per run, or 300s with no output
  bash port/tools/capped.sh "${CHECK_MAX:-900}" 300 "$log" env $env "port/build/$t" $args; rc=$?; out=$(cat "$log")
  bad=$(echo "$out" | grep -aE " 0/0 |[1-9][0-9]* (failed|failures|mismatch)|FAIL" | grep -avE " 0 (failed|failures|mismatch)" | head -${LINES_BAD:-3})
  if [ $rc -ne 0 ] || [ -n "$bad" ]; then echo "FAIL  $env $t $args (rc=$rc)"; echo "$bad" | sed 's/^/      /'
  else echo "ok    $env $t $args: $(echo "$out" | tail -1 | cut -c1-90)"; fi
}
mkdir -p port/build/check; n=0
for r in "${RUNS[@]}"; do
  n=$((n + 1)); ( one "$r" "port/build/check/$n" > "port/build/check/$n.txt" 2>&1 ) &
  while [ "$(jobs -rp | wc -l)" -ge "$J" ]; do sleep 0.2; done
done
wait
for i in $(seq $n); do cat "port/build/check/$i.txt"; grep -q '^FAIL' "port/build/check/$i.txt" && fail=1; done
for r in ${RETIRED[@]+"${RETIRED[@]}"}; do echo "retired  $r"; done
exit $fail
