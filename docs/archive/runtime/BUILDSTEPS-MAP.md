# City.buildSteps -> C++ port plan (2026-12-13, read-only mapping of src/render/city.ts)

`private *buildSteps(k, meshes)` = city.ts 3889-7097 (3,209 lines, ONE tile = one call; ~50 `yield` pauses, which the native port can drop or keep as time slices).
Output: `meshes: Mesh[]` pushed into `this.tiles.set(k, {meshes, layers})`. Everything else (trees `plants.ts`, signs, quays, bridge-structures, passages, arcades, terraces, ... ) is a separate `TileLayer` added by `city.addLayer` in game.ts:978-1109 and is NOT in buildSteps (see job J10).

## 1. Per-tile output organisation
Render groups (city.ts:323): `base 0, areas 1 (= corridor 1), road 2, walk 3 (= building 3 numerically; GROUP.building is 3)`. Babylon clears depth between groups; order inside a group = creation order (no layer writes depth).
Meshes named (group): `road:<ground>:k` (0, roadMaterial, + stencil mark) | `lidtop:*` (0 + clones) | `corridor:k`, `trail:<page>:k` (1) | `areas:k`, `areas:sand:k`, `areas:<surface>:k` (1; facadeMaterial brutalist 'ground', depth-write off) | `water:k` (1, waterMaterial) | `road:<surface>:k` (2, groundLayerMaterial 'carriage') + depth-only clone `ground:occluder:road:k` (3, y-0.12) + `ground:occluder:drop:*` (3 and clones in 1,2) | `markings:k` (2, cartoonStatic, y+0.06) | `courts:k`/`courtGlass:k` (2/3) | `walks:k` (3, facade 'pavement') | `shadow:k`, `shadow:soft:k` (3) | `flatroad:<surface>:k` (3), `lidroad:*` (2) | `retaining:k`, `decks:k`, `street:k` (furniture, cartoonStatic), `lampglow:k`, `affiches:k`, `ivy:k`, `b:<style>:k` (all 3).
Per tile that is ~25-40 draw calls on the web; the native side should merge by (material, renderGroup): the cartoonStatic users alone (markings 2, retaining, decks, street, ivy, lidtop) collapse to 2 meshes. Keep `markings` separate only if the y+0.06 / group-2 depth rule is kept as render priority. Section-level `this.off` flags (`roads walks areas water furniture buildings bridges courts`) let a golden harness enable one section at a time.
Mesh finalisation per builder is always: [subdivideSteps if stepK<2] -> refineAtWallsSteps -> terrain.drapeSteps (raw for areas/trails) -> liftOnLids -> dropSteep -> toVertexData + material. Furniture: `drapeRigid` (ported). Final pass: clearCachedData (Babylon-only).
Mesh builders by variable: `areas, sandOut, pagedOut(Map surface), walks, markings, corridor, trails(Map page), shadows, shadowSkirts, roads(Map surface; ground = base), water, furniture, courts/courtGlass, walls(retaining), decks, ivy, byStyle(Map)`; lampSink via `LAMP_SINK`.

## 2. Sections in order (yield labels in quotes)
| # | Lines | Builds | Builders -> mesh/group | External modules (TS lines) [ported?] | City state | Babylon-only |
|---|---|---|---|---|---|---|
| S0 | 3889-3983 | prologue: coverEdges, decksNear, lightsIn->lit set, junction `pads` list, `streets` index (3x3 tiles), groundEdges (not raised, not on model level), `seamIds`/`seamClip`, builder declarations | all builders | frontage.ts 112 [yes], clip-mesh.ts 51 [no], tiles.ts 392 [yes], shadows.ts 656 (softShadowMaterial only) | R: edgesIn nodesIn nodes raisedIds pointsIn region; W: lit litTiles streets awningStreets nearEdges | softShadowMaterial |
| S1 | 3984-4046 | base plane under the tile, 4x4 cells, fine cells where raw ground is non-planar (Alcatraz) | `roads[ground]` | bridges.ts `deck` (flag) | R: terrain.rawHeightAt, pkg.ground | - |
| S2 | 4047-4172 | areas (parks, paved, sand, water, plazas, formal gardens, paveGround, revetment band), ordered layers, plaza/grass uvs | areas, sandOut, pagedOut, water | buildings.ts caps [yes], garden.ts 844 (inGardenRing/tint), shore.ts 270, grass-glsl 379 [codes yes], plaza-glsl 136 [yes] | R: areasIn pavedGrounds revetments() shoreIndex gardenTiles terrain.stepIn | - |
| S3 | 4173-4239 | revetment (rip-rap) + busway scan | areas | shore.ts revetmentBand | R: revetments() | - |
| S4 'ground edges' | 4240-4407 | per ground edge: carriageway surfaces, pavements (quadStrip), kerbs (kerbStrip), zebras, bus lanes, red bands, brick streets, trails, dashed pavement lines | roads(Map), walks, trails, corridor, markings | road-material.ts 1037 (consts: trailDetail/trailPad), models.ts `box` | R: kerbBays, kerbTest, widestNear, lidUnder, cutback, region.brickStreets, onModelLevel; seamClip | - |
| S5 'pads' (first) | 4408-4463 | junction hulls (`junctionHull`, capPolygon) per node | roads, walks | models.ts box | R: nodes, nodesIn, cutback | - |
| S6 'ground edges 2' | 4464-4573 | markings per edge: centre/lane/edge lines, dashedLine, zigzags, bus words, stop bars, Paris damiers | markings | (all in city_helpers) | R: region.roadPaint, busStops, tramsIn | - |
| S7 | 4574-4682 | quay-wall foot paving, lid tops (`lidtop`), corridor mesh, trails mesh | walks/roads, corridor, trails | bridge-structures.ts 1406 (LID_TOP_*, inOutline consts only), wall-ground.ts refineAtWalls | R: quayWallsByTile lidList outlines | StandardMaterial, mesh clones |
| S8 | 4683-4811 | finalise areas+walks, sand, paved squares, sports courts, car-park stall lines, markings mesh | courts, courtGlass, markings | sports.ts 510, parking.ts 98 | R: courtsIn stallsIn | all Mesh/material |
| S9 | 4812-4912 | finalise road surfaces (slice, drape, cliff tint, occluder drops), water mesh | roads, water | road-material.ts, water-material.ts 146, wall-ground | R: nearWallOrCut, region.viaduct | occluder StandardMaterial/clones |
| S10 | 4913-5040 | park lamps, kerbside lamps/benches (spacing along edges), stair-mouth + flight exclusions, median-twin rule | furniture, LAMP_SINK | models.ts 1479 (lampPost, bench), carriageways.ts [yes], lamp-glow 152, lamp-rules 42, lamps.ts 209, bridges.ts deck | R: lampRuleFor, streets, gradeAt, deckWalk | - |
| S11 'ground edges 3' | 5041-5288 | per-edge: lamps (SF cobra/concrete/steel, Paris console/taped), Paris benches/jardinieres/horodateurs/sucettes, tree pits, square benches, hydrants, fire-alarm boxes, islands, Path of Gold | furniture | paris/furniture.ts 441, sf/street-lights 193, sf/furniture 106, us-furniture 420, traffic-islands 189, paris/square-benches 155, models.ts | R: plantingsIn, figureTaken, region.pointFurniture, islandSpot | - |
| S12 'lanterns' | 5289-5759 | lantern strings, SF clutter (news racks, poles, bins, banners, cafe sets, posters), tourist strip, bollards, park railings, kerb barriers, garden plants | furniture | us-furniture, paris/furniture, garden.ts plant, models.ts | R: lanternStretches touristRings stripedStretches railingsOf gardenTiles | - |
| S13 'pads' (2) | 5760-5818 | traffic lights + signal lamps at big junctions | furniture | signal-models.ts 215, lamps.ts, models.ts | R: signalFor, islandSpot, heads | - |
| S14 | 5819-6238 | retaining walls, trench/lid walls + railings, flat carriageways over draped ones | walls, `flat` (-> `flatroad`) | models.ts box, depth-copies 40, cartoon-material surfaceTag | R: pavedRings, areasIn, tunnel data | Mesh+materials |
| S15 | 6239-6403 | bridges/ramps/viaduct decks, lid roads, rail decks (`deck`, `railDeck`), underDeck test for piers | decks, lidRoads | bridges.ts 1104, deck-cap [yes], paris/rail-decks 20, bridge-axis 83 | R: edgesIn railsIn outlines lidList bridgeWidthAt overTracks structured | - |
| S16 'points' | 6404-6792 | OSM point furniture (Guimard, Wallace, kiosk, column, bikeshare, fountain, bus/tram stops, métro stairs, billboards), hand/market stalls + people, wall lamps | furniture | station-panels 127, market-stalls 217, wild-posting 75, cafe-diners 218, paris/wallace 167, paris/street 276, sign-plates 437, models.ts, us-furniture | R: pointsIn handMarkets metroStair guimardAt ediculeAt marketPeople; W: marketPeople.setTile | - |
| S17 | 6731-6815 | wall lamps, wild posting, `street:` mesh + lamp glow + affiches + clocks | furniture | lamp-glow, affiches 152, clocks 83 | clockHands | street mesh, glow, clocks |
| S18 'buildings' | 6816-7050 | per-building planFacade/buildBuilding, shadows, ivy, per-style meshes | byStyle, shadows, shadowSkirts, ivy | buildings.ts 1187 [yes], facade 1697 [yes], footing, sliver, paris-houses 556 (layer), specials 54 [yes], hand-looks 203 [yes], paris-grade [yes], building-ivy 154, shadows.ts, facade-material 1321 (DAYLIGHT only) | R: buildingsIn, nearEdges, awningStreets, mainStreets, passageGrid, coversBuilding, archesFor | facadeMaterial, meshes |
| S19 | 7050-7097 | style meshes, `clearCachedData`, `tiles.set` | - | - | W: tiles | all |

S11-S13 and S16-S17 all write ONE `furniture` builder (Babylon `street:k`) - order of placeModel calls fixes vertex order, so port them in source order.

## 3. Already ported (port/geo, golden-verified) vs not
Ported: tile data (tile.hpp), terrain+drape (terrain.hpp), grade/carriageways/package, facade, roofs, buildings (buildBuilding), city_helpers (quadStrip, kerbStrip, junctionHull, zebra, dashedLine, zigzag, busWord, stopBar, placeModel, drapeRigid, subdivideSteps, dropSteep, liftTrailsOnSlopes, splitLong, sinkDistantUnder, distantGround, grass/plaza uv, ...), frontage, footing, sliver, deck_cap, passages (103 lines), hand_looks, appearance, paris_grade, city_buildings (S18 call site in progress, other agent).
NOT ported and needed: clip-mesh 51, refineAtWallsSteps (wall-ground.ts:212, TODO in wall_ground.hpp), models.ts 1479 (box/prism/strut/lampPost/bench/hydrant/bollard/trafficLight/kiosk/guimardEntrance/bikeDocks), shore.ts 270, garden.ts 844, sports.ts 510, parking.ts 98 (stallsIn), lamps.ts 209, lamp-glow 152, signal-models 215, us-furniture 420, paris/furniture 441, sf/street-lights 193, sf/furniture 106, paris/street 276, wallace 167, square-benches 155, traffic-islands 189, station-panels 127, market-stalls 217, wild-posting 75, cafe-diners 218, affiches 152, clocks 83, bridges.ts 1104, rail-decks 20, bridge-axis 83, road-material consts, building-ivy 154, shadows.ts offset fns, city/region.ts 336 (Region struct, needed by every section).

## 4. City methods outside buildSteps that tile building needs
| Method / state | Lines | Job |
|---|---|---|
| constructor (nodes, pkg, region, terrain wiring), `ingest(t)` (files edges/nodes/areas/points/buildings/courts/lids/outlines/rails, signalGrid, grade) | 2534-2606, 2781-2946 | J0 |
| `splitLong`, `fileGrade/fileTileGrade/forgetTileGrade`, `cutback`, `bucket`, `ready` | 2041, 2629-2660, 3622-3642, 2947 | J0 |
| `lightsIn`, `litDecided` (signal timing) | 2965-3052 | J0 |
| `coverEdges/decksNear/rebuild`, coverRaised/takeEdge/outsideCovers/inCover (landmark covers; mostly no-ops without landmarks) | 3084-3310 | J0 (stubs) -> J10 |
| `onModelLevel`, `structured`, `bridgeWidthAt`, `bentOverTracks`, `trackNear/overTracks`, `lidLevel/lidUnder/lidOver/flushRamp/liftOnLids/onOutline` | 2113, 2376-2466, 2291-2366 | J2 (kerb/lid) + J9 |
| `waterLevelAt`, `dryAt`, `inWholeWater`, `overWater`, `waterBands`, `nearWallOrCut`, `nearQuayWall`, `quayWallsByTile`, `underStone`, waterWalls | 2662-2750, 3311-3330, 3409-3453 | J1 / J2 |
| `revetments`, `shoreIndex`, `railingsOf`, `gardenTiles` | 3333-3408 | J1 / J5 |
| `kerbBays`, `kerbTest`, `widestNear`, `clearBehind`, `passageAt`, `roofOver` | 2156, 3595, 3454-3592 | J2 / J4 |
| `stallsIn`, `parkedNear` (car-park stalls) | 2195-2282 | J3 |
| `lampRuleFor`, `figureTaken/noFigureIn/addFigureFree`, `furnitureNear` | 2765, 3062-3084, 3237 | J5 |
| `streetBearing`, `edgesNear`, `edgeObjectsNear`, `metroStair`, `archesFor` | 7126-7240 | J6 / J7 / J4 |
| `addLayer`, `layerByName`, `buildLayer/stepLayer` (TileLayer protocol), `update`, jobs/budget (`stepJob`) | 2518, 3643-3888 | J10 + native scheduler (not geometry) |
| module fns: `distantGround`, `groundOccluder`, `setupGroundLayers`, `markGroundStencil` | 1189-2075 | ported (distant) / Babylon-only |

## 5. Port JOBS (est. TS lines = section code + new modules)
Golden strategy for all: add ONE tile-level golden `port/golden/tile.ts` that runs City in a headless/Null engine on a bake and dumps each tile's meshes by `name` (positions/indices/colors/uvs, group, material name), with `city.off` flags to isolate a section. Recorder (`+module`) is only for top-level functions; C++ compares stream by mesh name. Per-job recorder helps on the new modules (models.ts etc.: wrap `render/models.ts` and compare each model's builder output).

| Job | Sections | Port (new modules) | Est. TS | Depends | Golden |
|---|---|---|---|---|---|
| J0 City state + ingest | ingest, nodes, lightsIn, cutback, lid/outline tables, Region struct | city/region.ts 336, tile filing, signals grid | ~900 | tile.hpp, grade | recorder `+city/region`, ingest -> dump of edgesIn/nodes/lidList per tile |
| J1 Ground, areas, water | S0 (prologue), S1, S2, S3, S8 area/walk meshes, S9 water | clip-mesh 51, refineAtWalls ~90, shore 270, garden 844 (tint/ring part ~200), area ordering | ~700 | J0 | tile golden: names base `road:<ground>`, `areas*`, `water`, `walks`; off=roads,furniture,buildings |
| J2 Streets: roads, kerbs, walks, junction pads, markings | S4, S5, S6, S9 roads | road-material consts; kerbBays/kerbTest/widestNear/lidUnder | ~850 | J0, J1 | tile golden `road:*`, `markings`, `walks`; off=furniture,buildings,bridges |
| J3 Ground finishing | S7 (lid tops, quay-foot pave, corridor, trails), S8 courts + stalls | sports 510, parking 98 | ~420 | J1, J2 | tile golden `lidtop`, `corridor`, `trail`, `courts`; recorder `+render/sports` |
| J4 Buildings call site (IN PROGRESS) | S18, S19, shadows, ivy | building-ivy 154, shadows offset, coversBuilding/archesFor | ~300 | J0, J1 | recorder `render/buildings` (existing), tile golden `b:*`, `shadow:*` |
| J5 Kerbside furniture | S10, S11, S13 (lamps, benches, tree pits, hydrants, call boxes, signals, islands) | models.ts (~800 relevant), lamps 209, lamp-glow 152, lamp-rules 42, sf/street-lights 193, sf+paris furniture ~550, signal-models 215, traffic-islands 189, square-benches 155 | ~2,700 | J2 | recorder `+render/models +render/paris/furniture`; tile golden `street:k` |
| J6 Regional clutter | S12, S17 (lanterns, SF clutter, tourist strip, bollards, park railings, kerb barriers, garden plants, wall lamps, wild posting, `street:` assembly, glow/affiches/clocks) | us-furniture 420, garden plant, wild-posting 75, affiches 152, clocks 83 | ~1,300 | J5 | tile golden `street:k` (SF and Paris) |
| J7 Point furniture + markets | S16 | station-panels 127, market-stalls 217, cafe-diners 218, wallace 167, paris/street 276, sign-plates 437 (plates only) | ~1,600 | J5 | tile golden `street:k`; recorder `+render/market-stalls` |
| J8 Retaining walls, trenches, flat carriageways | S14 | depth-copies 40, cartoon surfaceTag | ~450 | J2 | tile golden `retaining`, `flatroad:*` |
| J9 Bridges, ramps, decks, rails | S15 (+ bridge-axis, rail-decks) | bridges.ts 1104, bridge-axis 83, rail-decks 20 | ~1,350 | J2, J8 | recorder `+render/bridges`; tile golden `decks:k`, `lidroad:*` |
| J10 Layers outside buildSteps | quays 726, bridge-structures 1406, passages (partly ported), arcades 323, stairs 388, tunnels 764, fringe 227, terraces 426, paris-houses 556, plants/trees 607+, signs 1530, flags, boats, posters; landmark covers (coverRaised etc.) | per layer, each its own golden: `TileLayer.build` output via the tile golden (`layers` map) | ~7,000+ | J0-J9 | tile golden per layer name; split into sub-jobs by layer |

Order: J0 -> J1 -> J2 -> J3 (plain street+ground tile complete) -> J4 (buildings, already under way, independent of J2 once J0 lands) -> J5 -> J6 -> J7 -> J8 -> J9 -> J10. J8 before J9 because the flat-carriageway code shares `lidUnder`/outline tests with decks.

## 6. Notes and risks
- Order of builder writes is the contract: every `placeModel`/`box` appends to `furniture` in source order; port the loops verbatim (S10 -> S11 -> S12 -> S13 -> S16 -> S17) and compare vertex streams in order.
- `this.off` and `Region` flags (`pointFurniture.parisStreet`, `furniture.clutter`, `roadPaint`, `viaduct`, `hydrants`) gate whole sections; Paris-only vs SF-only paths mean J5-J7 need goldens from BOTH cities (cite-mini and sf-mini).
- Babylon-only inside the generator: ~60 `new Mesh/StandardMaterial/.clone` sites, `groundLayerMaterial`, `roadMaterial`, `facadeMaterial`, `cartoonMaterial`, `waterMaterial`, `markGroundStencil`, occluder clones (depth-only road/ground copies in group 3 are a render-order trick: on Godot use a depth-prepass material or render_priority), `lampGlowMesh`, clock hand raise, `clearCachedData`.
- Per-tile side effects that are not geometry: `lit/litTiles` (traffic signals), `marketPeople.setTile`, `DRAWN_WALLS` (signs), `LAMP_SINK`/`tileLamps` (glow), `clockHands.raise` - the native side needs equivalents as plain outputs of the tile build.
- The `yield`s are time-slicing only; geometry is independent of them except `yield*` inside terrain drape/refine (already stepwise in ported code).

## 7. J0 done + the tile-section golden (2026-12-13)
**J0** = `geo/city_state.hpp` (class `geo::City`: region() merge, terrain/grade/quay-wall/river wiring, `ingest`, `forget`, `ready`, `lightsIn`, `cutback`,
`waterLevelAt/dryAt/inWholeWater`, outlines/lids/tracks, `onModelLevel`, `flushRamp`, `structured`, `bridgeWidthAt`, `streetBearing`, `edgesNear`).
Golden `golden/city-state.mjs` (fresh TS City in the :5291 page, every tile ingested in index order, forget two tiles + light re-ingest, 14 query sets);
test `tests/city_state_test.cpp <city>`: cite-mini, louvre-mini, debilly-mini, bercy-mini, sf-mini all 0 failures (100k-190k checks each; bit-exact except
`streetBearing`, 2e-15 relative: V8 vs libm `atan2` last ulp). Not covered by any mini run yet: bent outlines, `onModelLevel` hits (Trocadero), railLeaps.
Left as TODO (J10/J1/J3/J5): coverEdges/decksNear/takeEdge (landmark covers), `overWater`, `lampRuleFor`, `stallsIn`, `lidLevel` segs. NOT ported: `render/prepare.ts`
`tilePreparer` (landmark replacement/restyles, park/garden walks: needs landmarks.ts manifests + city/park-area.ts) — city_buildings_test stays 36/44.
Also fixed in city_data.hpp: the coarse ground grid lives in `v3/terrain.bin` (Int16 LE decimetres), it was never read (heights 0 off the fine tiles).

**Tile-section golden** `golden/tiles-sections.mjs` (needs the :5291 recorder server). A fresh City (no landmarks/layers/game wiring), all tiles ingested via adaptTile,
then `buildSteps(k)` run to the end per tile and config; `omit()` flags isolate sections. Output `golden/out/tiles-sections-<city>.jsonl`, one JSON per line:
- `{sec:'mesh', tile, cfg, i, name, group, mat, nv, ni, hP, hN, hU, hC, hI}` — Babylon mesh name, renderingGroupId, material name, vertex count, index count,
  hashes = FNV-1a 32 (offset 0x811c9dc5, prime 0x01000193, bytes) of the little-endian bytes of positions / normals / uvs / colors as Float32 and indices as Uint32
  (hex, 8 digits; an absent stream hashes the empty input = 811c9dc5). Meshes are in creation order (`i`), which is vertex-order-relevant for J5-J7.
- `{sec:'fx', tile, cfg, lit:[node ids newly lit], heads, nMeshes}` — non-geometry side effects (lit is only reported by the first config that builds the tile).
- `{sec:'full', ...}` mesh lines carry `full:{P,N,U,C,I}` for the one tile named `full=tx,tz` in config `all`.
Configs: `all`, `only-roads|walks|areas|water|furniture|buildings|bridges|courts` (everything else omitted; `grade` stays on). Args: `tiles=tx,tz;tx,tz`, `cfgs=a,b`, `full=`, `repeat=2`
(builds twice and prints UNSTABLE for any mesh whose hashes differ; none seen on tile -3,-2).
Use per job: J1 compares `only-areas`/`only-water`/`only-roads` meshes `areas:*`, `road:<ground>`, `water:*`; J2 `only-roads|walks`; J5-J7 `only-furniture` (`street:*`); J4 `only-buildings`
(`b:*`, `shadow:*`, `ivy:*`). The C++ side computes the same FNV over its Float32 streams (after `(float)` cast of its double math) and compares nv/ni/hash per (tile, cfg, name);
on a mismatch re-run with `full=` for that tile and diff the streams. Sections omit by mesh, so a C++ job only needs to emit the meshes its section owns.

## 8. J5 done: models.ts + kerbside furniture (2026-12-13)
**Ported**: `geo/models.hpp` (all of render/models.ts; `Model` objects `lampPostM`, `benchM`, ...; factories `bollard/bikeDocks/velibStation/bikeParking/motoParking/trafficLightMast` return memoised `const Model&`),
`paris_furniture.hpp` (paris/furniture + famous-lamps), `square_benches.hpp`, `sf_furniture.hpp` (sf/street-lights, signal-models, signalLamps), `us_furniture.hpp`, `js_trig.hpp` (V8 fdlibm sin/cos),
`city_furniture.hpp` (S10 + S11 up to `yield 'lanterns'`, S13 kerb barriers + signals, lamp-rules/`lampRuleFor`, traffic-islands `islandSpot`).
**Goldens**: `golden/models.ts` (83 builder cases, `models_test` 83/83 exact), `paris-furniture.ts`, `square-benches.ts`, `us-furniture.ts` (their tests exact), and `golden/furniture-trace.mjs` / `tests/city_furniture_test.cpp`.
Why a trace golden: the whole street furniture is ONE builder (`street:k`, hashed whole) fed by J5, J6 and J7 in source order, so `street:k` cannot match until J6/J7 land. The trace patches `WeakMap.set` to catch the builder
and hashes, at the generator's own yields, segment A = everything before `yield 'lanterns'` (S10+S11) and segment B = `yield 'pads'` to `yield 'points'` (the signals; B's indices rebased) plus `c.heads` (note the TS list accumulates across configs of one tile).
`placeClosure()` places a per-call closure (sucette, jardiniere, paintHydrant) without leaving a stale `MODEL_MEMO`/`AFFICHES` entry (the memo is keyed by address).
Not done (J6/J7): everything between S11 and S13 (lanterns, clutter, tourist strip, bollards, park railings, garden planting, kerb-side wall lamps, point furniture): until then `street:k` itself does not match.

**Mobile angle (Godot).** Identical models repeated = MultiMesh instances: `lampPostM`, `parisLamp*M`, `sfConcrete/SteelLightM`, `parisBenchM/benchM`, `horodateurM`, `bollard(...)` (hundreds of thousands in Paris), `parisBarrierM`, `trafficLightM/parisSignalM/sfPostM/sfMast(reach)` (one per reach),
hydrants (red default; the painted variants are 1 per top colour), `treePit(bool)` (2 variants), fire-alarm boxes, `pathOfGoldM`. Every `placeModel` memo HIT is one instance transform (x, z, heading; y from the ground at the anchor,
exactly what `drapeRigid` already does) and the `RIGID` list is the instance table. Keep MERGED into the tile mesh: seeded/closure models (sucette, jardiniere, newsRacks, utility poles, bikeParking rows, wall lamps keyed by seed),
everything written straight with `box/prism/strut`, and models carrying affiches (they need the poster atlas per face). Lamp pools (`LAMP_LIGHTS` entries) follow the instances, one light per instance.
