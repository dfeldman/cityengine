> A study by the runtime's side, 29 December 2026, kept here from `local/helper-notes-2026-12.md, tile-simplify`. For later: see PLAN.md section 11. Corrected since: road signs DO follow the driving side (`road_signs.hpp:276, :293`).

# Tiles: what could be merged, and which places could be baked (study, 29 December 2026; nothing changed)

M = measured today over all tiles of both cities (zip sizes: every 8th tile x 8). R = read in the code. G = guess. Paths from `runtime/` unless they start with `tools/`, `src/`, `bakery/`.
"Bytes" are JSON; "zip" is what a player downloads. All tiles: Paris 388 MB, zip about 92; San Francisco 134 MB, zip about 39 (M).

## A. Merging

### What stands in the tiles more than once (M)
A street, rail or outline is written whole into every tile it passes (`src/city/tiles.ts:229-243`). Surplus = all copies but one, with their nodes.

| | Paris: things / surplus | San Francisco: things / surplus | zip saved if each stood once |
|---|---|---|---|
| streets | 361,040 / 22 % of 128 MB | 93,881 / 32 % of 40.6 MB | 9.8 and 5.1 MB |
| rails | 4,204 / 75 % of 4.1 MB | 268 / 87 % of 0.9 MB | 1.2 and 0.5 MB |
| bridge outlines | 341 / 61 % of 0.37 MB | **77 / 99 % of 5.9 MB** | 0.1 and **2.0 MB (5 % of the city)** |

The 35 and 48 % of the quick look are near the share of ALL copies of a repeated way (40 and 52 % here); what can be saved is the surplus.

Who relies on the copies (R):
- **Street heights**: each tile adds its streets to the grade, also those already seen (`geo/city_data.hpp:277`), with a count for forgetting (`:278`, `forget`). A tile whose neighbour is absent still gets right heights.
- **The drawn street** is filed once (`edgeSeen`, `geo/city_data.hpp:279`). Layers take the 3 x 3 tiles and drop doubles (`geo/layers.hpp:38-44`).
- **Outlines**: built once, by the tile their centre is in (`geo/bridge_structures.hpp:1295-1308`); but every tile must know a structure is there (`src/city/tiles.ts:234`; `onOutline`, `geo/city_state.hpp:403,791`).
- So streets may not simply lose their copies. Outlines may, if the city has one list of them.

### Candidates in order of worth

| # | New object | Replaces | Readers that change | Simpler / saved | Risk |
|---|---|---|---|---|---|
| 1 | **Structure list**, one file a city (below) | outlines in tiles, `bridges.json` match by name, `foot-low.json`, `tunnel-styles.json` match by name, deck and tunnel records of `surfaces.bin`; later the flags | see below | one answer to "what is this bridge"; 2.0 MB zip in SF from outlines alone | small for outlines, high for heights |
| 2 | **Drop fields nobody reads**: `ref`, `cx`, `cy`, `nodeIds` | - | C++: none found (R: no reader in geo, godot/src, engine/src, base). TypeScript: `ref` in `src/map/patch.ts:153` | **zip -7.4 MB Paris (8 %), -2.6 MB SF (7 %)** (M) | small; keep `ref` in the bake's intermediates, landmarks and patches use it |
| 3 | **Areas once**: list by `of`, tiles hold the pieces | nothing now: 21,537 areas in 37,598 pieces, 8,013 in several tiles (Paris) | `geo/grass_mask.hpp:87` (only reader of `of`: the full area) | write `fullArea` as a number on the piece; `of` can then go | small, little gained |
| 4 | **Street line once + tile index** | street copies | grade, forget, `nearOf`, map graph, crowd, traffic | 9.8 / 5.1 MB zip | high: load order and forgetting. Only with the compact tile format (PLAN phase 7) |

### Structure: one object for bridge, deck, tunnel, cut
```
id, kind (bridge | deck | tunnel | bore | cut | lid), name, over (water | street | rail | land)
members:  [{way id, from, to}] streets and rails on or in it, in order      ends: [{x, z, y, joins way id}]
line, half, heights      the ribbon, as in surfaces.bin      clear, thick
outline, lid             from PackedBridge                   style          resolved by the bake, by id and not by name
piers?, mouths[2]?       (tunnel: open or closed)            model?         a landmark draws it
```
Tiles keep only `structure: id` on the way and a short list of ids that touch the tile.

| Today (R) | File | With the object |
|---|---|---|
| deck, ramp, viaduct, lid road, rail deck; twins and rail leaps searched for at load | `geo/city_bridges.hpp` (leaps `:617,1187`) | reads members, ends, outline |
| Seine bridges; axis guessed from outline and near ways; style by name | `geo/bridge_structures.hpp:114,133,566` | reads line and style |
| kind of footbridge guessed from near ways and water | `geo/city_bridges.hpp:1168`, `geo/foot_bridges.hpp:32` | reads style |
| houses capped under a deck; lamps where a street runs under one | `geo/deck_cap.hpp:25`, `geo/city_buildings.hpp:322`; `geo/underpass.hpp:15-26` | asks "deck over this point" |
| tunnels put together from single bore edges, holes in the hill, portals by name | `geo/tunnels.hpp`, `geo/bore_cut.hpp:15`, `geo/tunnel_portals.hpp:365` | one line with two mouths |
| rider: any street 1.5 m off the ground is a deck | `geo/ride/free_world.hpp:61,123,300` | last, and only after ride tests |
| `bridge_masks` | `geo/bridge_masks.hpp` | stays: five carved heads of the Pont Neuf, reported by the bridge's builder |

What the numbers say (M):
- `surfaces.bin` has a ribbon for **every** bridge edge (3,478 Paris, 853 SF): half the object exists. The game does not use it: only plazas are read from the file (`geo/ground_rules.hpp:61`). `SURFACES.md:50` already plans the change of readers.
- It has only 82 of 4,067 tunnel edges in Paris, 23 of 110 in SF. Most of the others are footways and stairs (metro halls), not to be drawn; the object must say so.
- The outline cannot be the key: 1,359 of 3,478 bridge edges lie in an outline in Paris, 138 of 853 in SF. Key = joined ways, outline optional. Joining bridge and ramp edges end to end gives 1,269 groups in Paris and 275 in SF, the largest of 336 edges: long viaducts and quay ramps need cutting by hand rules.
- Two outlines in SF have the same id and different rings; the list must give them ids of their own.

### Not worth it
- **Streets joined end to end**: 2 to 3 % fewer (coordinator's count), and the ride graph, junctions and `edgeSeen` hang on the ids.
- **Buildings with `partOf`**: 916 in Paris (4,128 parts), 313 in SF; 0.7 and 0.2 MB. Every one is a parent without a ring, so nothing is described twice (M). `claims` in the plan (§6) settles who owns what.
- **Rails with streets**: tram track inside a street is 50.6 of 73.1 km in SF (cable car too), 6.8 of 109.8 km in Paris (M, midpoints). Different users, own heights. Worth one field: the street a rail lies in, which the bake knows.
- **Furniture**: one point each, already small. Bus stop + shelter + pole are one kind already (`geo/tile.hpp`, `busstop.shelter`).

## B. Placed things

"Engine-free" = the rule compiles without Godot; a test already runs it, so a bake step can too. Precedent: `bakery/steps/ad-plan` compiles `ad_plan_city.cpp` against `runtime/geo` and builds every tile (`buildTileFull`).
All rules below are seeded by place, not by chance of the moment, unless marked **order**.

| Thing | Place today | Rule needs | Engine-free | Bake? What |
|---|---|---|---|---|
| Carousels | data: 41 rows with the Paris builder in `public/landmarks/paris/carousels.json` | - | - | already fixed. Becomes a bake step's output (`tools/paris-carousels.ts`) |
| Statues, flags, named boats, letter signs | data | ground; letter signs search the wall drawn (`geo/letter_signs.hpp:1-4`) | yes | data already; letters stay |
| Zoo animals | paddock and herd are data (53 + 15 herds); each start by `draw` | keep-outs | yes (`zoo_test`) | paddocks baked; the walk stays |
| **Kiosks** | map or list, then slid (`geo/kiosk_spots.hpp:25`) | carriageway, house rings, trees, furniture, junctions | yes (`kiosk_count`) | **yes, first**: x, z, yaw. **Order**: two kiosks compete in a global list (`:20-23`), so the first tile loaded wins |
| **Entertainers** | 15 + 13 hot spots, plus a rule for squares (`geo/street_entertainers.hpp:316`) | roads, areas, houses; then rays against the tile's drawn parts (`godot/src/entertainers_port.cpp:101-112`) | placing yes; rays need the part list | **yes**: x, z, yaw, act. Weights are a profile field |
| **Buskers** (a second system) | rule along pavements (`geo/people.hpp:157`) | streets, weights; rays (`godot/src/people_port.cpp:55-61`) | as above | **yes**, in the same list as entertainers |
| Café terraces | rule before each food shop, 3 x 3 tiles (`geo/terraces.hpp:124`) | house rings, streets | yes (`terraces_test`) | yes: front line, depth, rows. Tables, chairs, guests stay |
| Square benches | data: 1,789 by hand, 393 squares by rule (`geo/square_benches.hpp:99`) | paved area, clearance | yes | yes: x, z, yaw, kind |
| Street mosaics | data 58 rows, plus a share of squares | areas, house rings | yes | yes, few |
| Gullies, wire cabinets | rule (`geo/street_small.hpp:10`) | pavement, trees, furniture | yes | cabinets yes; gullies no (many, cheap) |
| Road signs | rule by street (`geo/road_signs.hpp:166`) | graph, signals, region's catalogue; does NOT ask the driving side (R) | yes | yes, once signals are baked; face stays by region |
| Pots, stoops, sills | rule (`geo/pot_places.hpp:46-81`) | **doors, garages, shop bays**: houses must be built | yes (`pots_test`) | later: doors come out of the C++ house builder |
| Kerb things, road works, vans | rule (`geo/kerb_life.hpp:43`, `geo/works.hpp:18`) | as pots, plus parking bays and all furniture | yes (`kerb_test`, `works_test`) | later, after pots. Works also change traffic |
| Parking bays | rule (`geo/city_roads.hpp:173`) | streets, lots, driving side | yes | yes: traffic, works and vans all ask it |
| Night lights | hash of the place (`geo/night_lights.hpp:51`) | grown trees, terraces, drawn ground | yes | only which trees and streets; bulbs stay |
| Land birds, small mammals | seeded by cell (`geo/birds.hpp:893`, `geo/critters.hpp:1080`) | streets, trees, areas, roofs | yes | **no gain**: they move and flee; same cell, same flock already |
| Waterfowl | seeded by 48 m cell, probed (`geo/waterfowl.hpp:171`) | water level, land | yes | perhaps the list of good cells |
| Dogs, walkers, traffic, aircraft | simulation round the rider | - | - | no |
| Ivy, balcony boxes, leaves, litter | by house or tree | drawn walls, month | ivy yes | no: looks, tied to the model |

**Bake**: kind, x, z, yaw, a seed, and which rule version made it. **Not**: height (it follows the ground; storing it is how kiosks end up floating after a terrain fix), model, colour, season, hour, or the quality level. Bake for the highest level; the game leaves some out (LOW has `buskers`, `birds`, `critters` = 0, `tune/phone/low.conf:45,46,55`).
**Stays at run time**: height, choice of model by region, density by quality, anything that moves, and the last look "is something drawn here" until the bake can build the same tile (landmark models included).
**Driving side**: baked bays (`geo/city_roads.hpp:237`) and signs belong to one side; it must be in the step's key. `geo/road_signs.hpp` has no reading of it today: look before Tokyo.

### Would it save time while tiles load?
- Kerb things: 3 to 14 ms a tile on ml1 (`local/helper-notes-2026-12.md, kerb:16`). Night lights: at most 50 ms, 64 to 75 on the worst Paris tile, partly rastering (`lights.md:11,32`).
- A whole Paris tile takes 0.9 to 1.7 s (`facades.md:34`, `facades-now.md:110`; houses and their meshes). Placing is a few per cent (G, from the two lines above; different machines).
- Kiosks, terraces, entertainers, benches, signs, pots: **not measured**. The rays for entertainers and buskers need all of the tile's triangles, so are the first to time.
- All of it runs on the tile thread, not in the frame. **The reason to bake is one fixed answer that can be tested and corrected by hand, not speed.**

## C. Order
1. Now, for both teams: leave out `ref`, `cx`, `cy`, `nodeIds` from the shipped tile (after a check of the old web game). Largest saving, no design.
2. Outlines out of the tiles into one list a city (`structures`), style found by the bake. The game reads list or tile.
3. Kiosks, entertainers, buskers, square benches, cabinets as one product `placed`, made by the game's own C++ like `ad-plan`; a hand file of fixes on top.
4. Parking bays and signals, then road signs.
5. `structures` takes ribbons, members and mouths; readers move one by one: `underpass`, `deck_cap`, `foot_bridges`, `tunnels`, `city_bridges`, last the rider. Belongs with PLAN phase 5.
6. Terraces, pots, kerb things, once a bake step may build houses.
7. Streets once: only with the compact tile format.

**Room the bake plan should leave now**: a product `structures` (records) fed by `levels`, with `surfaces` made from it; a product `placed` (kind, x, z, yaw, seed, rule version) after `furniture`, `trees` and `buildings/plan`, in tiles of the same grid; C++ steps that may read the finished tiles and write a file beside them, never back into them; stable way ids from one bake to the next, or `foot-low` and `structures` go stale; driving side and region in the keys of placing steps.

## Two heights for one deck (counted by the runtime session, 29 December 2026)
The bake says the height of a deck twice: in the street's own heights and in the deck ribbon of `post/surfaces.bin`. They differ by more than 5 cm at 1,335 of 19,004 places in Paris and at 136 of 8,235 in San Francisco (some may only be decks that cross). The game keeps the street's own height where both exist.
- Worst, in metres from the city's origin (x, z): Paris, Avenue Ibsen (5978, 744) 6.0 m; (-6608, 2980) 4.6 m; (-3670, 2133) 3.9 m. San Francisco, 20th Street (1676, -3647) 2.5 m.
- The whole list: `runtime/tests/decks_ask_test.cpp`, run with `compare CITY` (once its branch is merged).
- Wanted: a test step for each city, in which this number may fall but not rise; and, in the redesign, one place that says how high a deck is.

## Faults in today's baked heights that a rider sees

Reported by the runtime session, 29 December 2026 (also in todo/RUNTIME-LEFT.md, group 8); not checked here. The new bake repeats them on purpose, since it has to equal the old one first.

1. San Francisco 37.80357,-122.47080: Presidio Parkway (-34.5 m) and the ramp under it (-44 m) share a corner and neither has a bridge flag, so a wall of ground stands across the road.
2. San Francisco 37.80207,-122.41899: two drives and Lombard Street overlap at heights 0.9 to 2.3 m apart; true road widths would likely end it.
3. Marin 37.87508,-122.53379: a sudden step in a street's heights.
4. MacArthur tunnel: the ground is flat at the tunnel's floor for 20 m on both sides; the hill above is missing.
5. Geary tunnel: the floor is at -1.2 m in the middle and -7 m at the ends.

Test steps proposed with them, for a baked city:
- a tunnel's floor lies at least its clear height under the ground above;
- two streets that cross without a common junction are more than 4 m apart in height, or one of them is a structure;
- no piece of a street is steeper than 40 % (today 144 pieces in San Francisco, 149 in Paris: start from these counts as the limit, then lower it).

## Map data that the bake reads wrongly, and that would show most in Tokyo

Reported by the runtime session, 29 December 2026; not checked here. Its notes with counts: local/helper-notes-2026-12.md, tokyo-audit (not in Git). To do as a step of its own after Paris and San Francisco are in use, since both cities change, and before Tokyo is baked.

1. **`level` is ignored.** Only `tunnel` and `layer` are read (bakery/lib/bake/street-tags.ts:77-102). Round the Forum des Halles 121 footways and stairs that lie wholly under the ground pass as ways on the surface, and 87 shops and eateries under the ground are in pois.bin (runtime/tools/poi-bake.py:216-245; also named-places.ts:28-48, and benches, bins and toilets in furniture.ts). Cure: one shared test "not at street level" (highest level below 0, `location=underground`, or indoor without a level 0) that all of them use.
2. **Shops on upper floors** are not told from those on the ground floor, so a bar upstairs can take the front of the shop below it. Cure: ground floor first, upper floors left out; keep the level in the record if that costs nothing.
3. **Widths of streets without a tag.** Japan would get the default: a residential street of 7 m, of it 3.4 m road and two pavements of 1.8 m with trees and lamps. A usual street in Tokyo is 4 m from wall to wall without a pavement. The widths by class belong in the region's data (runtime/data/regions/japan.json), and no tree or pole is placed where there is no pavement.

Test steps proposed with them: no way on the surface whose level is wholly below 0; no shop front from a node with a level other than 0.

## A deck and the streets that join it get their heights in different places

Reported by the runtime session, 30 December 2026, from code and numbers (no test bake). `bakery/lib/bake/bridges.ts` lifts the ends of a bridge 5.5 m for each layer and ramps the joining streets up over 60 m. The pass `listed-walkways` then lowers only the deck to `fixes/walkways.json`; streets and terrain stay up. In the test city acidcity1 that leaves steps of 5.4 m and 16.4 m. A city with stacked roads and footbridges, as Tokyo, would have it everywhere.

- **Rule for the new design:** a deck and the ends of the ways that join it get their height in one place; whoever changes the one changes the other.
- **Test step proposed:** at a node that two edges share, their heights differ by no more than 5 cm. First count how many nodes of Paris and San Francisco break it today, and start from that.
- **Small test case:** acidcity1, (1011, 113) in game metres, a cycleway with `bridge=yes layer=1`.

## More from the test city: canals, bicycle underpasses, roundabouts

Reported by the runtime session, 30 December 2026 (bake acidcity1-38; places in game metres; details in runtime/data/cities/acidcity1/CHECKLIST.md, "Round 7"). None is in the bakes of Paris and San Francisco that go into use now.

1. **A bridge too short for its rise** at 6 % that is no motorway (bridges.ts:45) stays level and lifts the streets at its ends: 18 % steep at (1330,-411) and (1420,-880). Same family as the deck and its streets above.
2. **Water of a narrow canal between walls** lies about 3 m too high, and its bridges hump 2.3 m over it: (1260,-411), (1260,-620), (1470,-310); grass inside the walls at (1260,-560). Tokyo is full of such canals.
3. **Short bicycle underpasses vanish:** dead ends at (1310,-606) and (1310,-634), a crossing on one level at (1200,-250). A connection that the map has must not get lost; that is a test step too.
4. **`junction=roundabout` without `oneway=yes`** is taken as two-way (bakery/lib/bake/street-tags.ts:83 decides it; the same rule stands in line 65 for bus lanes and in src/city/pavement.ts:51 for cycle lanes: make it one function), at (-60,-550). In OpenStreetMap a roundabout implies one way. Small, and it matters in every city: count Paris and San Francisco first, then do it before the others. It changes `city`, so both big cities are baked whole again.

## Paris, after the switch to the new bakes (30 December 2026, reported by the runtime session, not looked into)

- Way 197465 at (-2262, 416): a new bridge whose ride edge ends 44 cm off the deck. Way 190189 at (-4548, 804): 14 cm off.
- 28 more nodes than before where edges part by over 5 cm in height (1,305 now); probably the new paths into the Bois. The worst ten are old ones, up to 22.8 m at (-6769, 2945).
