# A new city, from nothing to a bake

As done for `montreal-mini` on 29 December 2026: 1 km² of Saint-Henri with the canal, a market, a metro station, railways and a motorway. It is a test of the bake, not a destination. The city is two small files; times are the machine's.

| | What | Time |
|---|---|---|
| 1 | **Region** and **city**: `runtime/data/regions/<region>.json`, `runtime/data/cities/<city>/city.json` with `"map": false`, language ([runtime/NEW-CITY.md](../runtime/NEW-CITY.md), steps 1 to 3). For a new region then `python3 runtime/tools/postbake/bake_regions.py`: it rewrites `bakery/lib/city-model/regions.json`, of which each map reads its own region only | was there |
| 2 | **Place**: `runtime/data/cities/<city>/maps/<map>.json`: `id` (the file's name), `name`, `note`, `region`, `centre`, `radius` in metres (or `box`), `ground`, `styles` with weights (names in `runtime/data/buildings/styles.json`). An unknown or missing key is an error. `lib/bake/place.ts` | 13 lines |
| 3 | **Recipe**: `bakery/recipes/<map>.json`: `"extends": "standard"`, `"data": "<city>"`, the `box` of `courts`, what the city has not (`zoo-herds`, `overture-places`, `registers`), its posters if not the English ones (`ad-plan.posters`) | 15 lines, 6 of them the lidar |
| 4 | `python3 bakery/tools/area.py MAP FOLDER`: OpenStreetMap round the map, one question to Overpass; pins `osm-area-<city>`. Needs `osmium`. For more than about 5 km across: an extract of Geofabrik, cut with osmium, `bake source add` | 8 s, 2 MB |
| 5 | `python3 bakery/tools/downloads.py fetch MAP --cache FOLDER`: the ground, and all questions to OSM from the same file; pins them | 39 s |
| 6 | `python3 bakery/bake MAP` | 35 s; the first on a machine compiles the C++ planners before, 12 minutes on a busy one |
| 7 | `bake tests MAP`, `bake credits MAP`; `python3 bakery/tools/look.py MAP PICTURE.png`: numbers and a plan | 2 s |
| 8 | `python3 bakery/sources/deposit.py`, for the indexes (a new source needs a line in its `DATA`); `python3 bakery/tests/test_places.py` | not run for this test |

After a change in the ground everything runs again: 47 s.

## A source the bake does not know

One source file (`sources/<name>.json`: licence, credit, date), one folder in `lib/bake/downloads.json`, one optional line in `reads` of the step, one pass. Canada's lidar went in like this. Its pass, `lidar-from-cog`, reads any survey published as Cloud Optimized GeoTIFF in a Lambert projection with 32-bit floats: address, projection, grid of squares and credit are the recipe's, and only the blocks under the map are fetched (42 MB, not the file of some GB). Another projection is one more function in `lib/bake/cog.ts`. Trees of a city's register: `street-trees-from-register` knows San Francisco's columns only; a second register wants the columns as parameters.

## Rules that are words

Names of streets are parameters of `city`, empty by default: `quay-streets`, `lower-quay-roads`, `streets-of-stairs`, `cobbled-service-roads`. Look at them for each language.

## Where two cities still show

In modules copied from the browser game (`lib/city-model`), or in rules on names; a new city gets the default:

- `lib/city-model/buildings/building-types.ts:31`: rules that tell a house's style exist for two regions; others get the weights of the place file. Québec's duplexes are `brick`.
- `lib/city-model/plants/plantings.ts:247`, `lib/city-model/streets/ridefile.ts:58`, `lib/city-model/streets/overrides.ts:33`: compare the region's name.
- `lib/city-model/streets/ridegraph.ts:1650`, `lib/bake/foot-bridges.ts:71`, `lib/bake/river-bridges.ts:42`: names of bridges, `Pont|Passerelle|Viaduc`. `lib/bake/tunnel-mouths.ts:17`: names of quays.
- `runtime/tools/poi-bake.py:97, 307`: a shop's trade is Paris's or San Francisco's; Montréal's restaurants are `diner`.
- `steps/named-places/main.ts:10`: a quarter with a second language is a Chinese one.
- `steps/landmark-places`: lists of landmarks go by region, not city.

## Tokyo, beyond this

Seen in the code, not tried.

- **Left-hand traffic**: the profile has `traffic.side`, and no pass of the bake asks for it. Stop signs, signals and bus stops stand where OSM has their nodes. One-way streets keep OSM's direction. To check: which side the ride graphs and `lanes` take for the rider, and the approach side of signals.
- **Streets without names**: nothing needs a name, but names are what joins the pieces of a street, the word rules above match nothing, and `street_key` in `runtime/tools/poi/build.py` turns a shop to its street by the address. In Tokyo that is a block and a number, so shops would have no side: they need the nearest front instead.
- **Scripts**: names go through whole (UTF-8). `clean()` and `glyphs.json` drop what the letters on signs cannot draw, so most Japanese shops would vanish at `shops-mapped`; the letters come first. `fold()` compares names by words between spaces; Japanese has none. The list of private names is French and American.
- **Which name**: `name` only. `name:en` or `name:ja-Latn` for a second line is not kept.
- **Houses**: no style fits; storeys guessed from neighbours are poor where 2 and 10 storeys stand side by side. PLATEAU (heights, CityGML; mostly CC BY 4.0, check each) as a pass like `records-from-survey`.
- **Ground**: GSI's 5 m heights are open with a credit, but come as tiles of text or PNG in web projection: another reader, not `lidar-from-cog`. Sea level (`datum`) and land under it by the rivers: look at `wetBelow`.
- **Decks**: expressways over streets and rivers, stations on two levels. `multilevel`, `bridgeheads`, `deck-clearance` were made for Paris's survey (BD TOPO) and are in its recipe; how they do with OSM's `layer` alone is unknown. Try 1 km² with an expressway first.
- **Size**: `ground-measured` and `city` hold the whole map in memory. Overpass is for small maps only. The game's side: runtime/NEW-CITY.md, "Tokyo: wanted".
- **Narrow lanes**: many streets of 4 m have no pavement. `streetWidth: carriageway` is what Québec uses; see whether `walk` can be 0 with houses at the edge.

## Can the game start on it

By reading `runtime/tools/files.py` and `city_list.py`, not tried: every needed file is there except one: `public/landmarks/<city or region>.where.json`, which `landmark-places` makes but which is not put into the game yet. `city_list.py` offers a city by its `city.json`, whose id is also the folder of its map: a test area is started by name, as `cite-mini` is, and `"map": false` stays.
