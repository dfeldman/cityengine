# bake() map, part 1: tools/bake.ts lines 488-3135 (worktree port-traced)

Read in full: 488-3135. Uses after 3135 were found by grep only (marked "later"), so treat them as leads, not a full list.
"wet" = inside water. MUT = changes something an earlier phase made. `region.json` = src/city/regions.json through `region()`.
All Overpass queries go: tools/cache/overpass-<sha1 of query>.json, else a cut of tools/cache/osm/*.pbf (osmium), else network.

## A. Phases in source order

| Lines | What | External inputs | Reads (memory) | Creates / MUTATES | City-specific? | Flags |
|---|---|---|---|---|---|---|
| 489-492 | Audit stage 1: manifests only; child process; exits the whole bake on failure | public/landmarks/<region>.json + <region>/*.json, docs/bake-audit-baseline.json, src/render landmark registry | spec | none | skipped if `spec.test` | --no-audit |
| 493-512 | Fetch OSM: cityQuery over the detail box and regions, wideQuery over the whole box, dedupe by id | Overpass x2 | spec | `ways`, `nodes`, `relations`, `copyright`, `timestamp`, `wholeBox` | `spec.wide === false` | OVERPASS_URL, OVERPASS_NO_RETRY, SR_NO_LOCAL_OSM |
| 513-532 | Public stairways: OSM + the region's own | Overpass stepsQuery; region.json `stairways` | ways | MUT `ways` (push; synthetic ids -(900000+k)) | data only | |
| 533-540 | Campus grounds | Overpass campusQuery | none | `campusWays` | no | |
| 541-550 | Authored ways (Bay Bridge bikeway, Pier 39, Tea Garden loop, UNESCO) snapped on OSM nodes | hard-coded REGION_WAYS (deck-conform.ts, src/city/sf/*, paris/unesco-trails); placement from public/landmarks/<region>/*.json | ways | `authored` (.y heights by node), MUT `ways` | table by region | |
| 552-581 | Projection; Seine band or BD TOPO deck zones; the effective region config | BD TOPO WFS cache (surface_hydrographique, troncon_de_route, troncon_de_voie_ferree); Overpass bridgesQuery; region.json `deckZones`, `bandExclude`, `riverLevel` | ways | `proj`, `seine`, `bandAt`, `bandAny`, `streetRegion` (region config with deckZones REPLACED by computed ones) | `bandOn`: region has `riverLevel` (Paris) | BDTOPO_BAND, BDTOPO_ZONES, BAND_EXCLUDE_PAD |
| 582-613 | Drop car-park aisles; strip bridge/layer tags from `atGrade` ways | region.json `atGrade` | ways | `streets` (same objects as ways); MUT `ways[].tags` | data only | |
| 614-616 | Join near-miss path ends (gaps.ts) | none | streets, proj | MUT way `nodes` + `geometry` in place (so also `ways`); synthetic high node ids | no | |
| 617-631 | Select railways | none | ways | `railways` | Paris also keeps `disused` | |
| 632-669 | Roundabouts from junction rings | none | ways, proj | `roundabouts` | no | |
| 670-744 | Filters: outlines, parts, boats, infrastructure; relation parts | Overpass partRelationsQuery; landmark manifests (`landmarkClaims`) | ways | `shipModels`, `boatWays`, `outlines`, `parts` | no | |
| 745-862 | Which outlines their parts replace; podium caps and raised outlines; relations likewise | none | outlines, parts, relations | `superseded`, `ownerOf`, `relOwnerOf`, `raiseTo`, `capTo`, `buildingWays` | no | |
| 864-942 | Split streets at shared nodes; width, pavement, surface | hard-coded width/surface tables (337-425) | streets, authored.y, streetRegion | `edges`; ids = running counter; private `_way`, `_y` | `streetWidth`, `roadPaint` | CLOSED_FOOT_BRIDGES |
| 944-974 | Trail zones and foot bridges opened to bikes; largest connected component; ferry islands | data/zones/<region>.json + <id>.json; region.json `rideFootBridges`, `ferryIslands` | edges | MUT `edges[].trail`; `kept` (subset, SAME objects as edges) | data only | |
| 983-984 | SIDE JOB: extruded sign lettering, runs Blender | tools/signgen/signs.json, gen.py, Blender on PATH | spec.id | writes public/models/signs/*.glb; nothing in memory | list by city | |
| 986-1013 | Records index: age, use, height, materials | SF: data.sf.gov rolls (cache/sf-rolls-*). Paris: APUR (cache/apur), BD TOPO buildings (cache/bdtopo) | spec | `classify`, `recordOf` | hard `if` on region id | |
| 1014-1086 | Missing storeys: neighbour grid + record heights | hard-coded HEIGHT_FIXES by OSM id (line 17); region.json `levelInference`, `defaultLevels` | outlines, parts, relations, recordOf | `withLevels()`, neighbour `grid`, `inferredCount` | Paris storey rule 1055, 1075; SF `fidi` rule 1079 | |
| 1088-1283 | Way buildings: style, height, roof, footprint form, campus dressing, name plates | spec.styles, spec.ringForms, classifier tables in src/city/{sf,paris} | buildingWays, ownerOf, superseded, raiseTo, capTo, campusWays, recordOf | `buildings`, `named`, `audit`, `raisedOutlines`, `formOf`, `formed` | classifier by region; Paris roof material 1268 | |
| 1284-1292 | Hand street widths; fit streets between buildings; Paris parking lanes | region.json `streetWidths` | kept, buildings | MUT `kept[].width`, `.walk` | `streetWidth`, `roadPaint` | |
| 1294-1331 | Areas from ways: green, water, squares, sand; buried water | Overpass squaresQuery, sandQuery; data/water/<spec.id>.json | ways, relations | `areaWays`, `areaRels`, `areas`, `buried` | `courtSports` data | |
| 1332-1399 | Sports courts, playgrounds | region.json `courtSports`; hard-coded CLAY_PITCHES (line 22) | areaWays | `sportsCourts` | data only | |
| 1400-1438 | Coastline to sea polygons; only LOGS "FAILED BAKE", does not stop | none | ways, wholeBox | MUT `areas` | no | COASTLINE_DEBUG |
| 1439-1483 | Hand-paved squares; wharf aprons | region.json `pavedSquares`, `wharfAprons` | areas (water), `edges` (all, not kept), widths | MUT `areas` | data only | |
| 1484-1551 | Relations: buildings (second copy of the styling path) AND areas | none | areaRels, superseded, recordOf, withLevels, classify | MUT `buildings`, `areas`, `named` | via classifier | |
| 1561-1598 | Buildings on water and tiny buildings to plain boxes | none | areas, buildings | MUT `buildings[].style/roof/roofHeight/noShops` | no gate: runs for every city | |
| 1599-1654 | Paris buildings OSM lacks | cache/apur rings; landmark manifests (claims and spots) | buildings, ways | MUT `buildings` (ids 2e12 + index*2) | `region === 'paris'` | |
| 1655-1661 | Skillion roofs lowered to the eaves; level report | none | buildings | MUT `buildings[].height` | Paris | |
| 1663-1678 | Audit stage 2: landmark ids exist | as stage 1 | buildings | writes $TMPDIR/bake-ids-<id>.json | skipped if test | --no-audit |
| 1680-1723 | Untagged passages under buildings | none | buildings, kept | MUT `kept[].passage` | no | |
| 1725-1771 | Rail records | none | railways | `rails`, `sunkRails`, `buriedRails` | Paris uses `parisRailRecord` | |
| 1773-1918 | Terrain sampled: coarse 20 m (z12), fine 4 m (z15); NODATA repair | AWS terrarium tiles (cache/tiles) | spec, proj ONLY | `elevation`, `heights`, `fine`, all grid constants | no | TERRAIN_TILES_URL |
| 1919-1956 | IGN lidar laid over both grids | IGN WMS MNT (cache/ign-mnt) | spec, grids | MUT `fine`, `heights`; `lidarPosts` | Paris | |
| 1957-2029 | Water masks; bare-earth opening | none | areas (water), heights, fine | `wetMask`, `wetIndex`, `fineWet`, `ground`, `fineGround` | no | |
| 2030-2052 | Raw relief zones | data/zones | fine, fineWet | MUT `fineGround` | zone `relief: raw` | |
| 2053-2157 | Lidar branch: bridge decks removed, structure mask, class blur, building bumps removed | hard-coded SURVEY_MISTAKES (484) | kept (bridge/tunnel, width), buildings | MUT `fine` (deckOff), `fineGround`; `structMask` | when lidarPosts (Paris) | |
| 2158-2203 | SF lidar for zones | tools/cache/lidar/dtm-<id>.json, made BY HAND by tools/lidar/dtm.py | fineGround, fineWet | MUT `fineGround` | zone `lidar` | |
| 2204-2247 | Hand-levelled grounds | region.json `levelGrounds` | fineGround | MUT `fineGround` | data only | |
| 2248-2348 | Lower-quay shelf | region.json `lowerQuays` | kept (name `Quai `), wetIndex, bandAt | MUT `fineGround`; `shelfPosts` | by French street name | |
| 2349-2406 | Pond beds | none | areas, fineGround | MUT `fineGround` | no | |
| 2407-2466 | River beds -3 m (lidar); sea bed flattened | none | lidarPosts, masks, areas (sea) | MUT `fineGround`, `ground`; `shoreRaw` | lidar / sea present | |
| 2467-2477 | Datum: both grids made relative to the start point | spec.datum | fineGround at 0,0 | `datum`, `datumRaw`; MUT both grids | no | |
| 2478-2499 | La Defense slab raised | BD TOPO roads | datumRaw | MUT `fineGround`, `ground` | Paris + `footBridgeLayers` | DALLE_BT |
| 2500-2535 | Zone decks (piers) | data/zones `deck` | datumRaw | MUT `fineGround` | data only | |
| 2536-2596 | Coarse averaged down from fine; throws on a frame mismatch | none | fineGround | MUT `ground` | no | |
| 2597-2636 | Sea level; terrain package headers | none | shoreRaw, datumRaw, ground | `seaLevel`, `terrain` (holds `ground` BY REFERENCE), `terrainFine` (header only) | no | |
| 2638-2695 | Which tiles ship 4 m ground | data/zones `terrain: fine` | rails, sunkRails, shelfPosts | `zones`, `blockTiles`, `fineTiles` | rails and quays: Paris | |
| 2696-3128 | Quay detail: fake lower quay (default) or 1 m lidar; wall builder kept as a closure | IGN WMS at 1024 px (cache/ign-mnt *@1024) only if QD_MODE=lidar | areas (river), kept, boatWays, buildings, fineGround, wetIndex, datumRaw | MUT `fineTiles`; `quayDetail` (closure), `lowKeys`, `quayWallsOf` (closure, called at 5508) | Paris; French street names | QD_STEP, QD_MODE |
| 3129-3135 | Header comment of the next phase (bridge ends laid, code 3136-3197) | | | later: MUT `fineGround`, `fineTiles` | Paris + riverLevel | BRIDGE_ENDS, BE_SLOPE |

## B. Answers

### 1. Variables written by many phases, writers in order
- `ways` (raw OSM): 507 made, 523 + 527 stairs, 549 authored, 610 tags deleted, 615 nodes/geometry spliced by joinNearMisses. No clean copy survives.
- `edges` / `kept`: 868-934 made, 958 + 963 `trail`, 969 `kept`, 1287 / 1291 / 1292 width and walk, 1720 `passage`. `kept` shares objects with `edges`.
  Later: list rebuilt or spliced at 3594, 3854, 4094/4099, 4159, 4638, 4656, 5095, 5106; heights written by many passes there.
- `buildings`: 1252 ways, 1522 relations, 1574 on water, 1591 tiny, 1649 APUR, 1660 roof height.
  Later: 4509 station shells removed, 5163 nested insets, about 5175 public buildings redressed, 5698 those on bridges removed.
- `areas`: 1330 ways, 1404 sea, 1443 squares, 1477 aprons, 1545 relations. Later: 3578 push. (Order in the list appears to be paint order: comment at 1446.)
- `fine` (survey): 1883, 1911 NODATA, 1940 lidar, 2073 bridge decks removed.
- `fineGround`: 2029, 2046 raw zones, 2153 lidar relief, 2199 SF lidar, 2242 levelGrounds, 2343 quay shelf, 2399 ponds, 2418 river, 2462 sea,
  2477 datum, 2495 La Defense, 2529/2531 decks = 12 writers here. Later: 3188 bridge ends, 4367-area bores, 4464-area cuts, 4486 rail, 5293 deck zones, about 5421 multi-level, 5856.
- `ground` (coarse): 2015, 2457 sea, 2476 datum, 2496 La Defense, 2564 rewritten from fine. The 2564 pass runs ONCE; later fine edits must patch coarse by hand.
- `fineTiles`: 2674 zones, 2687 rails, 2692 shelf, 2731 quays. Later: 3193, 4453.
- `named`: 1121, 1279, 1531.

### 2. Backward dependencies and doubled passes
- Roads <-> buildings: buildings are styled first (1155), then street widths need building walls (1291-1292), then passages need all buildings (1686).
- Buildings are finished in two halves with areas between: ways 1155-1280, relations 1488-1548. The styling code exists twice (1160-1216 and 1502-1530) and differs: the relation copy has no campus, big-non-home, form or audit steps.
- Buildings need water (1568) and landmark manifests (707, 730, 1159, 1617-1619): the manifest is an INPUT to the base building layer, not just an overlay. So "add a landmark" can change it.
- Ground needs roads (deckOff 2073, structMask 2076, shelf 2277, quays 2723/2903) and building footprints (2103, 2803); road heights later need ground. The cycle breaks only if road PLAN (line, width, bridge flags) is a separate product from road HEIGHTS.
- `quayWallsOf` (2987) is defined here but reads final `e.heights`, so it belongs after the last height pass (called 5508).
- `quayDetail.at` / `fakeAt` (2970, 3112) read `fineGround` lazily and so see later edits (3188 on), while `lowSegs`, `lvl` and `streetAt` were frozen from the ground at 2903-2967. Same function, two versions of the ground. A split must choose one.
- Tile shipping choice (2661-2731) sits before later ground edits that add more fine tiles (3193, 4453).
- `streetRegion` (576) is config with computed data mixed in; later code cannot tell authored zones from derived ones.
- Repeats: `loadZones` parsed at 951, 2036, 2167, 2507, 2661 (later 5498); bridgesQuery at 565 and again for outlines; `landmarkClaims` at 707 and 1617; four water masks or indexes (1979, 1987 brute force, 2003, 2716).
- 2478-2499 lifts the coarse grid, then 2564 overwrites it wherever fine exists: the coarse lift only matters outside the fine grid.

### 3. Non-deterministic or environment-dependent
No Date in any output, and no Math.random found, in this range (Date.now at 558/571 is a log timer; `baked:` date is later, 5538). The risks:
- (a) Failure turned into LESS DATA with only a warning: steps 517, campuses 536, band exclusions 565 (no warning at all), part relations 736, SF rolls 997, APUR 1002, BD TOPO buildings 1005, squares 1295, sand 1300, APUR rings 1600, La Defense 2482 (no warning at all).
- (b) IGN lidar tile (ign-lidar.ts ~76): after 5 tries returns null; that square silently keeps terrarium heights; not cached, so the next bake differs.
- (c) sf-parcels.ts 38-55: after 4 failed tries the page counts as empty, the loop ends, and the SHORT list is written to the cache. A bad download becomes permanent and silent. Real bug.
- (d) paris-bdtopo.ts: a failed refetch falls back to the old page format.
- (e) Overpass answer depends on what is there: cache file, else whichever pbf is the smallest that covers the box (osm-local.ts 98), else one of 3 servers. Chunks can be from different days; the stamp kept is only the newest (`timestamp`). Changing query TEXT is what invalidates the cache.
- (f) SF lidar file missing (2168): a log line, then smoothed terrain.
- (g) Blender missing (984): signs skipped with a log line; GLB present = never rebuilt, even if signs.json changed.
- (h) data/water and dtm files are keyed by `spec.id`, not region: a test area does not get its parent city's (dtm-jtg-mini exists separately; no jtg-mini water file).
- (i) Unstable ids: edge id is a counter (869, 898), so one new OSM way renumbers every later edge; APUR ids are the row index (1642); stairs use list position (526). Bad for change detection, diffs and partial re-bakes.
- (j) Async order: ign-lidar fills a Map in completion order, but it is read by key, so harmless. No order effect found.
- (k) Start point sets the datum (2474): changing the fine ground near 0,0 shifts EVERY height in the city, unless spec.datum is set. A local terrain tweak there is a global change.
- (l) Env flags are read all over at module load and I saw none of them recorded for this range; tuning constants (LQ_*, QW_*, QD_*) are in code.

### 4. Previous outputs read, side writes
- Reads of public/cities or tools/cache/bake: none in this range by bake() itself (only audit stage 3, run later, reads tools/cache/bake).
- Side writes: public/models/signs/*.glb (984); $TMPDIR/bake-ids-<id>.json (1675); download caches under tools/cache (a symlink to the MAIN checkout, shared by all worktrees); tools/cache/bake.lock (import of bake-lock.ts).
- `audit` rows made here are written later to docs/<id>-archetypes.csv (5156): a bake writes a tracked-docs folder.
- process.exit(1) from inside auditStage.

### 5. Natural cut points (smallest live set first)
1. Line 1956, terrain survey: needs only spec + downloads. Out: `fine`, `heights`, `lidarPosts`, grid header. The cleanest step in the file; can run in parallel with everything above it.
2. Line 551, merged OSM: out: ways, nodes, relations, campusWays, authored.y, attribution. The later Overpass queries (565, 736, 1295, 1300 here; walls, fences, furniture and more after 3135) could move into this fetch step.
3. Line 2636, ground ("ground v1"): in: road plan, building footprints, water areas, zones, region config. Out: `fineGround`, `ground`, `datumRaw`, `seaLevel`, `structMask`, `shelfPosts` (+ `wetIndex`, rebuildable from areas). `lidarPosts`, `fineWet`, `wetMask`, `fine` have no use found after 3135.
4. Line 1723 / 1771, "plan view" of the city: kept, buildings, areas, rails (3 lists), boatWays, buried, named, raisedOutlines, roundabouts, sportsCourts, audit, plus raw ways/nodes/relations still wanted later (4012, 4018, 4712, 4895, 4917). Everything before it is 2D; everything after is heights.
5. Line 862, building claims: outlines, parts, superseded, owners, caps: in = OSM + manifests only. None of these found used after 1283-1660 except via `buildings`.
6. Line 942, road graph before widths: in = OSM + region config.
Bad places to cut: 1283-1551 (buildings and areas interleaved) and 2696-3128 (closures over about 15 locals).

Suggested order without the interleaving:
fetch -> OSM normalise (stairs, authored, joins, atGrade) -> {road plan | areas + water | building claims | rails | records} -> building styling (ways and relations in ONE path) -> widths + passages -> ground v1 (with the separate terrain survey) -> heights, structures and quay walls.
