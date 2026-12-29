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

## Not done
1. Left for the merge with port-b (it edits these files): stationsFor, gamePoints, `region()` in engine/app transit.cpp and viewpoints.cpp; statues_port, quickmarks_port, people_port (beaches, extra courts); hotspotsOf; tile_full.hpp extra_courts; tunnels and borecut tables; nl::places.
2. `isParisLook`/`isSanFranciscoLook` left elsewhere: `grep -rn "isParisLook\|isSanFranciscoLook" port/geo port/godot/src`. Furniture: city_furniture.hpp (seats, bollards), city_clutter.hpp (kiosk, column, paint). ground_port.h `paris` still feeds landmarks, shop rooms, shop steps and fence::beds. veg_port.h (flora, woodWalls, propsParis, garden places). ferris_port (which wheel), goods_port (boards), signs_port, signs.hpp. free_glue.hpp:27 water level (-85 / -5.9). layers_port: the porch of the Sacre-Coeur.
3. Not begun: pots.*, murals.rate, homes.windows, crossings.table, rails.onBed, ground.pavement / kerb / grass / sand, banks.coastX, furniture_port and studio_port, aircraft.hpp:313,330 (sky places by region), graffiti set in ride_port.cpp:1016 (a picture set: language step).
4. Catalogs: `data/catalogs/` does not exist and was not judged; idea: city_profile replaces "@file/key" by the entry.
5. Language stand-ins: `locale.language == "fr"` picks trades, POMPIERS, sides-fr.webp, customers' lines, the bump banner.
6. Many locals are still called `paris` though they hold a trait or a field (city_bridges, city_retaining, city_ground, fences): rename when touched.
7. Open from traffic.side: San Francisco seed 2 kept left had 31 touches and 162 car-car contacts in 10 minutes (right: 2 and 39); not looked into. Test: `tests/traffic_flow_test.cpp` (build with -fno-access-control).

## Recipe
Header in geo/profile + member and parse line in profile.hpp; value in data; top-level name in CPP_ONLY (tools/postbake/bake_regions.py); default compared in tests/profile_test.cpp; then
    python3 port/tools/postbake.py all city_profile
    J=4 bash port/tools/world-snap.sh check [--quick]      # a header change: about 10 minutes, run in the background
    ONLY='regex' J=4 bash port/tools/check.sh | grep '^FAIL'      # compare with tests/known-fails.txt
    python3 port/tools/city-names.py freeze

## Traps
- `public/cities` is ONE folder for both worktrees. city_profile run in one drops the keys that only the other knows. It happened on 29 Dec: `origin` and `places` of port-b were lost for a while and put back by hand, the file is now the union. Until both branches are merged, whoever runs it must put the other's keys back; after the merge run it once.
- world-snap baseline: saved at the commit before the first field. A check now lists 33 lines, all `region:` keys (it prints 30: raise MOST in world_snap_diff.py to see all); anything else is a real difference. Not covered by it: cloud of the day, lamp warmth, UI texts, how the bicycle and taxis look.
- `sims:signal_lamps` in San Francisco's ride-10s differed once in a full check (both cities at once), then was equal in three single runs: it seems to depend on timing; cause not looked for.
- Do not edit headers while a build runs. Lines are very long: cut every grep.
