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

- `profile/air.hpp` (`air`: flocks and aircraft); `delivery.kitchens` (a file from the repo's root, "" = made up); `sound.ocean` = {coast, south, north} in degrees. roads: roadPaint and signals "fr", viaduct "iron"; bake_regions.py writes them back as "paris" for the TypeScript.

## Not done
1. Region strings: statues_port (folders "sf", "paris", "generic"), people_port `m.region` (looks unused: check), transit, viewpoints, landmarks_port `paris` flag, layers_port `m.paris`, affiches "kiosk-sf", street_entertainers.
2. Looks: shop_interiors, shop_rooms, shop_room_look, room_slots, shop_goods (Region/Town); home_windows (FLAT_SF/PARIS, shares; plan.sf in buildings, facade, facade_fine); ParisDress in facade.hpp; murals share, crossings table, rails.onBed; foot_bridges "sf-" kinds; names in furniture_fine*, works, kerb_fine; cemetery style keys.
3. Words: HOTEL, TABAC and room words by language.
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
