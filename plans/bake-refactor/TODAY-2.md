# bake.ts second half: lines 3130-5880 of `bake()`, main (6454-6690), writers (7027-7130)

Repo: port-traced worktree at 3bfecd01. Read from source only; nothing was run. Line numbers are tools/bake.ts unless a file is named.

Short names: **kept** = packed street/path edges (becomes `pkg.edges`, same array). **G** = the ground bundle: `ground` (20 m, also `terrain.heights`, same array), `fineGround` (4 m), `quayDetail.at` (about 1 m, a closure), `fineTiles` (which tiles ship fine), `shipped` (GroundModel, a snapshot rebuilt from the others). `groundAt` reads `ground` live; `groundFine` reads the last `shipped`, so it is stale between a grid edit and the next rebuild. **SR** = `streetRegion` (regions.json entry, with deckZones replaced by the Seine band when it is on). **P** = `spec.region === 'paris'`. "!" = changes something an earlier phase made.

## Phases

| Lines | What | External inputs | Reads | Creates / MUTATES | Specific to | Env flags |
|---|---|---|---|---|---|---|
| 3130-3197 | Bridge ends laid: ground round road-bridge ends near the river set to street level and a bank | - | kept, areas(river), wetIndex, SR.riverLevel, datumRaw, blockTiles | ! fineGround, ! fineTiles | P + riverLevel | BRIDGE_ENDS, BE_SLOPE |
| 3198-3211 | First terrain model; funicular rails take their heights | - | G, terrain/terrainFine provenance, zones | **shipped**, groundFine; ! rails[].heights (funicular) | straightDeck in P only | - |
| 3233-3312 | Edges cut to 8 m or less, levelled across their width, smoothed; tunnel approaches held to ground | - | kept, groundFine, structMask | ! kept[].points, ! kept[].heights (first real heights) | no | - |
| 3314-3333 | `trace()` debug helper, called after most stages | - | kept, fineGround | - | no | TRACE |
| 3334-3480 | One level per junction; connectors flat; eased along chains of pieces; streets first, then foot ways | - | kept | ! kept[].heights | no | - |
| 3482-3524 | Water levels; each body with its level | SR.riverLevel, riverDrop | areas, groundAt, seaLevel, datumRaw | ! areas[].level (rivers); **wetAreas, wetLevels, waterBodies** | riverLevel: P | - |
| 3525-3530 | Street paint; brick squares | SR.streetPaint, brickStreets | kept, areas | ! kept paint, ! areas brick | regions.json (SF, Paris) | - |
| 3531-3581 | Zone ground covers: scrub, beds, garden moss, meadow over 100 ha, zone lawns | data/zones (loaded earlier) | zones, areas | ! areas kind/beds/moss/meadow; areas.push(lawns) | zone props (SF today); meadow rule everywhere | - |
| 3582-3592 | Bare viaducts: walk and width | SR.bareViaducts | kept | ! kept walk/width | regions.json (P) | - |
| 3593-3598 | Cycle lanes merged into bridge roadways | - | kept | ! kept replaced | P | - |
| 3599-3765 | Bridgehead plates: junctions at bridge ends at one level | SR.footBridgeLayers, lowerQuays | kept, lowKeys, bandAt | ! kept heights; **layerCaps, plateWays, plateEnds** (sets of edge OBJECTS) | P (layerCaps any) | PLATES, PLATE_* |
| 3766-3862 | Unmarked overpasses: ways cut, the middle piece made a bridge | - | kept, groundFine | ! kept.splice, new edge ids (max+1), nodes from 8e14 | P | OVER_DEBUG |
| 3864 | Heights saved before bridges | - | kept | **preBridge** (by edge id) | no | - |
| 3865-3869 | Bridge deck heights and ramps (tools/bridges.ts `bridgeHeights`) | SR.straightDecks, roadPaint | kept, waterBodies, groundAt, buried, layerCaps, rails | ! kept points/heights; ! kept.ramp; **decks** | options by P; rails skipped for Paris paint | CHAIN_THROUGH_NAMED, CAP_FLAT |
| 3870-3893 | La Defense foot decks at BD TOPO heights | **live/cached WFS** tools/cache/bdtopo-roads | kept, layerCaps, groundAt | ! kept heights; **walkDatum** | P + layerCaps | BT_FOOT_DECKS |
| 3894-3900 | La Defense listed walkways; `_way` removed | data/defense-walkways.json | kept, walkDatum (else 31.5) | ! kept | P + file exists | WALKWAYS |
| 3901-3909 | Deck ends aligned; stairs at deck ends | - | kept, layerCaps | ! kept | stairs: P | ALIGN_DECK_ENDS, STAIRS_AT_DECKS |
| 3911-4008 | Deck clearance: decks up, or ways under down; `meetDecks` #1 | - | kept, plateWays, plateEnds, lowKeys, bandAt | ! kept heights | P | DECK_CLEAR*, DECK_LOW* |
| 4009-4036 | Walks over the bay lifted onto piers and floats | OSM ways/relations | kept, ways, relations, wetAreas, seaLevel | ! kept heights | any city with a sea | - |
| 4037-4041 | Foot-bridge ends ramped down | - | kept | ! kept | option by P | - |
| 4042-4062 | Street tunnel bores | SR.deckZones | kept, groundAt, fineGround, zones(lidar), bandAt | ! kept heights/bore/cut; **dzRings, bores**, nearDz | no | UNDER_DECK_R |
| 4063-4095 | Lids over short underpasses | **BD TOPO WFS** (not caught: failure aborts the bake) | kept, seine, groundFine | ! kept (tunnel, cut, pieces, drops); module globals **lidSlabsOut, lidRoadIds, lidDeckIds** | P (band part: seine) | LIDS, LID_*, BAND_LIDS, BAND_BT_UNDERPASS, BAND_BT_UNDER_FRAC |
| 4096-4100 | Road mouths sunk | - | kept, nearDz | ! kept heights, drops | no | - |
| 4101-4133 | Short road underpasses (under 60 m) opened | - | kept | ! kept heights, deletes tunnel/layer | no | - |
| 4134-4162 | Roads ending on a footway at another level dropped | - | kept | ! kept drops | no | - |
| 4163-4177 | Edges conformed to modelled bridge decks; `meetDecks` #2 | public/landmarks/<region>/*.json; deck profiles in code (tools/deck-conform.ts REGION_DECKS: SF only) | kept, groundAt | ! kept heights/cut; **deckWork.undo** | SF today | - |
| 4178-4368 | Bores filled over, on both grids | - | kept (bore), StreetGrade of kept | ! fineGround, ! ground | no | - |
| 4369-4445 | Bridges over a cut put back at grade | - | kept, **preBridge**, lidDeckIds, fineGround | ! kept heights, deletes ramp (undoes 3865) | no | - |
| 4446-4465 | Cuts carved into both grids; model rebuild #2 | - | kept (cut), lidRoadIds | ! ground, ! fineGround, ! fineTiles, ! shipped | no | - |
| 4466-4516 | Paris rail levels; beds into the ground (rebuild #3); station shells dropped | SR.viaductStations | rails, sunkRails, buriedRails, kept, **buildings** (roofs), groundFine | ! rails replaced, ! buriedRails, ! fineGround, ! shipped, ! kept (dips straightened, bridges), ! buildings (removed); railDecks | P | - |
| 4517-4590 | Generic rails: sunk ones in cuttings, elevated ones raised, ends eased | - | rails, sunkRails, groundFine, groundAt | ! rails, ! rails[].heights | not P | - |
| 4591-4640 | Pont Neuf flat street; steps removed | SR.flatStreets | kept | ! kept heights/drops | regions.json (P) | - |
| 4641-4659 | Walks on a model's paved levels | SR.modelWalks | kept | ! kept heights/drops | regions.json (P) | - |
| 4660-4694 | Elevated walks (Coulee verte) and access to them | SR.elevatedWalks | kept, buildings, groundAt | ! kept heights/bridge/trail/ramp | regions.json (P) | - |
| 4695-4728 | POIs from OSM nodes | SR.shopDistricts | nodes | **pois** | zh names: SF | - |
| 4730-4757 | Landmark name plates and totems (at most 256) | - | named (sorted in place), kept | **landmarks** | no | - |
| 4759-4830 | Fringe massing outside the box | **Overpass fringeQuery** (warns, continues) | buildings ids, ext, spec.styles | **fringe** | no | - |
| 4832-4915 | Street furniture | **Overpass furnitureQuery** (warns, continues); PARIS_STANDS in code; public/landmarks manifests | nodes, ways, roundabouts, waterBodies | **furniture** | Paris street kinds: SR.pointFurniture | - |
| 4917-4919 | Mapped trees | - | nodes | **trees** | no | - |
| 4920-4978 | Park rules: park ways narrowed, furniture removed | src/city/park-roads.json (via roadFix), region park style | areas, kept, furniture | ! kept[i] REPLACED by new objects; ! furniture | region style | - |
| 4981-5007 | Kerb furniture moved onto the pavement | - | kept, furniture | ! furniture | no | - |
| 5009-5056 | Surface ways lifted out of the ground; `meetDecks` #3 | - | kept, shipped | ! kept points/heights | no | - |
| 5057-5109 | Duplicate foot ways dropped (on a street centreline; Paris: on tracks) | - | kept, rails | ! kept drops | tracks: P | - |
| 5111-5144 | Ride graph built for statistics only; start edge chosen | SR.ferryIslands | kept | **asEdges, covered, start** | no | - |
| 5152-5160 | Building audit trail written | - | audit | WRITES docs/<id>-archetypes.csv | no | - |
| 5162-5244 | Buildings finished: nested insets, public buildings, floating slabs, raised outlines grounded | APUR records (loaded in part 1) | buildings, recordOf, raisedOutlines | ! buildings (ring, style, noShops, partOf, minHeight) | public buildings: P | - |
| 5256-5294 | Deck zones: ground as authored levels; rebuild #4 | SR.deckZones (hand zones + Seine band) | G, datumRaw | **deckZones**; ! ground, fineGround, quayDetail.at/stepOf, shipped | regions.json (P) | DECK_ZONES, DZ_* |
| 5295-5301 | Survey pins, level plans, deck-zone routes | SR.surveyPins, levelPlans | kept, deckZones | ! kept heights and new edges | regions.json (P) | SURVEY_PINS, LEVEL_PLANS |
| 5302-5328 | Road bed: ground moved to the ways in the band; rebuild #5 | - | kept, deckZones | ! ground, fineGround, quayDetail.at, shipped | band zones | DZ_BED* |
| 5329-5351 | Lid trenches cut again; rebuild #6 | - | kept, lidRoadIds | ! same ground bundle | band | LID_RECUT |
| 5352-5354 | Rails to deck zones and BD TOPO; ramp flag off lid roads | tools/cache/bdtopo-* (via zones) | rails, kept, deckZones, shipped | ! rails heights; ! kept.ramp | P | - |
| 5355-5360 | Bike ramps laid EARLY when the band is on | src/city/bike-ramps.ts table | kept | ! kept push/remove | region table | MULTILEVEL |
| 5361-5420 | Multi-level pass: band heights solved, ground rebuilt from 1 m lidar; river holes dropped; rebuild #7 | **IGN lidar WMS** (tools/cache/ign-mnt), **Overpass bridgesQuery**, **BD TOPO walls** (the last two caught silently) | kept, rails, areas, lidSlabsOut, boatWays, seine | ! kept (splits, heights), ! areas[].holes, ! whole ground bundle; global **stepSkipRings** | seine (P) | MULTILEVEL, ML_* |
| 5422-5460 | Trench walls flagged on lid roads | - | kept, lidSlabsOut, lidRoadIds | ! kept trench/trenchTo | lids (P) | LID_WALL_REACH |
| 5461-5465 | Generic buildings capped under decks | public/landmarks manifests (claims) | buildings, kept, groundAt | ! buildings height | P + layerCaps | CAP_UNDER_DECKS |
| 5468 | Debug stop | - | - | process.exit | - | TRACE_ONLY |
| 5469-5494 | Step-wall generator (used at 5522) | - | shipped, kept, stepSkipRings | returns walls; off unless SW=1 | band | SW, SW_MIN_DROP |
| 5495-5500 | Trails through buildings closed | data/zones (loaded again) | kept, buildings | ! kept.trail | zone prop | - |
| 5501-5542 | **pkg assembled**; quay walls evaluated on the final ground; skyline; boats | elevation tiles (skyline base) | everything | **pkg** (edges = kept, buildings, areas, terrain.heights = ground: shared arrays); pkg.quayWalls, pkg.boats | walls: P; skyline: spec | DZ_WALL_* |
| 5543-5614 | Retaining walls; Paris park railings | **Overpass wallsQuery, fencesQuery** (warn) | areas | pkg.walls | railings: P | - |
| 5615-5640 | Gardens and tree rows | **Overpass gardenPartsQuery** (warn); plans in tools/gardens/*.ts | pkg.edges, pkg.areas | pkg.garden; **gardenRows, gardenClears** | P | - |
| 5641-5702 | Bridge outlines + lid slabs; buildings on bridges removed; footways on rail bridges levelled | **Overpass bridgesQuery** (warn); RAIL_DECKS in code | pkg.edges, lidSlabsOut, rails, groundFine | pkg.bridges; ! pkg.buildings (new array); ! kept foot heights | removals, levelling: P | - |
| 5703-5791 | All trees planted | **DataSF register** (tools/cache; warn, falls back to invented rows); data/trees/<id>.json; data/zones | pkg, plantZones, gardenRows, gardenClears | ! pkg.trees; **pkg.plantings** | register: spec.streetTrees; cap doubled: P | - |
| 5792-5796 | Bike ramps laid LATE when the band is off | bike-ramps.ts | pkg.edges | ! pkg.edges | region table | MULTILEVEL |
| 5797-5822 | Quay-wall pieces crossed by a road removed | - | pkg.edges | ! pkg.quayWalls | P | - |
| 5823-5838 | Bake id; package written | Date, random | pkg | WRITES package.json | no | - |
| 5839-5870 | Survey mistakes flattened AFTER the package is written; rebuild #8 | SURVEY_MISTAKES (one balloon, in code) | shipped | ! fineGround, quayDetail.at, shipped | needs quayDetail (P) | - |
| 5871-5880 | Tiles, ride graphs, undo, bake id, old layout, far massing, audit stage 3 | see writers | pkg, shipped, zones, datumRaw | WRITES everything shipped | no | argv --no-farmass, --no-audit |

## main(): modes (6454-6690)

| Mode | Lines | Reads | Does | Writes |
|---|---|---|---|---|
| full (default) | 6651-6679 | - | `bake()` for each city in one process, then landmark-where, then the city menu | below |
| --rides | 6464-6562 | private package.json (assertFresh), zones, regions.json | Re-applies trails, foot-bridge links, elevated walks, bike ramps, survey pins, level plans, and deck-zone routes (skipped when band + multilevel are on) | package.json; v2 tiles of moved ways and ramps; ride-*.json; map-v3 (only if ramps or pins moved); new bake id |
| --decks | 6564-6607 | package.json, decks-undo.json | Undoes the last deck conform, ramps foot-bridge ends, conforms again | decks-undo.json, package.json, touched v2 tiles, ride-*.json, then map-v3 |
| --replant | 6610-6649 | package.json | Trees only. Declared STALE: exits unless --replant-anyway | package.json, v2 tiles (no v3) |

The patch modes are hand-kept subsets of the full order. --rides skips the ground, zone walls and laid routes. --decks skips carving, the final lift and `meetDecks`. In --rides, opened or closed trails reach the package and ride graphs, but the v2 and v3 tiles are not rewritten for them.

## Files written

| File | Writer | When |
|---|---|---|
| docs/<id>-archetypes.csv (gitignored) | bake 5156 | mid-bake, also under TRACE_ONLY despite its "nothing written" comment |
| tools/cache/bake/<id>/package.json | bake 5836; --rides 6537; --decks 6587; --replant 6644 | before survey mistakes |
| tools/cache/bake/<id>/tiles/*.json, index.json, terrain.bin | writeTiles 7027 (clears tiles/ first) | patched in place by --rides and --decks |
| public/cities/<id>/v3/<tx>_<ty>.json, terrain.bin, index.json | tools/v3-writer.ts writeV3, from writeTiles or tools/map-v3.ts | old tiles deleted first, index last |
| public/cities/<id>/v3/ride-bike.json, ride-run.json | writeRides 7110 | after v3 |
| tools/cache/bake/<id>/decks-undo.json | bake 5873; --decks 6586 | only where decks are declared |
| tools/cache/bake/<id>/bake.json and `bake` in v3/index.json | recordBake (tools/bake-files.ts) | after rides |
| public/cities/<id>/v3/farmass.bin | tools/far-massing.ts (child process, reads v3) | after recordBake; failure only warns |
| public/landmarks/<region>.where.json (**in git**) | tools/landmark-where.ts (child process, reads v3) | end of main |
| src/cities.json (in the source tree, committed) | main 6677 | end of main, from every live city baked on this machine |
| public/cities/<id>/v3/river.json | tools/river.ts, a separate manual tool | NOT made or invalidated by the bake: an old one survives a rebake |
| tools/cache/* downloads | overpass, bdtopo-zones, ign-lidar, terrarium, sf-trees | on a cache miss |
| old public/cities/<id>/ layout | dropOldLayout 7100 deletes it | after recordBake |

## 1. Variables mutated by many phases

- **kept / pkg.edges, heights** (in order): 3239 levelling; 3334 junctions; 3618 plates; 3766 overpasses; 3865 bridges; 3873 Defense decks; 3895 walkways; 3902 ends and stairs; 3914 clearance; 4010 piers; 4038 foot ends; 4044 bores; 4064 lids; 4097 mouths; 4110 underpasses; 4170 deck conform; 4380 at grade over cuts; 4480 Paris rails; 4599 flat streets; 4642 model walks; 4660 elevated walks; 5020 lift; 5295 pins; 5297 plans; 5300 zone routes; 5360 ramps; 5400 multilevel; 5699 foot on rail bridges; 5794 late ramps. About 28 writers, plus `meetDecks` three times (4004, 4175, 5053).
- **kept, membership** (split, dropped or added): 3594, 3854, 4064-4099, 4159, 4638, 4656, 5095, 5106, 5300, 5360, 5400, 5794. Other fields: paint 3526, walk/width 3588, ramp 3869, park restyle 4950, trench 5450, trail 5498.
- **Ground bundle**: 3188 bridge ends; 4367 fill; 4446 carve; 4480 rail beds; 5267 deck zones; 5302 road bed; 5331 lid recut; 5405 multilevel; 5856 survey mistakes. `shipped` is built 8 times: 3198, 4456, 4489, 5285, 5319, 5341, 5413, 5862. `quayDetail.at` is wrapped by 5 successive closures (5269, 5318, 5340, 5412, 5861), so it cannot be saved as data today; it must be sampled to a grid first.
- **buildings**: 4509 station shells; 5163 insets; 5171 public; 5190 slabs; 5229 grounded; 5463 capped; 5686 on bridges.
- **rails**: 3211, 4480 or 4517, 5352, 5353 (multilevel is also handed rails). **areas**: 3503 level; 3526 brick; 3531-3581 zone covers; 5385 holes. **furniture**: 4833, 4905, 4975, 5003. **trees/plantings**: 5728, 5753, 5786, 5790.

## 2. Backward dependencies and passes run twice

- **Ground <-> streets is a loop.** Streets are levelled from the ground (3239), then fill, carve, rail beds, road bed and multilevel reshape the ground from the streets, then streets are lifted to the ground again (5020). A clean split needs "natural ground" -> "street solve" -> "ground conformed to streets" as three artifacts.
- Bridges are lifted (3865) before cuts are known (4044-4170); 4369 undoes some of it using `preBridge`.
- In the band, early inference passes are skipped or later overwritten by deck zones and multilevel. The general rule and the authored answer both exist, and order decides which wins.
- `meetDecks` runs three times because later passes break the joins.
- Lid trenches are cut twice (4446, 5331), since zones refill them. The lid slab's level is also worked out again at 5659.
- Bike ramps have two positions (5360 or 5794) depending on the band. In the late position, trees have already been cleared from under decks without knowing the ramps.
- Water levels are computed twice, on different ground: 3505 (for bridges, before most ground edits) and 7032 (for tiles, after). They can disagree.
- Rail levelling needs building roofs (4498), and station shells then remove buildings. Capping under decks needs final edge heights.
- The park restyle (4920) changes widths AFTER levelling, plates and carving used the old widths.
- Survey mistakes (5839) logically belong to the terrain source stage, but run last, because later passes read the balloon back in from the detail grid.
- package.json is written before the survey-mistake edit. That edit touches only fineGround and quayDetail, so the package's coarse grid still agrees; the tiles have ground the package never had.
- Ride graph: built at 5111 only for stats and the start edge, then properly in writeRides from the coarse grid only (`Terrain(pkg.terrain)`), not `shipped`. The start edge is chosen before zones and multilevel split edges.
- bridgesQuery is asked three times (565, 5366, 5644); zones are loaded six times (951, 2036, 2167, 2507, 2661, 5498).

## 3. Non-deterministic or environment-dependent

- `newBakeId` uses time and Math.random (tools/bake-files.ts); `pkg.baked` is today's date (5537); bake.json has a timestamp. Identical inputs therefore give different bytes.
- **Live network on any cache miss**, no pinned version or date: Overpass, BD TOPO WFS, IGN lidar WMS, terrarium S3, DataSF. No expiry either, so an old machine and a new one use different vintages; one city can mix vintages between chunks.
- The Overpass cache is keyed by query text. On a miss, a local .osm.pbf under tools/cache/osm is used if present and `osmium` is installed, otherwise the public servers. The source therefore depends on the machine.
- **Failure means less data and exit code 0**: fringe 4778/4792, furniture 4837, walls 5551, fences 5568, garden parts 5623, bridge outlines 5644, street trees 5717 (falls back to invented trees), Defense decks 3877, far massing. Fully silent: bridge rings 5366, BD TOPO walls 5373. A missing lidar tile only warns and reads as a hole.
- Opposite policy in one place: BD TOPO at 4080 is not caught and kills the bake.
- Optional files checked by existence: data/defense-walkways.json, data/trees/<id>.json, data/zones/*.json, landmark manifests.
- **Module globals leak between cities baked in one run**: lidSlabsOut (64), stepSkipRings (66), lidRoadIds and lidDeckIds (tools/tunnels.ts 692-694) are never cleared. `npm run bake -- a b` can give b the lid slabs of a (consumed at 5430 and 5674).
- far-massing loads tiles with 16 parallel workers and adds buildings in completion order, so farmass.bin is probably not byte-stable (inferred, not tested).
- Synthetic ids come from counters: edges max+1 (3823, tools/multilevel.ts 698), nodes from 8e14, rails from 9e11. Any upstream OSM change or inserted step can renumber them. GAP_NODE_BASE (tunnels), ML_GAP0 (multilevel) and LID_SLAB_ID0 all start at 9e14, in what look like different id spaces; not checked for collisions.
- About 90 environment variables are read by bake.ts and seven of its modules (some only debug or lock). Most can change the output, and the values used are not recorded in it.
- No Math.random was found in the planting, garden or ride modules searched.

## 4. Reads of previous outputs, and side writes

- A full `bake()` does not read its own old package or tiles in this half. The children do: far-massing and landmark-where read public/cities/<id>/v3; audit stage 3 reads the private v2 tiles.
- main reads package.json of EVERY live baked city to write src/cities.json, so its content depends on what is baked on that machine.
- **landmark-where writes one file per REGION, for any city.** Baking a test area such as cite-mini rewrites the git-tracked public/landmarks/paris.where.json from that small area, so most Paris landmarks drop out of it.
- --rides and --decks read and patch their own output, so results depend on the history of runs (decks-undo.json exists to undo that for decks).
- **Crash window**: package.json is replaced at 5836, before v3/index.json and bake.json. If the bake dies between them, both old numbers still match, and `assertFresh` accepts the new package beside old tiles.
- Audit stage 3 runs after everything shipped is replaced. On failure it exits 1, leaving the new files in place and skipping landmark-where, src/cities.json and the remaining cities.
- river.json is not refreshed by a bake.

## 5. Natural cut points (smallest live set first)

1. **5823, pkg complete.** Live: pkg, shipped, zones, datumRaw, riverDrop, deckWork.undo. Best first cut: the writers, rides, far massing and audit become separate steps. Move survey mistakes before it.
2. **5501, before pkg.** Everything 3D is final apart from three small edits (5699, 5794, 5810). Live: kept, buildings, areas, rails, ground bundle, waterBodies, lids, deckZones and quayWallsOf (closures), plus the finished lists.
3. **Independent leaf steps**, liftable almost at once: POIs 4695; fringe 4759 (needs building ids); furniture 4832-5007 (needs kept in 2D, parks, water); walls and railings 5543; gardens 5615; bridge outlines 5641 (minus the lids); trees 5703-5791 (needs edges in 2D, buildings, areas). Neither the planting nor the garden module reads terrain, so a pure height change need not re-run them.
4. **4695, end of the first 3D street solve.** Live: kept, rails, buildings, areas, ground bundle, waterBodies, layerCaps, lid sets, deckWork. 4695-5007 is the block of 2D content sitting in the middle of 3D work; moved out, 3130-4694 and 5009-5500 join into one "levels" stage.
5. **3198, natural ground finished.** Live: kept in 2D, areas, buildings, rails, ground bundle, zones, structMask, lowKeys. The proper border between terrain and streets, once bridge ends (3136) move into the street stage.
6. **Bad places to cut**: 3599-4466. plateWays, preBridge, lid sets, bores and cuts are all live, some held by object identity. Treat as one step first, split later.
7. **Paris authored levels, 5256-5460**, is a coherent region-only step: (kept, rails, areas, ground bundle, lids) in, the same out. It is the natural model for a city-specific step, once `quayDetail.at` is a sampled grid and the lid sets are passed as data.
