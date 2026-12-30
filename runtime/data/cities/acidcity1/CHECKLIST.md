# AcidCity1: what is in it, and what became of it

**State, 30 December 2026 (rounds 1 to 10 done; rounds 3 to 10 below).** The bake completes (22 checks) and the game starts with it. Next: the groups at the end.

    python3 tools/acid/make.py                                                                  # the description, and all files made from it; unpins the old downloads
    python3 bakery/tools/downloads.py fetch acidcity1 --local --cache cache/acidcity1    # pins; no network
    python3 bakery/bake acidcity1
    python3 tools/acid/shoot.py OUT.jpg "x=-140 z=60 bearing=180 dist=60 up=20 aim=2" ...      # game pictures, 85 s for nine
    python3 bakery/tools/look.py acidcity1 PLAN.png 700                                         # the plan
    python3 tools/acid/bridges-check.py [BAKE]                                                  # the five Seine bridges, measured
    python3 tools/acid/bake-log.py acidcity1                                                    # the same bake, with what the steps say (the runner throws it away)

Traps
- **Two frames in make.py.** The river was 30 m wide and is 90: what is written there between y -135 and -105 is stretched, all south of it lies 60 m further south (`R`, `BACK`, `true`). `shoot.py`, the check and the bake use true places, so **pictures south of the river need y - 60** against older notes, and so do the places named in this file.
- `make.py | tail` hides a failure: look for "checks passed" in the bake's last lines, else you measure the bake before.
- **The city stays at one place** (lat 45, lon -16.5; `LAT, LON` in make.py) and make.py can run as often as you like. A pinned download may not change, so make.py first calls `tools/acid/unpin.py`: it takes the paths under `acidcity1/` out of the shared sources `osm` and `terrain-tiles` (every other path is compared and keeps its hash) and drops the old snapshots of `osm-area-acidcity1`. So **after make.py always run the fetch, then the bake**; between them the sources have nothing of this city. `unpin.py` alone is a dry run, `--write` does it. Both source files are shared: never restore them from git, and do not run make.py or the fetch while another session pins. Do not write lat/lon by hand: `city.json`, the map file, `profile/streets.json` and `places/` are rewritten by the script.
- `data/zones/acidcity1.json` may change: this map alone reads it now (`hand:data/zones/{place}.json`). `make.py` writes its `plant-...` zones (greenery.py, `ZONES`: `zones()`) and keeps the others, `acid-all` first. Older notes below that say it must not change are out of date.
- `bake use acidcity1` refuses: `public/cities` is a link into the main checkout. `shoot.py` reads the bake through a root of links instead (`cityride --repo=cache/acidcity1-shots`), which also serves for riding by hand.
- Landmarks are real outlines under their real OpenStreetMap numbers (`tools/acid/landmarks.json`), so San Francisco's list finds them. Paris's models need another list (see groups).
- Shops face the street only: rows on the north side of a street are seen with `bearing=180`, those on the south side with `bearing=0`; the other side is a back wall.
- **One set of signals, signs and furniture for a city** (see gaps). The city mixes San Francisco and Paris item by item; `shoot.py --look=paris|sf|plain` (`tools/acid/looks.json`) lays a whole set over the same bake; `shoot.py --ride=1 --look=paris` prints the command to ride with it. The next picture run overwrites that folder.
- `hand-looks.json` gives any building any of the 35 styles; `LOOKS` in make.py fills it. A relation's building number is 2 n + 1. A `skyline` name must not equal one in San Francisco's landmark list.

Status: **seen** = in a small picture of the game; **baked** = a count in the bake's log or files; **data** = written, result not checked; **no** = not there.

| Feature | How it is expressed | Status |
|---|---|---|
| Freeways, 2 levels, ramps | `motorway` `bridge` `layer` 1 and 2, `motorway_link` | seen from afar; joints and ramps not checked |
| Street under a freeway | Overpass Street under layer 1 | seen |
| Underpass under a lid | `tunnel` layer -1, pass `lids-over-underpasses` | baked: 64 m, 4.6 m deep |
| Road tunnel, rideable | Acid Tunnel, 313 m | seen: mouth |
| Car-only tunnel, train tunnel | `motorway` / `rail` with `tunnel` | data |
| Steep hill, 88 m, about 38 % | terrain | seen |
| Stairs, ramp for bicycles | `highway=steps`, `ramp:bicycle` | seen from afar |
| Cable car, funicular, trams, trains | `tram` `electrified=no`; `funicular`; `tram`; `rail` | baked: 13 rails; vehicles not seen |
| Metro, 3 stations | `subway_entrance`, `stations.json` | data |
| Ferry, island | `stations.json`, `boat-routes.json`, second coastline | round 4: the island is Alcatraz; its paths only by the causeway (bug 2); ferry ride not tried |
| Footbridges: street, river, freeway, through a house | `footway` `bridge` | data |
| Rideable raised deck, through a house | `cycleway` layer 1, `man_made=bridge` | data |
| Sea, beach | `natural=coastline`, `beach` | round 4: seen, with people |
| Cliffs with waves | terrain, `cliffs.json`, zone `water: waves` | seen |
| River at sea level, quay walls, bridges | `water=river`, `retaining_wall`; five Seine bridges, see below | seen, measured |
| Lake at 25 m | `water=lake` | seen |
| Stream | four flat pools, steps of 4.5 to 5 m, no weir | seen: they look like separate puddles in the lawn; no fall and no brook between them. **Sloping water is unsupported by the format** (`runtime/geo/water_levels.hpp`: one level for a polygon) |
| Retaining walls on the hill | `barrier=retaining_wall` | baked |
| Piers with buildings | `man_made=pier`, `building` | round 4: seen |
| Fixed boats, houseboats | `building=boat/ship/houseboat`, `hand-boats.json` | round 4: seen; `hand-boats.json` has no effect here |
| Ships, submarine | `moored-ships.json` | round 4: seen |
| Moving boats | `boat-routes.json` | round 4: 21 kinds; few seen |
| Sea lions | landmark model `seaLionFloats` | round 4: seen |
| Park, fine terrain (metre-high mounds) | terrain x 330..480, y -270..-160 | data |
| Trail without bicycles | Newt Trail, `bicycle=no` | data |
| Flower beds of 8 kinds, hedges | `landuse=flowerbed`, `hedge`, `flower-gardens.json` (4 kinds), pass `gardens` | baked: 9 beds, 9 hedges; "every kind of parterre" needs `fixes/gardens/plans.json` |
| Zoo, all 13 species the lists use | `zoo-herds.json` | paddocks seen |
| Carousel, wheel, balloon | landmark 109141788; `ferris-wheels.json`; `balloons.json` | wheel and balloon seen |
| Holes: plaza, asphalt, lawn | `holes.json` | seen, all three, with a newer build (bug 3) |
| Plazas, statues, fountain | `pedestrian` area, `place=square`, `memorial`, `artwork` | plazas seen; statues data |
| Buildings of every kind, roofs | 176 lots, 47 values of `building`; all 35 styles by `hand-looks.json` | seen, about half; not each style checked |
| Very tall | the Heights, x -210..60, y 210..475: Khalifa 830 m (tapered), Twist 550, Twin Towers 452 with a bridge, Empire 443 (stepped masonry), 432 Acid Avenue 426 (flats), Test Tube 420 (round), slab 268, Acid Tower 320 | seen as a cluster; the bridge between the twins not made out |
| Very long | Long House 330 m, Cable Works 235 m, Alkali Crescent | Long House, Crescent seen |
| Courtyards to ride through | relation with an `inner` ring, `tunnel=building_passage` in both wings: Cour des Bases (0,157), Mission Court (168,-66); open U: Hof Lithium (4,-410) | seen: arches, courts, U; the ride itself not tried |
| House with a road through | Gate House over Spire Avenue (-40,223); `tunnel=building_passage` | seen |
| Observation (O), 6 places | `viewpoints.json` | data |
| Landmarks: the first 15, and 345 and 555 California, One Rincon, 181 Fremont, Millennium, Shell, Hobart, Castro Theatre, Peace Pagoda, Tea Garden pagoda, Chinese Pavilion, Alcatraz lighthouse and water tower | see traps | seen: both California towers, Grace, Conservatory, Sentinel, lighthouse, water tower; the rest not each checked |
| Skyline objects | 10 far models in the map file's `skyline`; `far-towns.json` | baked: the log counts 10 and 5 stand-ins; not seen |
| Shops, 45 trades; above the ground floor | nodes with `shop`, `level=1` | seen: windows, rooms behind them, awnings, names; upper shops are not supported (`runtime/NEW-CITY.md`) |
| Restaurants with terraces, boards | `amenity`, `outdoor_seating` | a board at a cafe seen; tables on the pavement not seen |
| Two scripts | names in 10 scripts, `shopDistricts` | **no**: such a shop has an empty board (gap A) |
| Left-hand traffic | `profile.traffic.side`, one-ways laid for it | data |
| Street furniture of San Francisco and Paris | nodes along four streets and in the plazas; `furniture`, `furnitureSet`, `fixes/street-furniture.json` | baked; seen: Paris kiosk, news boxes, hydrant, blue postbox, stands, rails, billboard, bins; not each kind checked (gap B) |
| Traffic lights | `signals`: arms on wide streets, posts on narrow ones, walk lights | seen: arms and posts of San Francisco; Paris's posts with `--look=paris`; `--look=plain` data (gap C) |
| Lampposts | `street-lamps.json` (`dragon`, `crowned mast`, `boulevard mast`), the profile's posts and wall lamps | seen: dragon, globes; the others data |
| Tree forms, all 25, three of each, and the 28 species | `known-trees.json`, x 516..690, y -166..-236 | seen as a grove of different trees; not each form checked |
| Buskers (all 6 acts), birds, cats, waterfowl | `entertainers.json`, `wildlife.json` | the game's log counts 34 birds, 2 critters; buskers data |
| Aeroplanes, heliport, sea plane | `sky.json` | the log counts 13 aircraft |
| Posters, graffiti, litter, all vehicles | come with the region | data |
| "Building looks" | | deferred by the owner |

## The Seine reach
High quays 6.6 m and low quays 1.4 m over the water (y -90/-210 and -108..-120/-189), five bridges from west to east, tagged as in the Paris extract (Invalides, Alma, Bir-Hakeim, Carrousel): bridges `layer=1` with a `man_made=bridge` outline, walk by the water `pedestrian` `layer=-1` without `tunnel`, `service` low quay without `layer`, road `tunnel` `layer=-1` behind the abutment, `retaining_wall`, `steps`. North ends stand 1 m behind the quay wall, south ends 7 m. The fifth has the build of Pont Alexandre III, by name (`places/bridges.json`): seen, with its pylons.

Metres against the high quay; "room" is from the deck down to road / north walk / south quay (3 wanted, 5.2 in the data). Three bakes of the same data: **now** = the recipe; **+bridgeheads** = that one pass more; **Paris** = `tools/acid/recipe-paris-passes.json` (copy it over the recipe to try).

| Bridge | asks for | now: north end, road's lowest, room | +bridgeheads | Paris |
|---|---|---|---|---|
| Pont du Pur | high quay only | -0.2, **-1.3**, - | 0, 0, - | 0, 0, - |
| Pont des Berges | + low quays | **-1.7**, **-1.7**, **0.9 / -0.3** / 3.7 | 0, 0, **2.5 / 0.7** / 3.9; pit of 7 m | 0, 0, **2.2 / 0.2 / 0.1** |
| Pont du Tunnel | + road tunnel (and tram) | **-1.6**, **-1.6**, 4.6 / 4.4 / 3.7 | 0, 0, 4.6 / 5.5 / 3.9 | 0, 0, 4.6 / 3.0 / **0.1** |
| Pont de la Passerelle | + footbridge over it | +0.2, **-2.2** (stands at **-3.3**), **2.8** / 4.3 / 3.7; footbridge **1.3** over the deck | +0.3, -0.6 (stands at **-1.3**), 4.6 / 5.5 / 3.9; footbridge **-0.3** | +0.3, -0.6, 4.6 / 3.0 / **0.1**; footbridge **0.0** |
| Pont Royal Acide | all but that, own model | **-1.8**, **-1.8**, **0.2** / 4.4 / 3.7 | 0, 0, **0.9** / 5.5 / 3.9; pit of 7 m | 0, 0, **0.0** / 3.0 / **0.1** |

What breaks what
- **All south ends meet their land (within 0.1 m); the north ends of 2, 3 and 5 do not.** The one with the high quay alone does, 1 m behind the wall too. So it is the low quay that breaks a deck that ends near the wall: the end takes the wall's slope on the 4 m ground. (The north side also has the road ramps; reach and road were not tried apart.)
- **The rider never fell to the tunnel's level (-4.6)**, by the game's own rule for where a bicycle stands, applied to the baked files; not ridden live. Worst: -3.3 at the Passerelle for 1 to 2 m, where the trench's edge is 1.4 m under the road.
- Bridge 4 starts 1.9 m low: the ramp of the underpass at Lid Street and the quay tunnel's trench share its 100 m.
- Tunnel under bridges 3 and 4 (143 m): taken for a lid tunnel, trench with a slab over it, and that works. Under bridge 5 (28 m): an open cut across the bridge's end (bug 14).
- With Paris's passes the gaps go and **the low quays go too**: raised to the high quay, the south one along its whole length (pictures: the setts end at the bridge's wall). By trying the passes one at a time: `bridgeheads` closes the gaps, `quay-detail` buries the quays, `lower-quays` makes bridge 5 worse (-3.6), `bridge-ends` changes nothing. The bridges stand 80 m apart, in Paris 200 and more, so the length of it is exaggerated.
- The south low quay is not in the bicycle's graph (only on foot), though `bicycle=yes`. Cause not looked for.

Paris passes that cannot run here: `river-band` (needs `riverLevel`), and so `multilevel`, the pass that decides the levels in Paris (also IGN lidar and BD TOPO quay walls); `foot-decks-from-survey`, `raised-slabs`, `records-from-survey` (BD TOPO, APUR), the `lidar` ground. `bridge-ends` runs and does nothing (bug 13). `listed-walkways` is a list for La Défense, not tried.

Pictures (not in git): `cache/acidcity1-bridges.jpg`; `cache/acidcity1-bridgeheads.jpg`, left now, right Paris.

## Round 3: Ferment Gardens
A flat park east of Catalyst Park, x 505..985, y -512..-152 (true y 60 lower); the map's box now goes to x 1060. Pictures: `GAME=<newer cityride> python3 tools/acid/shoot.py ... --settle=25`; with less, the later views show ground that is not loaded yet. Used: the build in the worktree port-b (read only).

| What | Where (x, y as written) | Status |
|---|---|---|
| Six parterres, one for each way of the gardens pass (gravel, lawn, rimmed beds, hedges, topiary of 4 shapes, pleached, rows, outline hedge, path walls) | 714..866, -254..-174 | 1 to 3 seen; 4 to 6 and each topiary shape not checked |
| 24 flower beds, 8 flowers | 516..692, -286 / -320 | seen; beds of rose, lavender, box and the like show only a rim or one planting |
| Dahlia Dell, rose garden | (445,-230), (375,-232) | seen at their first place, not again after the move |
| 15 fountain models, 17 general fountains | 722..944, -285 / -321; 890.., -275.. | log: `fountains=17`; many seen |
| MLK waterfall; Huntington Falls | (932,-205); (245,-335) | MLK seen, water falling, its pool is a deck over the lawn; rock banks seen at Huntington, falling water not made out |
| Statues, 112 with basins | 512..970, -446.. | log: `112 entries, 112 with their own place`; seen |
| Courts: tennis, clay, basketball, volleyball, beach, padel, pickleball, handball, four square, soccer, rugby, American football, baseball, boules, table tennis, skate | 512..975, -345..-430 | baked: 15 courts and pitches, and boules 2, table tennis 3, skate 1, baseball 1; seen: several and the baseball field; not each sport checked |
| Playgrounds, 3 | 511..590, -424 | seen, with equipment |
| Walls and fences, 12 tags | 716..870, -505..-485 | hedge and thin rails seen; the others not made out |
| Rocks, wood, scrub | (530,-495), 885.., 934.. | baked; no trees seen in Fox Wood, rocks not made out |
| Birds, a colony of each of 41 kinds | whole park | log: up to `birds_shown=60`, `species=9` at one place; which kinds not checked |
| Waterfowl | lake and four pools | data |
| Critters | whole park, 7 places with cats | log: `critters_shown=8 coats=6`. **0 in the owner's run is no fault**: they are drawn within 75 m and live by paths in parks (`runtime/geo/critters.hpp:959`), and the ride began downtown. Only San Francisco's animals: Paris's squirrel and rabbit need the other `wildlife` set |
| Peacocks | paddock; free at 890..975, -250..-165 and 520..700, -335..-265 | the log shows the model loading (`zoopeacock`); not seen in a picture. There is no other system for them than the zoo's herds |
| Zoo, 13 species | as before, and free doe, rabbits, geese | logs name peacock, elephant, flamingo, bear, bison; the picture shows animals too small to tell |
| Sea lions | (-372,60) | taken away in round 4: they are at Pier 39 now |
| Carousel | (300,-190) | seen |

Pit Place's asphalt is baked and not drawn: grass lies there, the pit in it is open. Cause not looked for.

## Round 4: water and shore
Real groups of San Francisco Bay, cut from OSM into `tools/acid/shore.json` with their real way ids (models are found by id) and set down at `AT` in make.py. Places are **true** ones (x, y), as shoot.py takes them. "Seen" = in a picture of the port-b build.

    python3 tools/acid/make.py --lists       # only the lists (ships, routes, stations, beaches, models), then bake: the city does not move, nothing new to pin
    python3 tools/acid/shoot.py ... --surf=1 # Neutral Beach with a zone `water: beach`: surf and a sloped face; in the picture folder only
    python3 tools/acid/shoot.py ... --wait=900  # limit in seconds, for a loaded machine

| What | Where | Status |
|---|---|---|
| Pier 39: galleries, gate, stage, shops' signs, marina with 170 berths | (-600,330) | seen; signs, kiosks and stage not one by one |
| Sea lions on their floats, rail and sign | (-719,386) | seen |
| Hyde Street Pier with balclutha, ca-thayer, eureka, hercules, alma | (-560,10) | seen; which hull is which not checked |
| Submarine (pampanito) | (-440,20) | seen; it lies close against the marina's pontoons, may cut one |
| Jeremiah O'Brien | (-826,300) | seen |
| The Long Wharf, Prison Causeway, Pier 35 with its shed, Municipal Pier | y 141, x -858..-405; (-841,-60)..(-780,141); (-1236,487); (-589,500) | wharf ridden, causeway and Municipal Pier seen; Pier 35 not looked at |
| Four piers with sheds, Pier Barrel House | x -405..-329, y 130, 70, 10, -60; (-300,25) | baked |
| Alcatraz: prison, lighthouse, water tower, houses, cliffs with surf | (-1010,-60) | seen |
| Houseboats: 252 homes on Sausalito's docks, Taj Mahal | (-650,-650); (-583,-522) | seen |
| Acid Marina, mooring field | (-560,-230); (-745,-330) | seen: only some of the slips have boats; mooring field baked |
| Sea stacks (3) | (-420,-330), (-455,-372), (-510,-300) | seen |
| Neutral Beach: bathers, volleyball, showers, kiosk, bar | x -350..-230, y -600..-225 | people in the log (33 + 43, chairs, balls), seen as small figures; the buildings on it baked |
| Catalyst Cove: beach, road, 28 houses | x -360..-270, y 530..700 | seen; people in the log (15 + 32) |
| Sutro Baths | (-345,760) | seen |
| 10 boat routes with all 21 kinds (ferry, sail, paddlers, swimmers, model yachts on the lake, ships in 3 lanes at x -1500, -1750, -2200) | `boat-routes.json` | a ferry seen; the rest baked |
| Ferry line Acid Wharf to Litmus Island | (-325,-20) to (-822,-70) | baked, ride not tried |
| Gulls, cormorants, egrets; sea plane | x -720 (plane) | baked |

No crash in any run. No leak seen: 9.4 minutes hands-off from the Long Wharf into the town, memory 1775 MB at 45 s, 2084 at 135 s, then between 2055 and 2172 to the end (2108). One ride, one build (port-b), 480x300.

What data cannot say, or comes out wrong
- `hand-boats.json` is read only where the region's boats are moored as on the Seine (`runtime/godot/src/boats_port.cpp:85`). Boats come from one set for a city, so there are no barges here.
- A sloped beach with surf comes only by a zone, and the zones file must not change (see traps): hence `--surf=1`. The calm sort (`calm-beaches.json`) needs no zone.
- Pier 39's polygon got `surface=wood` by hand, so that the bake takes it for ground (`area-tags.ts:50`); what it changed was not measured.
- Pier 39's walks (-600,330) are drawn as green cycle paths on the deck. Cause not looked for.
- Breakwaters have grass on top, for example (-750,430).
- Bands like contour lines on shallow water at (-680,385), seen before the last bake, not looked at again.
- `ferryIslands` cannot be set by a city (bug 2): the causeway joins the island to the roads instead; whether all of the island's paths are in the graph was not checked.

## Round 5: cemeteries and a golf course
South of all, true places: cemeteries x -190..490, y -920..-584; golf x 512..982, y -922..-588. Roads: Mourning Lane (497, -552..-924), Requiem Road (y -780). Bake `acidcity1-24`, 22 checks passed. Pictures (not in git): `cache/s5/a.jpg`, `e.jpg` (cemeteries), `d.jpg` (golf). All needed `--settle=25`.

**The log's "3 cemeteries in the manifest (range 0 m)"** were San Francisco's (Fernwood, Mission Dolores, Presidio pets): without `public/landmarks/acidcity1-cemeteries.json` the game takes the region's list, and none of them lies here. Range 0 means **no limit** (`runtime/godot/src/quality.h:127`), so stones are always drawn. Through `shoot.py` the line now says 8; a plain run of the bake still says 3 (gap D).

| What | Where | Status |
|---|---|---|
| All 7 styles of `runtime/geo/cemeteries.hpp`: Paris old garden (13150 parts, on a hill of 15 m), Paris avenues, Paris granite rows | (394,-680), (251,-690), (162,-690) | seen |
| US military, white tablets as in the Presidio (5636 parts), and white crosses | (395,-855), (251,-855) | seen, with the flag |
| Old American, pets, a churchyard with its church in a hole of the outline | (162,-855), (89,-815), (86,-886) | seen |
| Cemetery made as a landmark model (Puteaux) | (-80,-755) | seen |
| Crematorium, tomb of Thiers, San Francisco's Columbarium | (334,-722), (440,-632), (180,-815) | seen |
| Eleven tombs and monuments of Paris (Heloise and Abelard, Baudelaire, Monge, Mur des Federes ...) | along Avenue Principale, x 384..404, y -636..-730; (258,-700); (350,-762) | most seen; which is which not checked for each |
| Statues on graves: Genie, Offenbach, Bartholdi; bust and figures on three of the tombs | (258,-651), (245,-676), (257,-676) | the first three seen; the rest data |
| `keepOff` (no graves round the models), cats in two cemeteries | `places/cemeteries.json`, `wildlife.json` | keepOff seen; cats data |
| Golf: 5 holes with fairways, tees, greens, 13 bunkers (dug), water hazard, cart paths, woods, club house, car park | tee to green in `HOLES_`, make.py; pond (708,-686) | seen; that the fairways are mown shows as a darker green |
| Flags on the greens, 2.4 m poles; flags of the military cemeteries and club house | `public/flags/acidcity1.json`, laid over | seen on the greens and at (402,-842); the others data |
| Driving range | (922,-797) | seen: a plain lawn |

What data cannot say, or comes out wrong
- **Golf in the game is one rule only**: no tree on the grass and sand of a course (`runtime/geo/golf.hpp`, `places/golf-courses.json`). The bake never asks for `golf=*` or `leisure=golf_course`: a piece shows only by its second tag (`natural=sand`, `landuse=grass`). A green looks like its fairway. **No golfers, carts, holes in the green, tee markers or ball nets.** The pins are the general flags, whose cloth is never under 1.4 m.
- **Greens get hedges and fences**: `runtime/geo/fences.hpp:26` sets one round 70 % of all grass areas, by chance, golf greens and tees too. Hole 1, (548,-872) and (548,-612), keeps the usual `landuse=grass` to show it; the others are `leisure=pitch`, which is mown and never fenced. The real Presidio course has the tags of hole 1, so look there.
- `landuse=cemetery` gives no ground (`bakery/lib/bake/area-tags.ts`), and `amenity=grave_yard` is not even asked for: the stones come from the list alone. The kind "cemetery" that `fences.hpp` and `sound_scene.hpp` look for never comes from the bake.
- `barrier=wall` is not in the bake's query (`osm-queries.ts:73`: only retaining and city walls and hedges): the walls round the three Paris cemeteries are not there. The same explains the walls missing in round 3.
- **A wood has no trees without a zone's `plant` mix**, and the zones file must not change: that is why Fox Wood was empty. Now trees by hand: 9 there, 144 in the four golf woods; both seen.
- Cars drive in the cemeteries on their `service` avenues.
- Each bunker comes out of the bake as two `sand` areas. Not looked into; nothing to see in the pictures.
- **The real San Francisco lacks its National Cemetery in the C++ game**: `tools/cemeteries.ts` leaves it out because the browser game drew it by itself (`src/render/sf/cemetery.ts`, way 158606174), and nothing in `runtime/` or `public/landmarks` has that number. The style `military-tablet` works here, so one entry in `san-francisco-cemeteries.json` should do. Not tried.

## Round 6: levels, tunnels, a steep valley, a corner of La Defense
East of all, true places x 690..1490, y -175..800, on flat ground at 7 m; heights here are over the sea. Made by `tools/acid/levels.py` (used by `make.py`); the two quarters of San Francisco are cut from OSM by `cut-levels.py` into `levels.json`. Bake `acidcity1-29`, 22 checks passed. Pictures (not in git): `cache/s6/b, c, d, e, i.jpg`; `--settle=30` or more is needed.

**Run it twice.** The bake gives the freeway its own street numbers, which `places/tunnels.json` needs: `make.py`, fetch, bake, `levels-check.py --waldo` (writes `waldo.json`), `make.py --lists`, bake. `levels-check.py` also lists each way below: ridden or not, height, slope, joined. `ride-names.cpp` rides them.

**The Acid Tunnel has its entrance**, at (165,180) and (478,180); ridden both ways, and seen from inside: lit and open. But from outside a pale wall stands 16 m inside **every** ridden tunnel: `darkEnd` in `runtime/geo/tunnels.hpp:527` (depth `ENTRY`), which should be dark and is drawn as light concrete. It looks closed. That is most likely why the owner found no way in.

| What | Where | Status |
|---|---|---|
| Hand-styled tunnels: Stockton, Broadway (twin), Eisenhower (Yerba Buena) | (1110,590), (1110,655), (1330,722) | the first two seen; all ridden both ways |
| Generated tunnels (as Marin's) beside them: Plain Bore, Plain Bore Two, Basin Tunnel | (1330,590), (1330,655), (1110,722) | Basin seen; all ridden |
| Tunnel for bicycles only, two bores | (1110,622), (1330,622) | seen, ridden; 1.1 m off its level at the mouths |
| Railway tunnels, mouths at both ends (`railPortal`) | y 567, x 1035, 1185, 1255, 1405; the older one at (118,130), (470,130) | mouths at 1035 and 118 seen, the rest data; no train seen |
| Freeway tunnels for cars only (`roadPortal`) | y 745 and 757, the same x | mouth at 1035 seen, the rest data |
| Steep valley: two ridges of 45 m, streets of 60 % | crests x 1110 and 1330, floor (1220,540..790) | seen; ridden down and across, but 2 of 4 rides up each steep street had not reached the end after 90 s |
| Bicycle bridge over the valley, 40 m up | (1220,704) | seen, ridden |
| Gondola, crest to crest | (1110,685)..(1330,685) | the way is ridden; the game offers "board the gondola"; **its cabin was not seen**. `--look=gondola` for the hanging cabin |
| Salesforce Park: roof park, loop, two lifts | (945,300), roof at 27.6 | seen; loop and lifts ridden |
| Embarcadero Center: podium, promenade, garage roof, my ramps from the street | (1230,250), deck at 14.9 | roof garden seen, promenade hidden by towers in every picture; ridden from street to street and round the plaza |
| One Maritime Plaza: grass court and the tower standing in it | (1150,290) | seen |
| Yerba Buena Gardens and the deck of Moscone South, two sky bridges | (1195,-15) at 11; (1297,-104) at 15 | seen; ridden from street to street |
| La Defense: walks at +6, +12, +18 m over each other, through three buildings, a spiral of 2.75 turns | x 690..880, y 160..430 | seen; ridden (one of two rides down the spiral and along the top walk ended in the 90 s) |
| Odd buildings: leaning and oblique towers | (810,272), (855,388) | seen; invented, plain |

Hands off, 75 minutes in all (15 + 3 x 20), rider only: no fall, nobody fell through, none put back. Four minutes in the game itself: no crash, memory 1.7 to 1.9 GB, not growing.

**Broken or not supported**
- Salesforce Park's own gondola: its rails, cabin and roof slabs stand at San Francisco's coordinates in the code (`runtime/geo/landmarks/sf_park_gondola.hpp:9`), so in a copy there are none. The way up, (877,401), is 44 % steep and the rider was up to 14.9 m off its level.
- A lift must run further than it rises, else the bake drops it (`steeperThanRun`, `src/city/ridegraph.ts:174`). Only `authored-ways.json` is spared, and that finds its model only in San Francisco. So the lifts here slope.
- `places/tunnels.json`: a `line` with heights, as San Francisco's may have, is refused by the step `places` ("is not [lat, lon]"). Hence the street numbers.
- A bicycle tunnel within about 25 m of a street is dropped as that street's side path, without a word in the log.
- Ways that pass over each other at the very same point are joined there, on any level. The spiral therefore widens a little.
- Off its level (over 1 m): Embarcadero ramp foot (1011,113) 4.8 m; stairs' foot (874,354) 2.6 m. The first is kept on purpose; the second and the gondola's foot (879,402) are worked round in round 8.

## Round 7: a corner of Tokyo, to test what exists
True places x 1000..1490, y -900..-180, flat at 7 m over the sea. Made by `tools/acid/tokyo.py` (used by `make.py`), tagged as OSM would; no heights by hand. Last bake `acidcity1-38`, 22 checks passed. Pictures (not in git): `cache/s7a..d.jpg`, game of port-b (29 December, 21:30).

    python3 tools/acid/tokyo-check.py [--all]       # each ridden way here: height, slope, joined; the expressway and arcade as drawn
    tools/acid/ride-corner.cpp, side-check.cpp      # rides every way both ways, then free rides; which side the cars keep (build line in ride-names.cpp; run `shoot.py --ride=1` first, it lays the bake)

Cars drive the map's own ways (`Town::map`), not the ride graph: look a car's way up there.

| What | Where | Result |
|---|---|---|
| Street, ridden deck, expressway of two decks over each other | y -250, x 1060..1470 | seen: all over each other, nothing collides; the deck is ridden, 7 to 12.5 m |
| Second crossing: street and two ridden viaducts | (1385,-620) | seen, ridden; the ends of High Viaduct are wrong (T1) |
| 11 alleys of 2.0 to 3.9 m, `sidewalk=no`, no names | x 1060..1247, y -485..-290 | ridden, none stuck; baked without pavement, but a strip of paving is drawn along both sides (seen) |
| Nameless streets | the same, and all lanes by the canal | ridden; the turn announcements and deliveries were not tested |
| Canal, 14 m wide, water meant 4 m down between walls | x 1260 and y -310 | seen: wrong (T2, T3) |
| Bicycle underpasses, 28 and 32 m | (1310,-620), (1200,-250) | not there (T4) |
| Traffic on the left | everywhere here | two-way streets and decks: about 99 % of the car sightings left of the middle; none against a one-way; roundabout right with `oneway=yes` (T5). Mast arms, van doors, side the rider takes in a roundabout: not checked |
| Open pit with a station, 110 x 40 m | (1145,-550) | pit seen, with walls, nobody falls in (holes test: 4 pits, 0 bad); no tracks, no platform |
| Station in a real cutting, a street over it | (1150,-692) | seen: two tracks and the bridge |
| Shops on 4 to 9 floors, upright signs | y -790, x 1072..1240 | seen: ground floor only; 53 of 186 shops kept |
| Covered shopping street, as a tag and as `building=roof` | y -840; x 1060..1150, 1150..1247 | seen: open sky over both |

350 rides over 175 ways and 4 x 5 minutes free (in the last bake but one, same streets): no fall, nobody put back. 150 s in the game: no crash.

**Broken**
- **T1. A road bridge too short for its rise hangs level, and lifts the streets at its ends.** High Viaduct (layer 2, 421 m): 18 m from end to end; the street at (1330,-411) goes up to 14.4 m and Kaigan Road at (1420,-880) to 10.7, both at 18 %, with a bare concrete wall. `bakery/lib/bake/bridges.ts:45`: over `MAX_HUMP_GRADE` 6 % the deck gets no slopes of its own; so layer 1 needs about 290 m, layer 2 about 580 m. Motorways over a certain length are spared.
- **T2. The water of a narrow canal lies about 3 m too high** (5.95 m over the sea, meant 3.0), so its bridges are humps of 2.3 m and the lanes beside it go up and down with them: (1260,-411), (1260,-620), (1470,-310). `waterLevels` (`src/city/package.ts`) takes the lowest ground at the outline's points, on the 20 m grid, which does not know a canal of 14 m. A point every 12 m did not help.
- **T3. Grass banks inside the canal's walls**, sloping into the water and partly over it: (1260,-560).
- **T4. Bicycle underpasses vanish.** At (1310,-606) and (1310,-634) the path ends at the kerb on both sides (log: "tunnel not ridden: ... 28 m long"); `short-underpasses.ts` opens short tunnels for roads only. At (1200,-250) the path crosses the avenue on the level.
- **T5. `junction=roundabout` without `oneway=yes` is a two-way ring**: cars go round both ways, at Litmus Circus (-60,-550) 7617 against 7511 steps. In OSM the tag alone means one way. `bakery/lib/bake/street-tags.ts:65`. The older ring is left so, as the test.
- **T6. A footbridge's end on a street lifts the street**: South Ring at (1260,-175) stood 5.5 m up, with a step of 182 %. The bridge was one my cut had ended there; taken out (`levels.py`).
- **T7. A pit with its floor at the level of the sea shows what looks like water** (floor at 0.0; at 1.2 m it is dry). The cause is a guess: the sea's sheet runs under the land. Tokyo has much ground that low.
- Small: a car 1.1 m over the ground at (998,-173); torn brown patches at viaduct ends and the cutting; paving round the roundabout ragged; on the expressway's one-way decks 9 of 10 cars keep right of the middle, the left lane nearly empty.

**Not supported (known, not to be built now)**
- Rails with `layer=-1` in the open are taken for a tunnel and left out (`rails.ts:22`), with their platform; `cutting=yes` without a layer works where the ground has the cutting.
- Shops above the ground floor, upright signs, a roof over a shopping street, Japanese shop names (gap A).
- Two carriageways of an avenue are one street to the rider.

## Round 8: heavy and odd landmarks, Chinatown
South of all the rest: true places x -300..1490, y -1090..-2045, flat at 7 m over the sea (the slope down from the golf course: up to 19 %). Made by `tools/acid/heavy.py`, outlines in `heavy.json` (`heavy.py cut FOLDER`, from `rank-marks.py`). **In heavy.py everything is written 130 m further north than it stands (`DY`)**; the places here are true. Last bake `acidcity1-45`, 22 checks passed. Pictures with the build of port-b, 29 December, 21:30.

| What | Where | Became |
|---|---|---|
| Louvre: palace, pyramid, basins, inverted pyramid, moat, Carrousel arch | (1010,-1513) | seen, but for the moat and the arch; the inverted pyramid shows its rim only (the pit is code for Paris) |
| City Hall (175,-1220), Hotel de Ville (320,-1220), Sacre-Coeur (450,-1215), Place des Vosges (232,-1445), Palace of Fine Arts (465,-1475) | | seen from above |
| Kezar (190,-1660), Arc de Triomphe (330,-1655), Garnier (155,-1850), Notre-Dame (300,-1850), Philharmonie (455,-1845) | | baked, not looked at |
| Jardin des Plantes, perspective and annexes | (845,-1900) | seen: beds and tree rows |
| Place de la Concorde | (1370,-1887) | seen: obelisk, fountains |
| Japanese Tea Garden | (1392,-1220) | seen: pagoda, gate, trees |
| Golden Gate Bridge, out over the sea | x -246..-2434, y -1690 | seen; deck 55 to 69 m; both walks in the ride graph, joined at x -400, -2300 and the far end. Rider alone, 240 s from the bridge: 1678 m, no fall, not put back |
| Camera Obscura | (-232,-1645) | seen; its view inside (`viewpoints`) not tried |
| 50 monuments that carry statues (164 statues) | x 1318..1462, y -1340..-1700 | seen close: Latone, the Nubian lions, one more; the rest only from above |
| Chinatown: Dragon Street, gate and two lions, 20 shops, trees | x -112..-8, y -1130..-1324 | seen: gate, a lion, painted fronts with galleries, green lamps, rooms behind the windows, a terrace. Empress of China not looked at |
| Sutro Baths | (-345,760) | there since round 4 |

**The heaviest models** (triangles at full detail, `rank-marks.cpp`; a landmark far off is drawn coarser): Louvre 1,183,000 (0.65 s to build); Hotel de Ville 241,000; Jardin perspective 233,000; SF City Hall 191,000; Golden Gate Bridge 187,000; Kezar 171,000; Sacre-Coeur 171,000; Place des Vosges 151,000; Fine Arts peristyle 114,000; Jardin annexes 113,000; Bay Bridge 104,000; Rose Garden 98,000; Tea Garden 93,000.

**Memory and frame time** (`--offscreen --ride-smoke=60 --quality=desktop`, 1280x800, one run each, other work on the machine, load 8 to 15; frames are capped at 60 a second, so 16.7 ms is the floor):

| Start | Memory | Frame avg / p95 / p99 / max | Triangles in the last frame |
|---|---|---|---|
| Camera held on the Louvre | 1919 MB | 17.0 / 19.1 / 24.8 / 46.9 ms | 0.62 M |
| Rider from (900,-1515), leaves the Louvre | 1746 MB | 17.7 / 24.3 / 32.2 / 40.9 | 0.55 M |
| Camera held on the western block | 1885 MB | 17.1 / 19.2 / 24.6 / 61.3 | 0.73 M |
| Rider in the western block | 2147 MB | 16.7 / 16.7 / 18.7 / 20.7 | 1.31 M |
| Rider by the square of monuments | 1922 MB | 16.7 / 16.7 / 16.7 / 19.7 | 1.20 M |
| For comparison: the old town, (0,100) | 2091 MB | 17.1 / 19.6 / 26.2 / 39.6 | 1.93 M |

So the heavy quarter costs no more than the old town. Not measured: a phone, GPU time (the log gives 0).

**Broken or not supported**
- **Lanterns over the road**: `lanternStreets` is in the profile (Dragon Street), but nothing in the C++ game reads it (`lanternStretches`, `runtime/geo/city_clutter.hpp:158`, is never filled). San Francisco lacks them too.
- **Chinese signs**: our overlay (`heavy.signs()`) never showed and is removed (round 10). The 20 shops of Dragon Street stay as the test case; the names must be drawn beforehand by `runtime/tools/sign-scripts.py`, which does not know acidcity1 yet (WISHLIST.md).
- **Guimard entrance inside a BART one**, "Zoo" (128,-210): not two things in the data but one node. The furniture draws San Francisco's stairs; `quickmarks_port.cpp:47` answers "Guimard" for every entrance when the city's set is not `guimard`, so the METROPOLITAIN panel hangs in it. Found by reading, not tried. Needs code; data cannot part them, and the game should not have drawn both.
- No cars on the Golden Gate Bridge: `runtime/geo/sim/bridge_cars.hpp` has San Francisco's coordinates.

**Traps**
- An end of a way joins another street only at a shared point; crossings are joined by the bake. `heavy.py` puts the point in.
- The ride graph drops a loop that hangs on one point, and a short cycleway beside a street as its side path (and all beyond it).
- A deck of `walkways.json` without `layer` is joined to a street it crosses: the gondola's way therefore starts east of Natoma Street, (900,462).
- The invented ground must reach past the box (now 3400 m), else the download step asks the network and fails; the bake then says "not made" and the old one stays.
- **In the shot tree, a folder with nothing laid in it is a link to the real one.** Writing there writes into the checkout: it happened to `runtime/assets/signs/scripts.json` on 30 December, until about 02:45, and was put back to the committed text. (`signs()` is gone since round 10.)

## Round 9: stations, stadiums, fort, far massing
In `tools/acid/stations.py` (outlines in `stations.json`), north of the town, x 115..1480, y 880..2320, and under the Golden Gate Bridge. True places. `python3 tools/acid/stations-check.py` lists the streets here, their ground and whether they are joined. Bake `acidcity1-55-39af4952`, 22 checks passed.

| What | Where | Status |
|---|---|---|
| Gare de l'Est, four tracks and platforms | (270,1095) | seen: the front; tracks and trains not looked at |
| Wayside stations: 2 Ceinture, brick, plain, Tiburon depot, Pont Cardinet; 2 without a model; a halt | y 1212, x 480..1365 | seen from afar; Plain Station close; Tiburon and Cardinet not told apart |
| Elevated metro, 2 stations | y 1298, x 600 and 1150 | seen: viaduct and station houses. No platforms, no canopies, no train (gaps) |
| Light rail in Depot Road; cable car to a turntable | y 1180; (1000,1190..1466) | track seen, no vehicle seen; 13 tram stops baked |
| Metro entrances | (420,889) (752,889) (992,1172) (1090,889) | baked; the one picture (420,889, `--look=metro`) did not show it |
| Entrance pavilions as models (Dauphine, Noctambules, Alma) | (150,912) (150,940) (145,975) | two small ones seen, not told apart |
| Bus stops, bus lanes, bus station with 6 bays, garage | y 880; (880,940); (1150,1146) | lanes and bays seen; stops baked; the bays' roof (886,928) is baked and **does not show**; buses not seen |
| Fire station 35 | (1440,1212) | baked |
| Heliport, five pads and hangar | (880,1090) | seen; helicopter not seen |
| Oracle Park, Charlety, Accor Arena, Jean-Bouin | (1245,1030) (570,1605) (812,1605) (1040,1605) | seen |
| Stadium by OSM tags alone, with stands | (1315,1605) | seen: dark flat boxes |
| Kezar's two stands | round (190,-1660) | baked |
| 20 lanes, one for each surface | x 442 + 15.6 i, y 880..1180 | seen from above; the bike graph knows seven surfaces (below) |
| 8 squares of setts | y 1274, x 446..750 | seen with `--look=setts`; the patterns cannot be told apart at that size |
| Bridle Trail, Bridle Path, Odd Paths 1..10 | (436..1474, 1315..1480) | paths seen from afar; all joined but Odd Path 6 (steps, on foot only) |
| Fort Point, our own entry, without outline or OSM number | (-361,-1690) | seen under the bridge's arch |
| Marine Drive and Fort Walk to it | (75,-2042) to (-300,-1731), ring (-403..-300, -1731..-1648) | seen; joined; not ridden |
| Far suburb, 108 blocks; `farmass.bin` | x 430..1480, y 1720..2320 | blocks seen from 350 m up at 900 m; whether that was the far massing or the houses was not tested (`GP_FARMASS=2` forces it) |

Looks added for `shoot.py --look=`: `metro` (Paris's trains, iron viaduct, Guimard), `globe`, `house`, `setts`.

Broken
- Marine Drive drops 3.5 m in its last 15 m, up to 37 %, at (-270,-1736). A fault of our ground (`shore()`), left.
- The roof of the bus station (886,928; 5.5 to 6 m high) is in the tiles and not in the picture.

Found
- A model without an outline is set 0.5 m into the ground (`placement.hpp`, `placeLandmark`), so the heliport's 0.3 m apron and pads were under the grass. Got round with `offset` [0, .55, 0].
- `building=roof` with `layer` 1 or more is left out on purpose (`building-outlines.ts:39`).
- A dead end of over 80 m is cut from the ride graph (`ridegraph.ts`, `pruneDeadEndPockets`), without a line for it in the log that I found. Hence the ring at the fort.
- Ground surfaces in the ride graph: asphalt, concrete, cobblestone, brick, gravel, dirt, wood. Concrete plates and grass pavers become asphalt; paving stones concrete; metal, pebbles, woodchips, tartan, grass and sand become dirt.
- A path with `bridge=boardwalk` and `layer=1` lifted the streets at its ends by 5.5 m (as the kept fault). `layer` was taken away.

Gaps
- Elevated stations: `viaductStations` is never filled in the C++ game (`city_state.hpp:257`), and the bake reads it from the region only.
- San Francisco's trains have no metro, so nothing runs on `subway` rails without `--look=metro`; no train was seen with it either.
- `railway=platform`, `railway=station` and the area of a bus station are not read. One kind of metro entrance and bus stop for a city.
- Only the first heliport has a pad in use, and one helicopter flies at a time.
- Kinds of setts need `surface.setts` true, which this city has not.

## Round 10: a Paris faubourg; ads, people, vehicles, sky

`tools/acid/faubourg.py`; true places, x 0..430, y 1315..2300. Bake `acidcity1-57-42f0d445`, 22 checks.

**Why the log always said `parisCivic 0`**: the city reads San Francisco's landmark list, and all 2526 parisCivic entries are in Paris's (`public/landmarks/paris/civic.json`). There was nothing to build. `faubourg.models()` now adds 32 entries to the laid-over list, so they show **only through shoot.py (or its `--ride`)**, not from the bake alone. "At start" counts the first tiles only; the later line `[parisCivic] built N` is the one to read: **32 built, 0 failed**.

| What | Where | Status |
|---|---|---|
| Haussmann blocks: 9 closed rows, 158 houses with shops; two are vosges and marais | x 28..421, y 1748..1952; (380,2125) | seen |
| Boulevard: planes, columns, kiosks, bus stops, benches, toilets, Wallace fountain | x 115, y 1315..2290 | trees, column, newsstand, recycling bin seen; the rest data |
| parisCivic, all 16 kinds, most in two periods; 4 churches and a synagogue, temple, mosque, chapel | x 20 and x 205, y 1336..1692 | built (log), two streets seen; each one close up not |
| One house of each of the 35 styles, named `Style ...` | x 115, y 1336..1714 | the row seen from above (first of the two runs); each house not |
| Arched courts: three in a row (67,2015), round a corner (145,2015), blind (190,2015), four arches (277,2015), covered passage (380,2015); five more in the blocks | y 1960..2070 | three in a row, four arches, an arch from the street seen; the others baked; none ridden |
| Murals: 16 painted walls | (67,2125) (277,2125) | seen; 16 in the log |
| Billboards, 6; car park | (277,2235) | seen, front and back |
| Leaves on the road | | seen; litter and graffiti (`litter.json`, laid over) not seen for certain |
| Wild posters, `wildPosters` 3 | whole city | data, none seen |
| Square: market, tethered balloon, trees, a few people | (174,2125) | seen; its buskers and figure not |
| People: all tops, coats, suits, dresses, things carried, helmets, dogs | profile `people` | data; people too small in the pictures to check clothing |
| Two-wheelers, US and French cars, taxis, police, ambulance, post | profile `traffic` | cars and vans seen; motorcycles and scooters not |
| Jets, propeller planes, helicopters, balloons, airship, float planes | profile `air`, `sky.json` | with the test aid `GP_SKYBUSY=6`: `craft_shown` up to 123; a jet with trails seen, no kind but that told apart |
| Birds: 10 more colonies and all flocks; cats: 6 more | wood, square | log: up to 25 birds of 7 kinds; not seen |
| Wood with paths for fox, coyote, rabbit, squirrel | (120,2235) | seen; **log: 3 groups, 0 critters shown** there; cause not found |

**Broken or not supported**
- Shares of wheelchairs, prams and skaters are constants (`runtime/geo/sim/crowd.hpp:75`); no data sets them. Test aids: `GP_CHAIRS`, `GP_PRAMS`, `GP_SKATERS` (used here; none recognised in a picture).
- How often jets, helicopters and balloons come is code, and there is one airship.
- Foxes, coyotes and squirrels cannot be placed: they follow the kind of ground. Only birds, cats and ponds have lists.
- The bake ignores a tree's species: every tree here was a palm until its form went into `known-trees.json`.

**Traps**
- The game paints 5 of 100 fit walls even in a mural quarter, chosen by the building's number: `painted_ids()` picks numbers that are painted.
- `litter.json` is asked for by a place id (region or city, not checked): the city's dirt stands under both `san-francisco` and `acidcity1` in the laid-over copy.
- After a jump of some 700 m in one row of pictures the new place is still bare ground: start a new `shoot.py` there.

## Round 11: long rides, hands off

30 December, bake `acidcity1-57-42f0d445`, game of port-b (29 December, 21:30), `--offscreen --quality=desktop --size=1280x800 --power=150`. **Cut short: the Mac was overloaded, so the old town ride was stopped by hand and three 15-minute rides (Tokyo, shore, faubourg, by the clock) were never begun.** Memory is the game's own footprint (`mem`, `fp_mb`), graphics included; `ps` shows about half.

| Start | Length | Ridden | Memory start / peak / end | Frame avg | Load of the machine, mean (max) |
|---|---|---|---|---|---|
| Heavy quarter (900,-1515) | 45 min by the clock, finished | 12.2 km | 1986 / 2608 / 2356 MB | 19.3 ms, p95 31, worst 425 | 17 (31) |
| Old town (0,100) | 19 min, about 47 min of ride; stopped by hand | 10.6 km | 2158 / at least 2752 / 2437 MB | not measured; worst 152 in the minute lines | 15 (60) |
| Tokyo corner (1120,-400) | 4 min, 12 min of ride | 4.2 km | 1716 / 2590 / 2215 MB | 19.1 ms | 7 (9) |
| Shore (-600,250) | 4 min | 1.5 km | 1453 / 2839 / 2596 MB | 33.3 ms | 19 (27) |
| Faubourg (115,1700) | 4 min | 2.2 km | 1783 / 2192 / 2087 MB | 25.3 ms | 18 (21) |

- **No crash**, no missing shader, no graphics error in any of them.
- **Memory does not keep growing** in the 45 minutes: level at about 2.4 GB from the 13th minute on. The shore was still rising when its 4 minutes ended: open.
- **Frame times are not to be trusted**: other work ran all the time. The 45-minute ride held 17 to 19 ms for 30 minutes and 26 to 37 ms after that; whether the load or the place did it was not parted.
- **Stuck: (1049,177), going east.** Two of three passes took 83 s for 27 m, creeping 1 to 2 m in over 60 s, then he went on by himself; the third took 9 s, and four passes going west 3 to 8 s. Cause not looked for.
- Two moves of 20 m at once, each after a hold of some seconds: (948,393) to (945,370) and (943,156) to (944,176). Perhaps the lifts of the park; not checked.
- **Falls and put-backs are not counted**: that report comes only at the end of a `--ride-smoke` that finishes, and none did.

**Traps**: `--power=0` is a rider who never pedals. `--ride-smoke` with `--measure` ends after 240 s without the closing report; use one or the other. By the clock, with a line a second (place, memory, frame): `--ride --free --measure=2700 --label=NAME`. `--ride-smoke=S` takes 0.05 s a frame, so about three times as fast.

## Round 12: the long rides, by the clock

30 December, bake `acidcity1-58-7f3342dd`, game of port-traced (30 December, 10:32), options as in round 11 with `--ride --free --measure=900`, `nice -n 15`, one game at a time.

| Start | Length | Ridden | Memory start / peak / end | Frame avg / p95 / worst | Load, mean (max) |
|---|---|---|---|---|---|
| Tokyo corner (1120,-400) | 15 min | 5.2 km | 1688 / 2062 / 1930 MB | 16.7 / 18.0 / 27 ms | 2.4 (3.3) |
| Shore (-600,250) | 15 min | 3.6 km | 1660 / 2251 / 2081 MB | 16.8 / 18.0 / 63 ms, at (0,-358) | 2.6 (3.5) |
| Faubourg (115,1700) | 15 min | 4.0 km | 1758 / 2145 / 2096 MB | 16.9 / 18.0 / 67 ms, at (144,1743) | 4.0 (6.9) |
| Old town (0,100) | 20 min | 4.6 km | 1715 / 2818 / 2608 MB | 18.4 / 28.0 / 199 ms, at (-1,93) | 7.2 (22.1), another session was building |

- Both: finished by themselves, no error line, no missing shader, no graphics error, no stall, nowhere within 8 m for 20 s, no jump. Memory level from about the 5th minute: the shore's open question of round 11 is answered.
- Falls and put-backs are not in this kind of log (only in `--ride-smoke`): not counted.
- Faubourg and old town: finished by themselves, no error line, no missing shader, no graphics error, no stall, nowhere within 8 m for 20 s, no jump. Faubourg's memory is level from the first sixth.
- Old town: memory still rose at the end (mean by sixth of the ride 2132, 2262, 2194, 2297, 2537, 2598 MB). Other worst frames: 186 ms (54,-149), 126 (-116,93), 123 (-5,-322), 106 (52,-303). The load was high, so the frame times do not count against the game; neither they nor the memory were looked into.
- Roof of the bus station (886,928), with `[roof_posts] ON = 1`: the slab is **now drawn**. **No posts seen** under its near edge from 32 m (two views; the second, from 75 m, shows nothing either way). Cause not looked for.


## Round 13: forests, groves, street trees
`tools/acid/greenery.py` (used by `make.py`, last of all, so older numbers stay); true places. Bake `acidcity1-62-de261d2f`, 22 checks. 17004 trees in the bake (about 580 before), 16469 of them planted by hand.

**How trees are made.** `natural=wood`, `landuse=forest` and parks get ground, and no tree without a zone's `plant` mix; the zones file must not change. OSM trees and `tree_row` count, their species and height do not. So the trees stand in `data/trees/acidcity1.json` (made by the script; only this map reads it): form, height, place. The game puts up to three small ones round each when others stand within 14 m; street trees are kept 14.05 m apart so that none stands in a front. Bushes grow only in a `park` area, so each wood has a park (or `nature_reserve`) under it.

| Feature | Where | Status |
|---|---|---|
| Mount Tannin Wood: redwood, gum, pine, oak, on a new hill to about 48 m; Tannin Ridge Road (cars), Redwood Trail, Fern Trail | x -292..100, y 730..1285 | seen: closed canopy, cars, a retaining wall where the road is cut in |
| Bois de Benzene: oak, elm and maple, plane, pine; two avenues with rows, tracks, glades (one a hole in the outline), a scrub | x 125..975, y 484..868 | seen; ridden |
| Precipice Wood, on the slope east of the hill | x 514..676, y 192..480 | baked |
| Fort Wood (in lines, as in the Presidio), Battery Wood | x -250..48, y -1350..-1655; x -222..48, y -1735..-2022 | seen |
| Foret de Fontacide: oak, pine; avenue of poplars | x 552..1275, y -1735..-2030 | seen |
| Fir Slope, Links Wood (avenue of cherries) | x 262..1048, y -936..-1078 | baked |
| Arboretum: a grove of each of the 25 forms, walks between them | x -214..36, y -1050..-762 | seen, not each form |
| Orchard of plum, cherry, pear, olive | x 560..700, y -1206..-1104 | seen |
| 1645 trees in the older parks and woods (Fox Wood, Pine Barren, the long park, y 1330..1475) | | seen: the long park |
| 4538 street trees, 24 kinds by street; none in Tokyo's alleys and the test lanes | everywhere | seen: old town, the Heights, faubourg |

- Ride of 120 s from (420,700), offscreen 640x400, other work running: 808 m, frame 17.9 ms, p95 26, worst 86, memory 2466 MB, no stall, no missing shader.
- Time: full bake after `make.py` 45 to 66 s (28 and 25 steps); no time of a full bake from before to set beside it. The step `plants` takes 0.8 s. `make.py` 40 s.
- Not used by the bake: `species`, `leaf_type`, height of a tree; `natural=heath`, `grassland`, `landuse=orchard`.
- 10 trees touch a path or a kerb in the bake; the game moves trees off paths by itself.

## Round 14: planting by zones, as in San Francisco
`tools/acid/greenery.py`, `zones()`: 31 zones with `plant` in `data/zones/acidcity1.json`. Bake `acidcity1-64-1957d5f2`, 22 checks, 25 s for 17 of 33 steps (37 s for the 18 steps after make.py; make.py 157 s on a loaded machine). 15180 trees (17004 before): 7264 planted by zones in woods, parks and lawns, 928 along streets by a zone's rule, 496 mapped, the rest of 6531 by hand. The hand list was 16469. Places true, x and y.

| Zone (plant-...) | Where | What it tries |
|---|---|---|
| acid-city, priority 1 | everywhere | `wood`, `park`, `lawn`, `shrubs`, `street: register` (hand street trees stay) |
| tannin-redwoods, benzene, precipice, battery, fontacide, fir-slope, links-wood | the outlines of round 13 | a wood each, own mix, heights and bushes; `trailside` in tannin and fir |
| benzene-scrub; bridle-wood | 290..370, 580..640; 436..1474, 1330..1466 | a scrub; a wood with no park under it (no bushes) |
| fort | -250..48, -1655..-1350 | bushes only: its trees stand in lines, by hand |
| catalyst, with catalyst-zoo and catalyst-parterre | 132..490, -545..-212 | town park, `mapped: true`; density 0 among the animals and in the parterre |
| ferment; betes | 505..985, -572..-212; 20..222, 2180..2290 | density 0, trees by hand between things that only the game's lists know |
| fox-wood; scooter | 880..978, -570..-538; 334..425, 2184..2286 | small and dense (over 0.0078, allowed under a hectare); scooter is a Japanese garden |
| links; cemeteries | 512..982, -922..-588; 50..490, -925..-600 | rough and four woods, bare greens; no trees between tombs |
| orchard; arboretum and its 5 bush gardens (desert, coast, tropical, water, sages) | 550..710, -1215..-1095; -222..44, -1056..-790 | bushes and flowers; the groves stay by hand |
| east-streets; south-streets | 905..1565, 90..1250; 1150..1570, -2110..-1240 | `street` with a rule: rows made by the bake |
| tokyo-alleys; test-lanes | 1000..1500, -900..-180; 425..775, 885..1195 | `street: false` |

- All 25 forms and all kinds of bush and flower in the library but `palm` are named by a zone. Bushes are placed by the game, not the bake: no count.
- Measured: no zone tree within 0.3 m of a street or path (11 by hand are, as before); 3 mapped trees within 2.5 m of an animal in Bois des Betes.
- Seen: canopy of Mount Tannin, Redwood Trail, Allee du Toluene, arboretum (desert, tropical), Square du Scooter, rows in Steep Cross and Rue des Statues, the links, the orchard. Not looked at: the other woods, bushes close up.
- **Cannot be reached with zones on**: `thicket` (only the pass for a city without any `plant` zone reads it: `plantings.ts`, `plantCity`; try it in AcidCity2, which has none). A zone cannot plant in lines, in stands of one kind, or keep clear of the game's lists; no zone key for flowers of beds. A `clump` over about 0.3 thins a wood: Mount Tannin had 59 trees a hectare with 0.3.
- `zones()` can be changed without make.py: `greenery.write_zones(repo, city, ll0)`, then the bake.

## BUGS
1. `test-landmarks` takes a map with its folder's name for the whole region and wants all 2711 landmarks (`bakery/steps/test-landmarks/main.py`, `whole`). The recipe leaves that test out, so **nothing checks the 15 landmarks here**.
2. The bake reads city facts from the region alone (`region()` of `bakery/lib/city-model/regions.json`): `ferryIslands`, `streetWidths`, `pavedSquares` in a city's own profile have no effect. The island's paths are therefore dropped (`city/streets.ts:141`).
3. (no bug) `holes.json` showed no hole because `runtime/build/engine/cityride` (29 December, 10:30) is older than the holes (commit a6d7d8ac, 16:14). With a newer build all three pits are open. No way down into them; people and stands of the plaza still hang over the first one (seen).
4. `underpass-lids.ts:396`: a lid is refused ("-Infinity m") when the road changes its name, or forks, within 100 m of both mouths. Worked round: the bridge has no name of its own.
5. The tree species in OSM is ignored by the bake; with no known form most trees became palms. Got round by data: `places/known-trees.json` names the form of the tree within 3 m (`runtime/geo/veg/trees.hpp:190`; only for a region with the flora `mild-coast`).
6. A closed `natural=coastline` round the whole land is taken for an island and gives **no sea, without a warning** (`coastline.ts:76`). Worked round: an open line.
7. A small map (`"wide": false`, or no `detail` box) never asks for the coastline (`city/osm.ts:29`): no sea and no warning. Worked round: `detail` smaller than `box`.
8. Fine ground (4 m) comes only from a zones file by hand; without one a new city's hills and quays lie on 20 m.
9. A changed download cannot be pinned again under the same map (see traps); `use` in `sources/<name>.json` is one for all maps.
10. The invented ground is pinned in `terrain-tiles`, so the credits call it SRTM and NASADEM.
11. `test-landmark-lists` fails for San Francisco's own double entry (Palace of Fine Arts); copied into `known/landmarks.json`.
12. A lighthouse without a model is a plain box. Worked round: the Alcatraz model.
13. The passes for quays take `riverLevel` and `lowerQuays` from the region in `bakery/lib/city-model/regions.json` alone (as bug 2): `quay-detail.ts:111` and `:251`, `bridge-ends.ts:23`, `river-band.ts:16`. Without them every low quay counts as a high street and `quay-detail` fills it up, without a warning.
14. A road tunnel under 60 m that is no lid is opened as a cut, also when a bridge's end stands on it (`short-underpasses.ts:32`); its lid was refused because the road 100 m out has no height (`-Infinity`, as bug 4).
15. A footbridge of `layer=2` over a bridge is laid at the level of the quay, so it goes through the deck or 1.3 m over it: nothing lifts it, though its stairs are mapped. The log calls it "over a cut: at grade".
16. `bridgeheads` lifts the road and not the ground: a pit of 7 m stays under it at bridges 2 and 5.

## Gaps: what data cannot say
- **A. Second scripts.** Only places listed in `runtime/assets/signs/scripts.json` get such letters, by city and position; `runtime/tools/sign-scripts.py:29` has the quarters of San Francisco and Paris in its code. A name in any other script gives an empty board, without a warning. The file is shared, and the city moves with each run, so it was left alone.
- **B. One kind of each thing for a city**, no districts: `runtime/geo/profile/furniture_set.hpp:49-60`. So one metro entrance (San Francisco's stairs, not Guimard's), one postbox, one bus shelter. Street names (`streetSigns`: here Paris's plaque) and road signs (`roadSigns`: here American) also: `runtime/geo/profile/signs.hpp:24`.
- **C. One style of traffic light for a city** (`mastArm`, `fr`, `post`): `runtime/geo/profile/roads.hpp:19`, placed by `runtime/geo/city_furniture.hpp:451`. Hence `--look`. No bicycle signal was found in the game. The arm has no mirrored model: with traffic on the left it stays on the right.
- **D. Lists beside the landmarks** (statues, fountains, models that have a place and no outline) are files in `public/landmarks`, by city or region name. They can be written, but a file there makes every map bake again, and models are read by the region's name alone (`runtime/godot/src/ground_port.h:538`). So `make.py` writes them to `cache/acidcity1-laid-over` and `shoot.py` lays them over: **seen only through `shoot.py` and its `--ride`**, not in a plain run of the bake.

## What is left, in groups
- **Seine reach**: ride the five bridges live; a north end 7 m inland and a bank without the road, to part the two causes; a tunnel of over 60 m at bridge 5.
- **La Defense**: real buildings of Paris (Grande Arche, CNIT, Coeur Defense) and its statues, by their numbers in OSM; not begun.
- **Levels, round 6**: see the gondola's cabin and a train; the promenade from a place where the towers do not hide it; the mouths marked data; a ride in the game over the decks (so far only the rider without pictures).
- **Water and shore**: ride the ferry and the island's paths; look at each route's boats, the ship lanes, birds, Pier 35, the beach close up; pools with weirs; not placed: Ferry Building with its gates, Pier 39's footbridge.
- **Levels, round 1**: freeway ramps and joints, deck, footbridges, lid, passage, tunnel mouths, hole (3).
- **Rails**: is each vehicle there and rideable; metro; level crossing at Beaker Avenue.
- **Park**: close pictures of each tree form, court, wall, topiary and zoo animal, of peacocks, waterfowl, rocks; sea lions; Pit Place's missing asphalt.
- **Town**: look at each landmark, each style, the statues, terraces, observation, buskers, skyline, the twins' bridge; ride the courts; Paris's models by a list `public/landmarks/acidcity1.json`.
- **Bake**: bugs 1, 2, 4, 6, 7, 9.
- **Cemeteries and golf**: look at cats, the other flags, each tomb; ride through.
- **Asked for by the owner**: more plants: trees done (round 13); shrubs and flowers of every kind by zone (round 14). (The Salesforce gondola needs code: round 6.)

- **Round 8**: the name boards that do not show; the Empress of China, Kezar, Notre-Dame, Garnier, Philharmonie, the arch and the other monuments close up; the view inside the Camera Obscura.
- **Round 10**: posters, graffiti, clothing, wheelchairs, motorcycles, helicopters and blimp close up; each style and each civic building; why the wood shows no critters; ride the courts.
- **Round 9**: metro entrances, trains, buses, helicopter, Kezar's stands, each wayside station and each lane close up; ride to the fort; the far massing with `GP_FARMASS=2`.

## Kept faults
- The 5.4 m step at (1011,113), Embarcadero Deck cycleway bridge layer=1, is KEPT ON PURPOSE: the smallest test case for the bake fault (bridges.ts). Do not work round it.
