# Adding a city
A city is data. Montreal and Tokyo have theirs (`runtime/data/regions/{canada,quebec,japan}.json`, `runtime/data/cities/{montreal,tokyo}/city.json`) but no baked map, so `"map": false` keeps them out of the menu.

## See the profile before there is a map
    python3 runtime/tools/postbake.py san-francisco --as tokyo          # again after each change of the data
    runtime/build/engine/cityride --city=san-francisco --as=tokyo       # any program: CITY_AS=tokyo
    CITY_AS=tokyo python3 runtime/tools/look.py --city=san-francisco --ll=37.7602,-122.42145 --view="bearing=3 dist=28 up=3 aim=4"
The map keeps its own ground, houses and lists of places. Its landmarks are off, because their files go by the region.

## Steps
In a fresh clone, first restore the game's binaries, which are not in Git ([BINARIES.md](../docs/archive/plans/bake-refactor/BINARIES.md), section 4).
1. **Region**, if none fits: `runtime/data/regions/<region>.json` with `extends`. Only what differs. Fields and keys: `runtime/geo/profile/*.hpp`, `geo/furniture_catalog.hpp`. A key that no catalogue has is drawn as nothing or as the default: write it on the list of wishes below, not in the data.
2. **City**: `runtime/data/cities/<city>/city.json` (id, names, origin, box, region, language, time zone, bicycle), with `"map": false` until step 5.
3. **Language**, if new: `runtime/data/languages/<lang>/`. A subject that is missing leaves signs empty, nothing breaks. City words: `cities/<city>/words/`.
4. **Bake**: `python3 runtime/tools/postbake/bake_regions.py` for a new region, a place and a recipe, the downloads, then `python3 bakery/bake MAP` and `bakery/bake use MAP`. Start with a small box. Step by step: [bakery/NEW-MAP.md](../bakery/NEW-MAP.md).
5. Take out `"map": false`; `python3 runtime/tools/postbake/city_list.py` (menu and web page). The menu picture is `shot`.
6. **Post-bake**: `python3 runtime/tools/postbake.py <city>`. Then the lists of places, `cities/<city>/places/*.json` (CITY-MODULES.md, "Lists of places") and what is true of single places, `cities/<city>/profile/*.json`. None is required.
7. **Landmarks**: `public/landmarks/<city>.json`. Use the city's name, not the region's, or a second city of the region gets them too.
8. **Packs and web**: nothing by hand. `python3 runtime/tools/files.py start` writes `web-site/start-<city>.txt`, `bash runtime/tools/packs.sh` the packs, both from the declared files (ASSETS.md); a file the city lacks is an error with its name.
9. **Tests**: `tests/snap/tiles-<city>.txt` for world-snap; `RUN=headless bash runtime/tools/smoke.sh 60 <city>:desktop`; a soak of several seeds.

## What the trial showed (29 Dec 2026)
60 s hands-off, headless: Paris and San Francisco as Montreal and as Tokyo all pass. Tokyo first crashed: a language without shop labels (mended for any language). Paris and San Francisco under their own names are unchanged (world-snap, quick).

Seen in pictures: road paint, yellow or white centre lines, side of driving, shop words, people and mix of cars follow the profile. Still the map's own city:
- **Houses.** Haussmann fronts with iron balconies in Paris; wooden Victorians with bays in San Francisco. The style of a house comes from the bake, and in Paris also from the list `front-quarters`. The profile's palettes only colour a style that is there.
- Paris: stone and widths of the streets, no trees where the map has none.
- San Francisco: yellow pads at the crossings, pink-flowering street trees (probably the map's own tree list; not looked into), cobra lamps, wide roads.
- As Montreal: red kerbs, a habit of the United States that comes with `roadPaint: ""`.

## Code that still cannot say it with data
- The bake: what still shows two cities is in [bakery/NEW-MAP.md](../bakery/NEW-MAP.md), "Where two cities still show".
- By region name, with San Francisco or nothing for all others: aircraft (`aircraft.hpp`), colonies of birds and critters, hand-kept markets, litter places, 3D letters, names on the map (`map_data.cpp`), deliveries (`deliveries.hpp`: no dishes of its own means none). Most are on the list in CITY-MODULES-LEFT.md.
- `roadPaint` is one word for a whole country's marks ("" or "paris"): kerb colours, stop lines and STOP words should be fields of their own.
- One second language a city (`shopDistricts`): Signs keeps one list. Montreal's Chinatown is fine, a city with three quarters is not.
- Left driving: list in CITY-MODULES.md, "Driving side"; contacts of cars in San Francisco with seed 2 (TODO.md).

## Montreal: wanted
Pictures
- [ ] ARRÊT for the stop sign. `assets/roadsigns/ca.json` borrows the United States' pictures and leaves out those that speak English or count in miles: also wanted are the plate "toutes directions", MAXIMUM 40 and 50, one way (white arrow on black, no words), the green ring of what is allowed, no parking with hours in French, the bicycle route
- [ ] street blades in the city's own colours and layout: the page of blades (`signs.hpp` bladeAtlas) has one look, no key for it
- [ ] fleur-de-lis flag beside the maple leaf (`flags.national` takes "maple-leaf"; its leaf is a lozenge)
- [ ] posters, vans and boards in Quebec French (today those of France), licence plates
Catalogue
- [ ] brick duplex and triplex in a row, flat roof with a cornice, **outside stairs** (straight and curved, iron), a balcony on each floor; grey stone fronts with bays
- [ ] red Canadian post box, the city's metro entrance, BIXI docks, orange cones, winter tyres and snow later
- [ ] horizontal signals (Quebec), blue and white buses, police and ambulance of the city, yellow school buses in the mix
Code
- [ ] yellow and white painted blocks at crossings; reserved and two-way cycle lanes with posts (REV)
- [ ] a pedestrian street in summer (streetRules has noCars; terraces on the carriageway do not exist)
Data: box, OSM extract, ground (the city's lidar), roofs, trees and kiosks (city's open data), viewpoints, tours, Mount Royal's walks.

## Tokyo: wanted
Pictures
- [ ] Japanese road signs (`roadSigns` is null: a `jp` catalogue; the red triangle 止まれ for stop), the word 止まれ on the road, blue plates with block numbers at corners
- [ ] `ja` has only a start: shop labels, window words, vans, boards, posters, shouts. Characters must be on `assets/signs/scripts.png` (made by `sign-scripts.py` for the characters asked for)
Catalogue
- [ ] vending machines, kei cars and kei vans, Tokyo taxi with its light, red round post boxes, poles with wires and transformers, konbini fronts, lanterns and noren, koban, shrine gates, horizontal signals with their own green
- [ ] house styles: narrow tiled blocks of 4 to 10 storeys, small houses with carports, balconies with air conditioners, signs on roofs. No style fits today
Code
- [ ] **shops above shops**: a shop is a bay of the ground floor. Wanted: a list of trades per storey for one house, and the column of upright signs that names them
- [ ] **multi-bay shops**: a known shop gets a run of bays on one wall (`shop_wish.hpp` spansOf). Wanted: one that takes the whole front, round the corner, or several storeys (department store, konbini, pachinko)
- [ ] a whole city in upright script: `writing.direction` works for the boards that stand out from a wall, not for a sign on the front; nobody has seen it in a picture yet
- [ ] streets without pavements, with a painted green or white edge; crossings where all walk at once
- [ ] **decks**: elevated expressways over streets and rivers, station squares on two levels, footbridges round a junction. The lists are ready (`decks.json`, `tunnels.json`, SURFACES.md), the first real use is open
- [ ] left driving at one-way streets, roundabouts, mast arms, van doors
- [ ] **a much larger map**: today's boxes are 29 x 12 and 18 x 14 km. The index, the ride graph (one file, held whole; Paris: 14 MB for bikes, 28 MB for walkers), farmass and the map page are read at once: measure them with a box twice the size of Paris before baking all of it; the ride graph has to come in parts
- [ ] **routing** over that map: today's search runs over the whole graph in memory; it needs levels (main roads first) or regions
Data: box, OSM extract (Kanto), ground (GSI 5 m), building heights (PLATEAU), railways: Tokyo has far more track over and under streets than either city.

## A city that drives on the left
Set in the region: `traffic.side: "left"` and, separately, `traffic.driver: "right"` where the cars have the wheel there. A sign catalogue with that country's faces (keep-left, roundabout arrows). Never set `TUNE_turned_map_ON`: it is for tests on a map drawn for the right.
Look at, in the first ride: (1) a roundabout: cars and rider clockwise, `left_side_test CITY` counts the rings (it expects a map for the right: turn its two expectations round for this city); (2) a divided avenue: the oncoming half on the right, `oncomingAtKerb` true nowhere; (3) a street with lights: post, arm and walkers' head on the left; (4) one-way lanes: parked cars' heading, the bays' side; (5) bus stops and shelters on the left kerb, open to the road; bus lanes on the left; (6) a tram or two-track line: each track's direction; (7) contacts: `traffic_flow_test city=CITY sides=1` is of no use there (right would be the wrong side), compare the contacts an hour with Paris; (8) an expressway deck over a street: cars above and below each on their left.
A small Tokyo test area should hold: a roundabout or station loop, a divided avenue with an expressway over it, one-way lanes under 5 m, a bus stop, a level crossing.
