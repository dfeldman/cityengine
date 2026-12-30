# City modules: decisions and status
The why is in CITY-MODULES-PLAN.md. This file wins where the two differ. Every helper reads it first. Keep it under 150 lines.

## Rules for all new code
- Small files, one purpose each (aim under 300 lines), readable line lengths, a comment at the top saying what the file is for. Split a big file when you touch it for this work.
- No city name in shared code. Ask the profile for a value, a style key or a trait. No table of one city's data in a header: only tunables that never change without an app update (`TUNE`) stay in code.
- 15 to 20 cities are coming. Montreal next (French, Canadian road signs, drives right), then Tokyo (left, Japanese, vertical signs, shops above shops, many decks, a much bigger map).
- Files are read through `datafs`. On the web a file arrives only when asked for: nothing may assume a whole city is on disk, and a missing optional file means "none".
- The TypeScript is no longer kept in step and is no longer the oracle. The oracle for a refactor is `tools/world-snap.sh`: both cities unchanged.
- One commit per change, only your own files (`git add` by name), on `master`. Never push.

## Layers (an include may only go downwards)
0. `base/`: helpers without any knowledge (reading files, JSON, tunables).
1. `engine/src`, `engine/include`: rendering, windows. Knows nothing of cities. Which file does what: `engine/src/README.md`.
2. `geo/`: city building and simulation. Includes only `base`, so that it also builds without the engine.
3. `godot/src`: brings what geo builds into scenes (the folder keeps its old name for now).
4. `engine/app`: the game.

## Where a city's data lives (written by hand, in git)
| File | Holds |
|---|---|
| `runtime/data/cities/<city>/city.json` | id, name, origin, box, `region`, `language`, time zone, bike style, and under `profile` any region value this city overrides |
| `runtime/data/cities/<city>/profile/*.json` | what is true of single places and belongs in the profile (ground corrections, decks, street widths); all files are laid side by side |
| `runtime/data/cities/<city>/places/*.json` | lists loaded by the module that needs them: golf courses, viewpoints, tours, kiosks, ad quarters |
| `runtime/data/regions/<region>.json` | how the place is built: road paint and texture, road signs, bins, lamps, signals, palettes, driving side, traffic mix, densities, clothing. `extends` names a parent (`default` <- `north-america` <- `united-states` <- `san-francisco`); `traits` add up along the chain |
| `runtime/data/languages/<lang>/*.json` | one small file per subject: shop names, labels, words on signs; later which picture sets belong to it. `language.json` may say `{"extends": "fr"}` |
| `runtime/data/cities/<city>/words/` | the city's own words over its language: `*.json` always, `<lang>/*.json` only in that language |

`bakery/lib/city-model/regions.json` is now GENERATED from these for the old bake (`runtime/tools/postbake/bake_regions.py`).

The step `language` merges the words into `post/words.json`; `geo/words/` reads it, and `profile.words` hands it on (`words::Words`, never null). Code asks for a list or a word, never which language it is. A new subject: a file in the language's folder (`shop-names.json` becomes the key `shopNames`), a struct and a `parse` in `geo/words/`, one member in `words.hpp`. Lists have an order that decides who gets what: `{"insert": [[index, word]]}` puts a city's word into its place. Try another language: `tools/postbake/language.py CITY LANG OUT`, test `words_test`. `writing.direction` (across, upright) is read, nobody uses it yet.
The app's own texts (menus, help, jobs) stay English. A string table would be `runtime/data/ui/<lang>.json`, read in engine/app by one `tr("key")`; it follows the player's language, not the city's.

Region and language are independent: Montreal is a North American region with French. A district may have its own language (Chinatown).

## Post-bake
`runtime/tools/postbake/` holds one small step per file, run by `python3 runtime/tools/postbake.py CITY [step]` after the bake. It writes only to `public/cities/<city>/post/` and never touches the bake's files. First step: `city_profile` (merges default, region chain and city into `profile.json`). Later: plazas, holes, decks, tunnels.

**Never forgotten.** Each run writes `post/stamp.json`: every file made, with its size and check sum, and the sources it was made from. `python3 runtime/tools/postbake.py --check CITY|all` prints a line for each file missing, changed or older than its sources, and ends with 1. The game says the same once when a city is opened (`geo/profile/stamp.hpp`, lines `[postbake] ...`; the sources only where `runtime/data` lies beside it). `world-snap.sh`, `try-build.sh`, `build-packs.py` and `build-web.sh` refuse to go on until it is clean. A step reads its sources through `postbake/stamp.py` (`source()`, `names()`), or the stamp does not know them.

A map in another city's dress, to look at a profile that has no map yet: `python3 runtime/tools/postbake.py paris-centre --as montreal`, then `cityride --city=paris-centre --as=montreal` (`tools/postbake/dress.py`, `base/post_files.hpp`). Run the first again after every change of the data. How to add a city: NEW-CITY.md.

## Lists of places
`runtime/data/cities/<city>/places/<kind>.json` -> post-bake step `places` (checks, copies; a -mini gets its city's) -> `public/cities/<city>/post/places/` -> `profile.places<places::Kind>()`, read when first asked for (`runtime/geo/places/`, one small header a kind). The profile's `places` names the files that are there, so none is asked for in vain: `profile.placeFiles->has("golf-courses")`. A new kind: the JSON, its header, one line in `tests/places_test.cpp`, and its source in `by` of `places` in `runtime/data/files/city.json`; packs and start lists follow (`files.py start`). `profile.origin` is the origin of the map that is open.

## Selecting behaviour
Parameter -> profile field. Variant -> style key and a `switch`. Family behaviour -> trait. One place only -> a data file that exists for that city alone, or a module named in the profile's `modules`. Data present -> on (a golf course is on because the city has one).

## How to add a field to the profile
1. Data: write the value in the lowest file of `runtime/data` where it is true (`regions/default.json`, a region, a city's `city.json` under `profile`, or a file in its `profile/` folder), then `python3 runtime/tools/postbake.py all city_profile`.
2. Code: add a member with its default to the struct of that subject in `runtime/geo/profile/<subject>.hpp`, and one `take(j, "field", x.member);` to the parse function below it. The default must equal `regions/default.json` (`runtime/tests/profile_test.cpp` compares them). A new subject is a new header, one member and one `parse` line in `profile.hpp`.
3. Use: `CityData` and `City` own a `ProfilePtr profile`; everything else is handed a `const Profile&`, or only the value it needs. Do not parse the file again and do not pass JSON on. A trait is a bool in `traits.hpp` and a word in `traits`; a module is a word in `modules`, asked with `profile.modules.has("golf")`.
4. The TypeScript game does not know new fields: name a new top-level one in `CPP_ONLY` in `runtime/tools/postbake/bake_regions.py`.

No code compares the region's name; `profile.id` is only for finding files. A test that needs a profile loads the city's: `profile::load(".", "san-francisco")`.

## Driving side
`traffic.side` ("right", "left") -> `geo/traffic/side.hpp`. In the simulation a lane, a slot or a swerve is a KERB coordinate (+ towards the kerb one keeps to); `RideGraph::side` (+1, -1), set once from the profile, turns it into metres to the right. City building reads `profile->traffic.side`. Try it: `TUNE_side_DRIVE_SIDE=-1` before any program.
Follows the side: cars, buses, two-wheelers, cyclists, the rider's own place, turns and who gives way, parked cars' heading, one-way parking side, lane and stop lines, STOP words, painted bus and cycle lanes, road sign posts, Paris signal posts, which way a street track runs.
Also: signals of every style with their arm, side head and walkers' head (mirrored models, `signalFor(..., side)`), a delivery van's sliding door, the Golden Gate's cars.
Nothing turns a direction that comes from the map: one-way streets, roundabouts and mapped tracks of a left-driving city are right as they are. For a map drawn for the right, tests add `TUNE_turned_map_ON=1` (every one-way street the other way, in the tiles and the ride graph; roundabouts then run clockwise). Without it such a ride means little.
The driver's seat is `traffic.driver` ("left", "right"), of its own: it says which cars are sold there, not where they drive. Japan: right.
Tests: `left_side_test CITY` (rings, tiles against ride graph, lamps, van, seat), `traffic_flow_test sides=1` (contacts right against left, wrong half of the street). San Francisco, 60 pairs of 10 minutes: 195 contacts an hour right, 220 left (+13 %, standard error 6 %); Paris, 16 pairs: 71 and 56.
Not there on either side: nobody turns on red, buses do not halt at stops, walkers do not look before they cross. A bus stop stands where the map has it.
Still assumes the right: the doors of the city bus (a model with its doors on the right), the faces of signs (keep-right arrow, roundabout arrows: the sign catalogue's).

## Surfaces to come (design now, so that the refactor leaves room)
The ground is a height field; plazas, holes, decks and tunnels are not. Each becomes a post-bake list of polygons or ribbons with heights, and one runtime question "what can be stood on at x, z, near height y" answers for rider, people, cars and props alike. Groundwork, map of today and plan: SURFACES.md.

## Steps
- [x] 0 world-snap, gate on city names, inventory
- [x] 1 one profile (data files, post-bake merge, C++ `geo/profile/`)
- [x] 2 data out of headers (`data/cities/<city>/places`, `data/landmarks`)
- [x] 3 no city name in geo, godot/src and engine/app: 1767 hits then, 0 now (`tools/city-names.py`)
- [x] 4 language: words and picture sets; words on models: `words::thing` (small rest: CITY-MODULES-LEFT.md)
- [x] 5 furniture by key (`geo/furniture_catalog.hpp`); no shared catalogue of car mixes and liveries: no two regions share one yet
- [x] 6 layer gate; engine free of geo
- [x] 7 proof: Montreal and Tokyo are data and ride on the maps of Paris and San Francisco (NEW-CITY.md; it took a few general fixes in code, no city check; what still looks like the map's own city is listed there)
- [x] 8 surfaces: plazas, holes, decks, tunnels (groundwork only: roof parks use it, plazas are OFF, the rest is data; SURFACES.md)
- [x] 9 shaders: fewer programs, shorter compiles (numbers and what is left: `engine/shaders/README.md`)
- [x] 10 landmarks: one computed list (LANDMARKS-LEFT.md: every placed one has a builder), the far stand-ins of Paris, the water of landmark fountains; the tower rows are data (`data/landmarks/*.json`, read by `geo/landmarks/tower_rows.hpp`)
- [x] 11 files the game reads are declared (`data/files/*.json`, ASSETS.md "Declared files"): packs and the web version are made from them
