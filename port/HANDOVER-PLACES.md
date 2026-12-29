# Handover: city data out of the headers (CITY-MODULES.md, step 2)
How it works: CITY-MODULES.md, "Lists of places". Work in `../port-b`, hand in as TWO-TREES.md says.

## Done
golf-courses, stairs, rail-gaps, metro-entrances, kiosks, stations, viewpoints, tours, bridges, roundabouts, courts, mural-quarters.

## Recipe
1. The old headers for dumping: `git archive 0f33add5 port/geo port/base | tar x -C SCRATCH/old`. A throwaway C++ file includes the header and prints JSON (numbers with the fewest digits that read back equal), a throwaway Python script hands it to `write_source(city, kind, data)` of tools/postbake/places.py, which writes one entry to a line. Never retype.
2. Positions: `"at": [lat, lon]`, rings `"ring"`. Local metres or tile numbers become lat/lon with that city's origin; if a seed hangs on the exact value, keep the digits or round after `toLocal`.
3. `port/geo/places/<kind>.hpp`: struct with KIND and `parse`. The algorithm takes the list (or `const Profile&`), never `bool paris`.
4. `python3 port/tools/postbake.py all`; one line in tests/places_test.cpp; path into web-site/start-<city>.txt; `python3 port/tools/city-names.py freeze`; commit.
5. `port/tools/world-snap-far.sh check --quick`, now and then without --quick.

Worked example, golf: RING() of geo/golf.hpp -> data/cities/san-francisco/places/golf-courses.json, geo/places/golf_courses.hpp; `golf::coursesOf(list, proj)`; tile_full.hpp turns it on with `placeFiles->has("golf-courses")`.

## Left, in this order
- Small: ad_plan quarters(), front_styles quarterOf, rock_places (its X()/Z() use SF's origin and 111320 m a degree), flower_gardens users and garden_kit, cemeteries keep-offs, zoo_herds + zoo_keepouts, street_entertainers, hand_looks (ENTRIES by OSM id: names are notes), night_lights, river_traffic/boat_fleet3/moored, balloons/ferris, aircraft/birds/critters/beach_life/dry_ground/bank_mend, town (heat grid by tile number), street_rules, game/deliveries, shop name quarters.
- Large: paris_d3_rows*, sf_tower_rows* (one file a landmark), letters3d_data, bridge_masks_data, ride/foot_low_data, setts_data (.bin; Places reads only .json yet: add a reader for bytes).

## Traps
- `places<T>()` gives a reference that lives as long as the profile: keep the ProfilePtr, never `const auto& x = profile::load(...)->places<T>()`.
- public/cities is one folder for both working copies: the post-bake changes what the other copy's game reads. Drop a word from `modules` only after the code that asks for it is handed in. `golf` and `kiosk-spots` in san-francisco/city.json are such words: no code asks for them now.
- A test map (-mini) now has its city's lists, tours too: their stops may lie off the map.
- The far baseline is port-traced at 02cbfa0b. Data and code of the baseline must be of the same time (public/cities changes under us): save it again from a clean copy of port-traced after each rebase. The clock hands of landmarks follow the real time and differ from run to run. After a change that is meant to be seen, `world-snap-far.sh save` from a clean copy of the new state.
