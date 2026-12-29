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

- Done 2026-12-29: paris_d3_rows, paris_tower_rows and sf_tower_rows are port/data/landmarks/*.json (reader: geo/landmarks/tower_spec_json.hpp).
## Done on 29 Dec, second helper
- tunnel-styles, calm-beaches, night-lights, sky (heliports, soaring, seaRoute, seaPlanes), wildlife (birds, cats, ponds), dry-hills, markets, delivery-crossings, known-trees, cliffs, rowing-lakes; stairs has `byHand` and `built`. `profile/legacy.hpp` is gone: a test loads the city's profile.

## Left, in this order (section a of CITY-NAMES.md has the lines)
- Small lists: boat_fleet3 shipBerths (key by asset), river_traffic, moored, boats_port Waldo Point; balloons, ferris (their specs are asked by tests too); bank_mend hills and PARIS tunables (bank_close, bank_edge too); kerb_life Mission box; city_furniture LAMP_RULES; hand_looks (ENTRIES by OSM id, palettes, AREAS; loadHandLooks has no profile and about 25 callers in tests); map_data.cpp (names, outlines); town heat grid (by tile number: give it lat/lon); kiosk_spots; sky_life_port bench names; cemeteries_port.
- Region strings and `paris` flags: HANDOVER-FIELDS.md, "Not done".

## Traps
- `places<T>()` gives a reference that lives as long as the profile: keep the ProfilePtr, never `const auto& x = profile::load(...)->places<T>()`.
- Drop a word from `modules` only after the code that asks for it is handed in. `golf` and `kiosk-spots` in san-francisco/city.json are such words: no code asks for them now.
- A test map (-mini) now has its city's lists, tours too: their stops may lie off the map.
- The far baseline is port-traced at 02cbfa0b. Data and code of the baseline must be of the same time (public/cities changes under us): save it again from a clean copy of port-traced after each rebase. The Conciergerie in quays-cite (walls and clock hands, 9923 and 8 vertices) differs from run to run of one program: 2 hashes in 3 runs on 29 Dec. Not the real time (the shader turns the hands); cause not looked for, perhaps the order in which its ground arrives. After a change that is meant to be seen, `world-snap-far.sh save` from a clean copy of the new state.
- `port-b/public/cities/<city>/` is now a real folder: links to the map, but a `post/` of its own. So `postbake.py` here does not touch what port-traced reads. After a hand-in run `postbake.py all` in port-traced too. Packs: build them in port-traced only (pack-lists.py does not follow the links here).
- A list tied to one bake (foot-low: edge ids) names its map in `bakedFor`; a -mini gets the file but not the effect.
- A list whose order seeds random choices keeps its old number (`draw` of zoo-herds).
- Something that outlives the profile (zoo) keeps its own copy of the list.
- 29 Dec, full far check: all tiles as the baseline. The 10 s ride of San Francisco differed in its traffic once (67 lines) and was the baseline exactly in three later runs of the same program: under load that ride is not quite repeatable. Run it again before looking for a cause.
- mildCoastFlora takes the KnownTrees list. veg_test and city_street_test have no reference data in port-b (0 checks, 0/0 tiles): a pass or a fail there says nothing.
