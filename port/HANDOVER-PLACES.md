# Handover: city data out of the headers (CITY-MODULES.md, step 2)
How it works: CITY-MODULES.md, "Lists of places". Work in `../port-b`, hand in as TWO-TREES.md says.

## Done
golf-courses, stairs, rail-gaps, metro-entrances, kiosks, stations, viewpoints, tours, bridges, roundabouts, courts, mural-quarters, ad-quarters, rocks, flower-gardens, front-quarters, shore-gardens, zoo-herds (with keepOut), cemeteries, entertainers, foot-low, setts.
Not of a city, read once when first needed: `assets/signs/letters3d.bin` (geo/letters3d_file.hpp, tools/letters-bake.py), `assets/bridges/masks.bin` (geo/bridge_masks_file.hpp, tools/masks-bin.py).

## Recipe
1. The old headers for dumping: `git archive 0f33add5 port/geo port/base | tar x -C SCRATCH/old`. A throwaway C++ file includes the header and prints JSON (numbers with the fewest digits that read back equal), a throwaway Python script hands it to `write_source(city, kind, data)` of tools/postbake/places.py, which writes one entry to a line. Never retype.
2. Positions: `"at": [lat, lon]`, rings `"ring"`. Local metres or tile numbers become lat/lon with that city's origin; if a seed hangs on the exact value, keep the digits or round after `toLocal`.
3. `port/geo/places/<kind>.hpp`: struct with KIND and `parse`. The algorithm takes the list (or `const Profile&`), never `bool paris`.
4. `python3 port/tools/postbake.py all`; one line in tests/places_test.cpp; path into web-site/start-<city>.txt; `python3 port/tools/city-names.py freeze`; commit.
5. `port/tools/world-snap-far.sh check --quick`, now and then without --quick.

Worked example, golf: RING() of geo/golf.hpp -> data/cities/san-francisco/places/golf-courses.json, geo/places/golf_courses.hpp; `golf::coursesOf(list, proj)`; tile_full.hpp turns it on with `placeFiles->has("golf-courses")`.

## Left, in this order
- Small: hand_looks (ENTRIES by OSM id, palettes, AREAS; loadHandLooks has no profile and about 25 callers in tests), night_lights, river_traffic/boat_fleet3/moored, balloons/ferris, aircraft/birds/critters/beach_life/dry_ground/bank_mend, town (heat grid by tile number), street_rules, bore_cut, game/deliveries, engine/app/map/map_data.cpp, the single places at the end of section a of CITY-NAMES.md.
- `isParisLook` still in ad_plan.hpp `build` (billboard shape, posters a stop: only when a city has no plan file).
- Large: paris_d3_rows (957 rows), sf_tower_rows*. Each row is a function that fills a TowerSpec from `fit`; it needs a reader for TowerSpec/BaseSpec/Tier/face (names of the fields as keys) and a program that prints the specs. First look which rows use more of `fit` than its height.

## Traps
- `places<T>()` gives a reference that lives as long as the profile: keep the ProfilePtr, never `const auto& x = profile::load(...)->places<T>()`.
- Drop a word from `modules` only after the code that asks for it is handed in. `golf` and `kiosk-spots` in san-francisco/city.json are such words: no code asks for them now.
- A test map (-mini) now has its city's lists, tours too: their stops may lie off the map.
- The far baseline is port-traced at 02cbfa0b. Data and code of the baseline must be of the same time (public/cities changes under us): save it again from a clean copy of port-traced after each rebase. The clock hands of landmarks follow the real time and differ from run to run. After a change that is meant to be seen, `world-snap-far.sh save` from a clean copy of the new state.
- `port-b/public/cities/<city>/` is now a real folder: links to the map, but a `post/` of its own. So `postbake.py` here does not touch what port-traced reads. After a hand-in run `postbake.py all` in port-traced too. Packs: build them in port-traced only (pack-lists.py does not follow the links here).
- A list tied to one bake (foot-low: edge ids) names its map in `bakedFor`; a -mini gets the file but not the effect.
- A list whose order seeds random choices keeps its old number (`draw` of zoo-herds).
- Something that outlives the profile (zoo) keeps its own copy of the list.
- 29 Dec, full far check: all tiles as the baseline. The 10 s ride of San Francisco differed in its traffic once (67 lines) and was the baseline exactly in three later runs of the same program: under load that ride is not quite repeatable. Run it again before looking for a cause.
