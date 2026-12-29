# Handover: region values into the profile (light, people, traffic, nature)
Task: CITY-MODULES.md rules; "Fields" in CITY-NAMES.md. The code must not know which city it draws. Never push.

## Done (each value is in data/regions or data/cities; both cities unchanged in a full world-snap)
- `profile/light.hpp`: light, sky.days, lamps. `profile/people.hpp`: density, cycling, wardrobe key ("everyday", "layers"), colours, helmets, schoolBags, carry, raincoats, dogs, buskers, acts; and `bike` (city.json).
- `profile/traffic.hpp`: mix, wagons, refuseTrucks, towTrucks, greyDust, twoWheelers, busLivery, busSkin, taxi, delivery.timeFactor. `profile/sound.hpp`: bank.
- CarFleet and CrowdFleet hold a ProfilePtr; CastFleet, CastRiders, DogsPort get only their values. The game's UI asks `ride->profile()`.
- try-build and the iOS app carry the `.libs`. The iOS app itself was not built or run with them.
- `profile/transit.hpp` (stock, the word for a tram, the cabin: funicular or gondola), `street_rules.hpp` (Market Street, Sunset Dunes, slow streets: `data/cities/san-francisco/profile/street-rules.json`), `surface.hpp` (surface.*, banks.*, bridges.*), `nature.hpp` (wildlife, boats.moored), `buildings.hpp` facade.*, `sound.hpp` water and ocean.
- Modules: mosaics, balloons, eiffel-night, far-clusters, salesforce-park. Traits now asked: haussmann, woodHouses, hillHouses, downtownGrid, quays, seaWall, gardenWalks, arcades.
- The list of cities: `python3 port/tools/postbake/city_list.py` writes `assets/cities.json` (game: `engine/app/cities.hpp`) and `web-site/cities.js` (page) from every `city.json` (title, tagline, shot, order). Run it after adding a folder. The page's road and building counts (STATS in splash.js) are still written there by hand; a city without them gets no numbers.
- `furniture_set.hpp` (`furnitureSet`: each thing picks an entry of `geo/furniture_catalog.hpp` by key; replaces pointFurniture, which bake_regions.py still derives for the TypeScript), `flags.hpp`, `flora` (nature.hpp), `wetBelow` (water.hpp), `surface.pavement/kerb/grass`, `banks.wildCoast`. GroundMats has `stones` (a Surface), no flag.

## Not done
1. `geo/profile/legacy.hpp` still stands. Users outside tests: ground_conform.hpp and ground_port.h (borecut), layers_port.cpp (SF_TUNNELS), tile_full.hpp and people_port.cpp (extra_courts), people_port.cpp (beaches), night_lights_port.h (places). All read tables that port-b moves: merge, switch them to `profile.places<T>()`, change the tests that use it, delete it.
2. At the merge: port-b's quickmarks_port.cpp reads `pointFurniture.metro`; it is `furnitureSet.metro` now. Then also: region strings in transit, viewpoints, people_port, statues_port.
3. Not begun: home_windows (FLAT_SF/PARIS, shares; plan.sf in buildings, facade, facade_fine, room_slots), murals rate, crossings table, rails.onBed, `paint == "paris"` in city_roads, "paris" in roads.signals and viaduct, ParisDress names, shop_interiors and shop_rooms Region, shop_goods Town, street_extras market Style, ad_plan and affiches "paris"/"sf", aircraft.hpp (2 sites), `paris` bools in birds, critters, waterfowl, sound_scene, part names in works_fine and kerb_fine, SF_/PARIS_ mark names (benches, shelters, bins), foot_bridges "sf-" keys, HOTEL/TABAC words, room-name patterns, kerb_life's Mission box, the garden city check in veg_port.
4. No field yet: shares of pots (they follow facade.doors), house bins, covers, path lamps, how far a kiosk slides, metro panel at every n-th.
5. Language stand-ins: `locale.language == "fr"` picks trades, POMPIERS, sides-fr.webp, customers' lines, the bump banner.
6. Many locals are still called `paris` though they hold a trait or a field: rename when touched.
7. `data/catalogs/` does not exist and was not judged. Open from traffic.side: San Francisco seed 2 kept left had more car contacts than right (tests/traffic_flow_test.cpp).

## Recipe
Header in geo/profile + member and parse line in profile.hpp; value in data; top-level name in CPP_ONLY (tools/postbake/bake_regions.py); default compared in tests/profile_test.cpp; then
    python3 port/tools/postbake.py all city_profile
    J=4 bash port/tools/world-snap.sh check [--quick]      # a header change: about 10 minutes, run in the background
    ONLY='regex' J=4 bash port/tools/check.sh | grep '^FAIL'      # compare with tests/known-fails.txt
    python3 port/tools/city-names.py freeze

## Traps
- `public/cities` is ONE folder for both worktrees. city_profile run in one drops the keys that only the other knows. It happened on 29 Dec: `origin` and `places` of port-b were lost for a while and put back by hand, the file is now the union. Until both branches are merged, whoever runs it must put the other's keys back; after the merge run it once.
- world-snap baseline: the full check at 3c8ba0a1 (29 Dec), so a check should list nothing but swapped `street_inst` pairs (below). MOST in world_snap_diff.py limits the list to 30.
- `sims:signal_lamps` in San Francisco's ride-10s differed once in a full check (both cities at once), then was equal in three single runs: it seems to depend on timing; cause not looked for.
- Do not edit headers while a build runs. Lines are very long: cut every grep.
- `port/tune/city.conf` overrides every TUNE default: the value in a header is not always the live one (cabinet kerb: .57 in code, .62 live). Rename or remove its line with the tunable.
- `street_inst:X,Y:0` and `:1` may swap in a check: splitInstances sorts by heap address and the number is in the name that is hashed. Same two counts = no change.
- macOS sed knows no `\b`: use perl. After a rename build with `-- -k` to see all errors at once.
