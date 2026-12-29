# Surfaces: what one can stand on
The ground is a height field; plazas, holes, decks and tunnels are not. `geo/surfaces/` holds them in one list with one question. Today plazas (behind a switch, OFF), roof parks and holes use it; the rest is data and the plan below.

## Who answers "how high is it at x, z" today
| Who asks | Answer comes from | Knows decks and tunnels? |
|---|---|---|
| everything that is drawn (ground, pavement, houses, props) | `City::terrain` -> `Terrain::heightAt` (geo/terrain.hpp:191), hooks set in geo/ground_rules.hpp | no; decks are drawn by city_bridges.hpp and foot_bridges.hpp on the street's own heights |
| the rider on the map's streets | geo/ride/frame.hpp:211-216: the ride edge's heights, else `rideCity`'s terrain (geo/city_data.hpp:225) | yes, by the edge |
| the free rider and his wheels | `CityFreeWorld::ground` (geo/ride/free_world.hpp:191): tubes, then streets, the terrain, roof parks, model levels (model_walks.hpp) | yes, five rules in a row |
| camera | `floorAt`, `hard` in free_world.hpp, asked from geo/ride/free_rider.hpp:108-135 | yes |
| people, cars, trams | their lane's `y` if it has one, else `rideCity.heightAt` (godot/src/ride_port.cpp:597) | only by the lane |
| parked scooters, buskers, beacons, blobs under feet | `rideCity.heightAt` alone (ride_port.cpp:603-718) | no |
| plants | `buildCity.heightAt`, or a deck's own `y` (geo/veg/plants.hpp:333, ride_port.cpp:1284) | planters on decks only |
| lawns | `Terrain::grassHeightAt` (terrain.hpp:205) | no |
| traced shadows, rain, leaves | the drawn meshes as a raster, `TraceGrid::ground(x, z, nearY)` (geo/trace_grid.hpp:610) | the top and one cover |

### Where they disagree
- (ended) There are three terrains (`City` drawn, `rideCity`, `buildCity`: each has its own thread and caches), with ONE set of rules: `GroundRules::setup` (geo/ground_rules.hpp) sets every hook, for all of them. A new hook goes there, nowhere else. tests/terrain_same_test.cpp fails at the first difference (it was up to 1.09 m on paving, 10 m under rivers). What a rule needs of a tile's areas is worked out once by the reader (`TileData::paving`, paving.hpp) and shared, since the two small cities keep no areas.
- A street's height exists three times: the edge's own, the corridor's level (grade.hpp), the bare ground. `free_world.hpp:200-206` chooses between them by distance (DECK_GAP).
- Steps up differ: STEP_STREET, GROUND_STEP (free_world.hpp), STEP_UP (trace_grid.hpp:608), STEP (surfaces.hpp).
- Thickness and headroom are constants in each file: DECK_THICK .5 for the camera, TUNNEL_HIGH 4.2, the drawn tubes in tunnels.hpp and sf_tunnels.hpp.

## The parts
- `geo/surfaces/surface.hpp` the type (polygon with a plane, or ribbon with heights), `file.hpp` the reader (a tile is unpacked when first asked for), `surfaces.hpp` `at(x, z, nearY, ground)`, `solid`, `cutsGround`; `plaza.hpp` the plazas in the ground.
- `python3 port/tools/postbake.py CITY surfaces` (code in tools/postbake/surf/) writes `post/surfaces.bin` and `surfaces-report.json`. Run `city_profile` first: ground written by hand (terrainTweaks) is left alone. Paris takes a minute.
- By hand: `port/data/cities/CITY/places/holes.json`, `decks.json`, `tunnels.json` (fields: surf/lists.py). Bridges and bores come from the bake's flags.
- `tests/surfaces_test.cpp`; `tests/surface_probe.cpp` prints every level at a row of places: start there; `PLAZAS=1 square_humps` counts bumps.

## Plazas: how, and what was found
The bake's paved areas and lots (tiles joined by `of`), heights sampled from the bare ground and lifted by the median height of the kerbs round them; a robust plane, level under .4 % slope; where nine of ten samples are not within .15 m the area is halved along its best line, down to 2 % of it. An area that is not planes to 85 % stays a height field. At run time (`plaza.hpp`) the plane holds inside, runs out over RIM 1.5 m, blends into its neighbour, meets each kerb at the road's height, and gives way where the ground lies more than .9 to 1.5 m off it.
Try it: `TUNE_plaza_PLAZAS=1` before any program.

Areas with 4 m2 or more of bumps (`square_humps`, both cities whole), off -> on:
| | areas | bumps m2 | of these at a street |
|---|---|---|---|
| Paris | 3,118 -> 3,075 of 9,256 | 443,784 -> 440,298 | 175,805 -> 167,609 |
| San Francisco | 813 -> 863 of 2,298 | 37,985 -> 37,555 | 30,801 -> 25,950 |

(Paris was counted before the sea clamp, which cannot reach it.) That is no gain worth a switch turned on. Why:
- Three quarters of the Paris area (9.0 of 12.1 million m2) is in 867 large areas that are not planes. Many of the worst counts looked at are real steps and banks (canal walls at the Bastille, 48.852716,2.220573), which the count also calls bumps.
- What is left at streets is mostly the streets' own level: up to .9 m over the bare ground (Civic Center, Ghirardelli, Concorde .74). The plaza yields to carriageways, so their edge inside a square stays. Cure the level in grade.hpp first: lower a carriageway that crosses a fitted plaza to the plane, and the ride edge's heights with it.
- A plane beside a part left as field makes a new edge.
Rides (`free_rider_test ride <city> 1 1`, hands off, 1 min, .3 km): the same line off and on in both cities, no falls, bumps or walls. One seed; not checked that its way crosses a fitted plaza.
Pictures off / on, eight places (Concorde, Vosges, Republique, a lawn by the Champs-Elysees; Union Square, Civic Center, Ferry Building, Portsmouth Square), small: nearly alike. The bent raised band in the paving before the Ferry Building is there in both, slightly changed; Civic Center's kerbside strip a little cleaner. Nothing clearly better, nothing clearly worse.
Next: (1) count only areas that have a plane, so that relief does not hide the result; (2) streets inside a plaza; (3) large squares such as Concorde by hand, as polygons with a level.
Traps met: ground written by hand is not in the baked posts (terrainTweaks: left alone; dry land over the sea: tiles.py DRY); a half plane cut of a concave ring needs a real clip, or its bridging edges count as border; a neighbour beyond a wall must not take part in the blend; a change of levels must say where it is (`Terrain::changed`), or every smoothed square is worked out again.

## Moving the other kinds over
**Holes** (done, two in Paris: the inverted pyramid of the Louvre, the Canyoneaustrate in Bercy). The height field runs on over a hole at the height of its rim; no pit in terrainTweaks. What is drawn is cut along the ring (`surfaces/hole_cut.hpp`: `drop` for loose pieces, quays and bridges), a wall and a floor are added, the distant ground is cut too. Wheels meet an invisible rail (`CityFreeWorld::rims`). Furniture, fine marks, trees and plants keep out (`offDeck`, `clearFurniture`, `groundRings`). A way for walkers is shut when it goes through a hole's air more than 1 m from its floor (`Holes::bars`, `Crowd::shut`): the map's flat tunnels of the Louvre mall do. Check: `world_snap holes CITY` lists all that is inside a ring, `free_rider_test holes CITY 20` rides at it. Not there: a visible railing at the canyon (its model has none), a way down.
**Decks**. 1 (done): roof parks. 2: `modelWalks` levels as decks, then `modelLevel` goes. 3: the free rider's street rules (deck part) ask `at`; keep the edge's `heights` as the truth while the ribbons are the bake's own. 4: `deck_cap`, `underpass::roofAt`, `wall_ground` ask `over`. 5: people, scooters, props pass their `y` as nearY. Traps: ribbons overlap at joints (take the highest within a step, never the nearest); a deck's end must meet the plaza at the same height; the ramp's last metres are both street and deck; La Defense's slab has not been looked at: probably polygons by hand.
**Tunnels**. 1: the tube rule at the top of `CityFreeWorld::ground` (`e.tube`) asks `at` (kind Tunnel). 2: tunnels.hpp and sf_tunnels.hpp draw from the ribbon with its `clear`, one builder. 3: `bore_cut` asks `cutsGround`, which knows a mouth as the place where the roof would stand out of the ground. 4: the hand list gets the tunnels that the bake has only as cut streets (San Francisco: MacArthur and Geary are in; Paris: none yet, see RUNTIME-LEFT.md, groups 3 and 8). Traps: a street above must not lose its ground (compare with clear, never with the floor); a bus needs 4.5 m; ribbons of the two directions touch.

## Order for the next helper
See "Plazas" for what keeps the switch off; then decks 2 to 5, then tunnels. After each: `world-snap.sh check --quick`, `free_rider_test`, a ride in both cities.
