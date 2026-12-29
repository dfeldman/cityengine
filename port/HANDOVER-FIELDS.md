# Handover: region values into the profile (light, people, traffic, nature)
Task: CITY-MODULES.md rules; "Fields" in CITY-NAMES.md. The code must not know which city it draws. Never push.

## Done (each value is in data/regions or data/cities; both cities unchanged in a full world-snap)
- `profile/light.hpp`: light, sky.days, lamps. `profile/people.hpp`: density, cycling, wardrobe key ("everyday", "layers"), colours, helmets, schoolBags, carry, raincoats, dogs, buskers, acts; and `bike` (city.json).
- `profile/traffic.hpp`: mix, wagons, refuseTrucks, towTrucks, greyDust, twoWheelers, busLivery, busSkin, taxi, delivery.timeFactor. `profile/sound.hpp`: bank.
- CarFleet and CrowdFleet hold a ProfilePtr; CastFleet, CastRiders, DogsPort get only their values. The game's UI asks `ride->profile()`.
- try-build and the iOS app carry the `.libs`. The iOS app itself was not built or run with them.

## Not done
1. traffic.side: done (CITY-MODULES.md "Driving side" lists what still assumes the right). Open: San Francisco seed 2 kept left for 10 minutes had 31 touches and 162 car-car contacts (right: 2 and 39), the other five rides were alike on both sides; not looked into, perhaps the one-way layout of the map. Test: `tests/traffic_flow_test.cpp` (build with -fno-access-control) prints head-on cars and the side driven on.
2. traffic.density, traffic.parked, people.warmShare: done. `profile.json` was NOT regenerated for them (the defaults in the structs say the same, and a run here drops port-b's keys).
3. Catalogs: `data/catalogs/` does not exist. Colours, mixes and dog weights stand in the region files; the two wardrobes are code (avatarkit/spec.hpp). Idea: city_profile replaces "@file/key" by the entry, so the game still reads one file.
4. Wildlife: birds.hpp, critters.hpp, waterfowl.hpp, godot/src/sky_life_port.cpp. Flora is not in this task.
5. sound.water: sound_scene.hpp:87-89 compares `w.city == "sf"` (the bank's name). boats.moored.
6. transit.stock: trams_port.cpp (`bool paris`), transit_loop.hpp `t.paris`; region strings in transit, viewpoints, street_rules.h, people_port (`m.region`), hotspotsOf(id) in street_entertainers.hpp; engine/app: transit.cpp, viewpoints.cpp, tours.cpp, ui/options.cpp, ui/menu.cpp.
7. ride_port.cpp still asks isParisLook / isSanFranciscoLook (lazyCars, long decks, rails, banners, graffiti ...). `nl::places(bool)` waits for the tables of port-b.
8. Language stand-ins: `locale.language == "fr"` picks trades, POMPIERS, sides-fr.webp, customers' lines (step 4).
9. The rows done are not yet struck out in CITY-NAMES.md.

## Recipe
Header in geo/profile + member and parse line in profile.hpp; value in data; top-level name in CPP_ONLY (tools/postbake/bake_regions.py); default compared in tests/profile_test.cpp; then
    python3 port/tools/postbake.py all city_profile
    J=4 bash port/tools/world-snap.sh check [--quick]      # a header change: about 10 minutes, run in the background
    ONLY='regex' J=4 bash port/tools/check.sh | grep '^FAIL'      # compare with tests/known-fails.txt
    python3 port/tools/city-names.py freeze

## Traps
- `public/cities` is ONE folder for both worktrees. city_profile run in one drops the keys that only the other knows. It happened on 29 Dec: `origin` and `places` of port-b were lost for a while and put back by hand, the file is now the union. Until both branches are merged, whoever runs it must put the other's keys back; after the merge run it once.
- world-snap baseline: saved at the commit before the first field. A check now lists 10 changed `region:` keys a city (8 new, `origin` and `places` depending on who wrote last); anything else is a real difference. Not covered by it: cloud of the day, lamp warmth, UI texts, how the bicycle and taxis look.
- `sims:signal_lamps` in San Francisco's ride-10s differed once in a full check (both cities at once), then was equal in three single runs: it seems to depend on timing; cause not looked for.
- Do not edit headers while a build runs. Lines are very long: cut every grep.
