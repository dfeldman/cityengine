# Mobile profile (2026-12-13)

`godot/src/quality.h`: one `gq::Cfg` struct. Member initialisers are the desktop parity defaults; `mobile()` is the only place the mobile numbers live.
Selected by `--quality=mobile`, `GP_QUALITY=mobile`, or `OS.get_name()` = iOS/Android. `--quality=desktop` forces parity.
Any field can be overridden per run: `--q.crowdRange=80 --q.viewRing=2 --q.scale3d=0.85 ...` (no rebuild). `RidePort::start` prints a `QUALITY profile=...` line.

## Levers (parity -> mobile)

| Lever | Where | Desktop | Mobile |
|---|---|---|---|
| Atlas / wall pages / roads+rock / foliage+palms: drop top mip (never below 256 short side) | tex_compress.h `load` (class by path) | 0 | 1 each |
| Wall pages and road/rock block size | same | ASTC 4x4 | ASTC 8x8 (atlas and foliage stay 4x4) |
| Texture cache key | same | includes profile name + skip + format | same (separate .tex files, `port/build/texcache`) |
| Crowd RANGE / GROW | crowd_port.cpp | 115 / 15 m | 60 / 10 m |
| Car FAR_M (box stand-in beyond) | cars_port.cpp | 70 m | 40 m |
| Tile load radius `viewRing` (200 m tiles; dropped beyond +1) | ride_port.cpp start | 3 | 1 |
| Mesh LOD threshold (px) | ride_port.cpp start | 4 | 12 |
| Fog density multiplier | sky_port.cpp | 1.0 | 2.0 |
| Car FAR_M after dark (`carFarNight`; street-fleet.ts FAR_M_NIGHT; the port's mobile value is its own) | cars_port.cpp | 140 m | 80 m |
| Car lettering page (`carLetters`: 16 MB SubViewport + letter discard) / lamps at night (`carLights`) | cars_port.cpp | on / on | on / on (tier.ts gates neither; `--q.carLetters=0` to drop) |
| Wheel sides (`geo::carkit::wheelSides`, default WHEEL_SIDES 14) | cars_port.cpp | 14 | 8 |
| Crowd body mesh LODs (meshopt, shared vertices) | crowd_port.cpp adopt | off | on (bodies >= 600 tris) |
| `scaling_3d_scale` / MSAA | ride_port.cpp start | 1.0 / 0 | 0.8 / 0 |

Not changed: `AREA_FINE_*` (it is in geo and changes the generated ground triangles; the ground is thinned with mesh LODs + viewRing instead),
MultiMesh visibility ranges (`crowdVisEnd` exists but is off: the crowd/car range cut is done on the CPU already), lamp pools and shadow decals (not a measured cost).

## Before / after (cite-mini, windowed 640x400, `--ride-smoke=60 --traffic --crowd=2`, warm cache, macOS)

| | desktop (unchanged) | mobile |
|---|---|---|
| RENDER_VIDEO_MEM_USED | 1014 - 1046 MB (before this work 1014 - 1078) | 534 MB |
| texture mem | 67.9 MB | 25.3 MB |
| buffer mem (geometry) | 800 MB | 358 MB |
| primitives in frame (RIDE-RENDER) | 5.64 - 5.66 M (before 5.66 M) | 0.86 M |
| draw calls | 233 (before 232) | 130 |
| render GPU ms avg | 10 - 12.6 | 3.3 - 7.1 (run noise about +/-1.5) |
| load_ms (ride start) | 460 | 480 |
| ride | PASS | PASS |

paris-centre headless (`--ride-smoke=40 --traffic --crowd=2`, CPU side only): desktop load 12.4 s, peak RSS 3.87 GB, 55 tiles built;
mobile load 12.4 s, peak RSS 3.36 GB, 15 tiles built.

## Remaining over budget

* Peak RSS on a full city is 3.4 GB: `CityData` holds the whole city (read set + two ingested copies). That is CPU memory, untouched by the profile; it needs the streaming/free-early work in SCOPE.md before a phone can load paris-centre.
* The cite-mini mobile run is 534 MB video, 0.86 M tris, 130 draws, inside the budget; with the tile hysteresis (kept to ring 2) a long ride can hold up to 25 tiles at ~40 MB each, about 1 GB. Cap by unloading earlier on mobile (drop at viewRing, not +1) if that shows up on device.
* GPU time was measured on an Apple Silicon desktop, not an iPhone 13; the tri and draw counts are the portable numbers.
* viewRing 1 means 100-300 m visible; fogMul 2 hides the edge. Look at street-level shots before accepting it; `--q.viewRing=2` is the quality step up.
* ASTC 8x8 walls/roads and the atlas at half size were not inspected at street level.

## Memory (2026-12-13)

Headless `--ride-smoke=120`, macOS, release. "peak fp" = `/usr/bin/time -l` peak memory footprint (what iOS counts; RSS is distorted by the macOS compressor). `GP_PROFILE=1` now prints rss and malloc heap per load phase.

| | before (peak RSS / peak fp) | after peak fp | after end fp | load_ms | hold_s | tiles |
|---|---|---|---|---|---|---|
| paris-centre mobile | 4.9 GB / 6.1 GB (load 11.9 s, hold 1.3) | 5.3 GB | 5.0 GB | 22.9 s* | 1.3 | 9 |
| paris-centre desktop | 3.87 GB (earlier note; not re-measured) | 6.2 GB | 5.9 GB | 17.7 s* | 1.6 | 63 |
| san-francisco mobile | not measured | 1.69 GB | 1.52 GB | 5.5 s | 6.5 | 9 |
| san-francisco desktop | not measured | 1.92 GB | 1.83 GB | 5.5 s | 15.3 | 63 |

*load_ms was taken while other sessions loaded the machine (load avg 6); same code measured 11.6 - 19 s depending on contention. Peak fp before-values for other rows were not taken (no pre-change binary kept).

Changes: `CityData::ingestRide/ingestBuild` (no third copy of the tile data: the ride copy reads each tile and keeps edges + buildings + terrain only, then the build copy moves it); ride copy keeps no `buildingsIn` and drops edges/terrain after the map graph; `StreetGrade::freeze()` (open-addressing cell table, same lists/order; add/remove thaw) after each ingest, three copies (ride, build, ground City); `gq::Cfg::viewKeep` (tiles kept to viewRing+viewKeep; mobile 0 = 9 tiles resident, desktop 1 unchanged); `geo::trimHeap()` after load.

Where the heap goes on paris-centre (malloc in use): setup x2 0.55 GB, tile read 0.6, tiles + edgesIn + grade for ride and build copies about 1.9, the ground `City` (third whole-city copy, ingested in ground_port.h) +1.2, ride graph/map graph +0.4. 1.5 GB needs streaming tiles (done 2026-12-14: see "Memory: tile streaming" below); SF already fits (1.7 GB peak, 1.5 steady; ~1.2 needs the same streaming).

viewRing: street shots (paris-centre, ride-40, 640x400) with viewRing 1 + fogMul 2 show a closed street with fogged horizon; acceptable. viewRing 2 not needed for looks; it would cost 25 resident tiles.

## Memory: tile streaming (2026-12-15)

The port no longer loads the whole city. Like game.ts:640-960, the worker reads tiles within `dataRing = viewRing + 2` of the rider and forgets anything past `dataRing + DATA_KEEP` (1).
- **Read order:** the tile under the rider comes first. The rest are sorted by distance to a point `AHEAD_TILES` (2) ahead.
- **Build rule:** a wanted tile is built once the 5x5 its build reads is in.
- **Main-thread cap:** the ride copy's share of each tile is taken in on the main thread for at most `RIDE_EVT_MS` (2 ms) per frame.

The tunables are at the top of ride_port.cpp.

All figures are headless `--ride-smoke=120` on a release build, macOS, one run at a time. fp is the peak footprint from `/usr/bin/time -l`; it moves by up to ±0.4 GB between runs of the same build, most likely because of the macOS compressor (not measured). "Before" is the whole-city load.

| city / profile | peak fp before → after | load_ms before → after | hold_s before → after (loading) | max_frame_ms after |
|---|---|---|---|---|
| paris-centre mobile | 5.22 → **0.86 GB** (0.53–0.98 across runs) | 13908 → **916** | 3.1 → **4.8** (loading 1.3, collision tumble 3.6) | 31.0 |
| paris-centre desktop | 6.2 → **2.19 GB** | ~17700 → **1082** | 1.6 → **2.3** (2.3) | 42.0 (frame 11) |
| san-francisco mobile | 1.68 → **0.40 GB** | 5343 → **299** | 2.4 → **0.7** | 46.0 (frame 13) |
| san-francisco desktop | 1.92 → **0.70 GB** | 5500 → **315** | 15.3 → **2.6** (0.9) | 38.8 (frame 11) |
| louvre-mini m / d | mobile: hold 2.9, load 356 | 372 / 322 | **3.9 / 3.6** (all loading) | 45.4 (frame 8) / 21.6 |
| cite-mini m / d | mobile: hold 5.4, load 500 | 327 / 318 | 3.9 / 4.2 | 34.6 / 21.9 |
| bir-hakeim-mini m / d | mobile: hold 10.3, load 390 | 229 / 226 | 6.1 / 8.2 (2.5 / 2.8 loading; the rest is collision tumbles) | 29.6 / 23.9 |

All runs: PASS, nan=0, stalls=0.

**Frame time.** Baseline max_frame_ms was 32.1 on paris-centre mobile and 42.8–54.9 on san-francisco mobile. `GP_FRAMEDBG=1` prints every frame over 30 ms with its sim step, ride-ingest and adopt ms.
- Every frame over 35 ms is in the first 13 frames, during the start hold. They show no sim or ingest cost; a few show a 16 ms adopt.
- Mid-ride, the 1800 s soak's worst frames were 31–35 ms, from sim steps (a delivery replan of 24 ms, crowd 12 ms).
- Ride ingest took at most 3–6 ms per frame and adopt 16–18 ms.

**Holds.** Mid-ride holds are `tumbling` or `in the way`: the traffic collision sim, which also ran before streaming (baseline san-francisco desktop had 15.3 s). They were not compared against a 900 s whole-city run.
- `unbuilt_under_s` (riding over a tile not drawn yet) is 0 everywhere.
- `unbuilt_ahead_s` (the tile 60 m ahead not drawn yet) is 1–2 s on paris-centre mobile, 2–6 s on the minis and up to 7–12 s on desktop. It accrues while the ring is still building after the start; this was not logged per time.

**Soaks** (paris-centre mobile; `RIDE-MEMT` prints footprint and malloc in use each sim minute):
- **2700 s** (14.5 km, 277 built / 268 unloaded, PASS): malloc in use rose 822 → 1018 MB over the first 1000 s (most likely caches warming: veg GLBs, textures, landmark models; not measured), then stayed at 1018–1099 MB to the end. fp ranged 1.23–1.42 GB, with a peak of **1.48 GB**. This run predates slot reuse: map-graph tombstones reached 73k slots (~20 MB/h of unbounded growth).
- **1800 s after slot reuse** (8.7 km, 133 / 124, PASS): malloc in use rose 818 → 1052 MB by 1200 s, then stayed at 1043–1052 MB; from 1320 s on, though, no tiles were unloaded (the rider stayed on the same tiles), so the 2700 s run is the plateau evidence. fp ranged 0.90–1.28 GB, with a peak of **1.36 GB**. map_slots was 10.6k against 28k pruned, so it is bounded. max_frame_ms was 34.8.
- The whole-city tables are flat in all soaks: map edges 7.5k–10.2k, ride edgesIn 87–98 tiles, grade ids 7.5k–9.9k, ground City nodes 5.5k–7.2k, landmark `byId` copies 40–106 (copies are dropped once no pending entry wants them).

**Geometry (tile hashes, `GP_TILEHASH=1`).**
- **Same order, same geometry:** paris-centre with `GP_INDEXORDER=1 GP_DATARING=6 GP_AHEAD=0 GP_NOFIRST=1` matches the whole-city build 14/14 exactly. That run streams the start ring in index order and builds nearest-first, as the whole-city load did. The baseline binary rerun on today's data matches itself 14/14 too.
- **Default streaming order:** tile under the rider first, then ahead-first (game.ts:880). In this order, 2 of 14 tiles (14,6 and 14,7) differ, in the `markings` part only, with the same triangle counts. In rider order, 13 of 63 paris-centre desktop tiles differ the same way.
- **Cause:** cross-tile caches filled lazily by whichever tile builds first, such as the shared parking-`bayCache` (city.ts:2155). The TS streamed game builds in the same ahead-first order and has the same dependence.
- **san-francisco mobile** matches 18/18. On san-francisco desktop, two zero-triangle edge tiles (-23,-1 and -24,-1) differ in hash only; not investigated.
- **Ruled out** as causes (each gave an identical result): dropping `legacy`, `streetsForget`, the `lmk::isPorted` list, and resolving landmarks after all tiles.

Debug switches: `GP_TILEHASH`, `GP_TILEHASH_PARTS`, `GP_INDEXORDER`, `GP_DATARING`, `GP_AHEAD`, `GP_NOFIRST`, `GP_LMLATE`, `GP_KEEPLEGACY`, `GP_NOSTREETFORGET`, `GP_FRAMEDBG`.

**Streamed** (per tile, refcounted, forgotten past the data ring):
- **Ride CityData** (main thread): tiles, edgesIn, grade (refcount per street), terrain blocks, buildingsIn (`ingestOne` / `forget`).
- **Build CityData** (worker): the same, plus building lists.
- **Ground `geo::City`** (`streetsForget`, `forgetDeep`): edgesIn, junction arms and nodes, lit, bridges, outlines, rails, furniture, shops, signals, plantings, trams, tracks, and the per-edge caches. An edge is freed only when no held tile files it.
- **Map graph:** `addTileEdges` + `MapGraphFiler` (game.ts:705-750). Orphans are pruned unless traffic or the crowd is on them. A pruned slot is tombstoned, then reused by the next new edge or node, so sim pointers to live edges stay valid.
  - Crowd: its road grid grows incrementally (crowd.ts:382), including reused slots (`refilled`), and `forgetEdges` drops pruned edges first.
  - Traffic: `forgetEdges` drops pruned edges.
  - Deliveries: grids are rebuilt when the graph `version` moves.
- **Tunnels** are added per tile (game.ts:1765); a tile whose tunnel pieces changed is rebuilt.
- **Landmarks** resolve per tile: an entry waits for the 3x3 around its candidate tile.

**Resident** (whole city, as in the TS):
- the ride graph (ride-*.bin) and the GPS route, plus nameAt over it;
- the index tile list (builtAt, avail);
- the landmark manifest and resolved entries (bounded by city size);
- kitchens and delivery points;
- the facade atlas and wall pages;
- the index's `legacy` block (quay walls, water, gardens: about 85% of a big index). The two CityData copies erase theirs after setup, which saves about 270 MB on paris-centre. The ground City keeps it only until the start tiles are in (2026-12-15 second pass: its readers' structs are built then and the Json goes).

**Divergence from TS:** the TS City never forgets ingested streets. The port forgets them with refcounts, and reuses map-graph slots, so memory stays bounded on rides of hours.

**What remains:**
- Desktop paris-centre peaks at 2.2 GB (a 7x7 view ring).
- Desktop and minis show seconds of `unbuilt_ahead` after the start; holding the start for the first ring row would hide it.
- Mobile steady footprint is 0.9–1.3 GB, at or slightly over the 1.2 GB target in dense districts. The 2700 s soak peaked at 1.48 GB, just under the 1.5 GB target.
- paris-centre desktop start hold grew from 1.6 to 2.3 s, and louvre-mini mobile from 2.9 to 3.9 s; cite-mini and bir-hakeim-mini fell.
- Mid-ride collision tumbles (45 s in 2700 s) were not compared against a whole-city soak.

### Polish pass (2026-12-15)

Headless 120 s smokes, one at a time; all PASS, nan=0, stalls=0.

| city / profile | hold_s before streaming → first streaming pass → now (loading part) | max_frame_ms now | peak footprint now |
|---|---|---|---|
| paris-centre mobile | 3.1 → 4.8 → **0.9** (0.9) | 32.3 (40 s run) | 0.93 GB |
| paris-centre desktop | 1.6 → 2.3 → **1.2** | 22.0 | 2.02 GB |
| san-francisco mobile | 2.4 → 0.7 → 2.3 (**0.5**; 1.8 is a collision tumble) | 39.2 (frame 4, drawSims) | 0.43 GB |
| san-francisco desktop | 15.3 → 2.6 → **0.5** | 45.5 (frame 11, start) | 0.70 GB |
| louvre-mini mobile / desktop | 2.9 / – → 3.9 / 3.6 → **3.0 / 3.3** | 30.2 / 22.3 | 0.83 / 1.15 GB |
| cite-mini m / d | 5.4 / – → **3.9 / 3.9** | 38.6 / 21.3 | 0.87 / 1.91 GB |
| bir-hakeim-mini m / d | 10.3 / – → **6.3 / 6.2** (2.7 loading, 3.6 tumble) | 44.7 (frame 4, drawSims) / 22.5 | 0.64 / 1.07 GB |

**Start hold.** Before the first frame, `_job` now seeds `wanted` with the start tile, so the worker builds that tile at once instead of waiting for the first frame. The tile under the rider was already first in the ring. A start-hold adoption budget (`ADOPT_HOLD_MS`) was tried at 12 ms: it gave 40–115 ms frames, so it is back to 3 ms. The loading hold is now one build of the start tile plus its adoption. On louvre-mini that build takes about 1 s wall (the Louvre itself); sim time runs about 3x wall headless. The tile-timing lines (`GP_TILE`) print under `GP_PROFILE=1`.

**Start frames.** `GP_FRAMEDBG` lines now also show `draw`. Every frame over 32 ms is in the first 13 frames, and comes from `drawSims` building one crowd/car body variant per call (crowd_port.h, as crowd-baked.ts does; 20–45 ms each). These builds also happened before streaming; whole-city san-francisco mobile showed max_frame 42.8–54.9. Faster starts made tile adoption land in those same frames, so a frame whose `drawSims` took more than `ADOPT_SKIP_DRAW_MS` (10 ms) now adopts nothing. The remaining spikes are `drawSims` alone. Spreading a variant bake over frames is not done; it is in crowd_port, outside streaming.

**Collision tumbles are not caused by streaming.** Collision counts in 120 s, whole-city → streamed:

| run | whole-city | streamed |
|---|---|---|
| paris-centre mobile | 1 | 0–2 |
| paris-centre desktop | 0 | 0 |
| louvre-mini | 0 | 0 |
| cite-mini | 1 | 0 |
| bir-hakeim-mini | 5 | 2 |

The rider's tumbles are car collisions. The map graph's edges come only from tiles that have been ingested, and traffic spawns only on edges of the ride copy's 3x3 (`edgesNear`), so no car or person is placed on a tile that is not loaded. The rider's ground (heightAt) comes from the ride copy, which holds terrain for the data ring, two rings past the view. No whole-city soak was run, so the 45 s per 2700 s of tumbles has no long-ride baseline.

**Mid-ride replans.** The 24–28 ms sim steps are the delivery driver's `planRoute` on the resident ride graph (`GP_PROFILE` spike: `deliver=24.5 plan=24.2`). It is not a streaming cost. The TS also plans synchronously (route.ts planRoute from delivery). Left as is.

**Footprint.** The ground City now erases `legacy.quayWalls` and `legacy.water` after setup; it had already turned them into structs. Malloc in use at 60 s fell from 818 to 757 MB.
- 900 s soak (`GP_SIZES=1` prints container sizes in RIDE-SIZES): malloc in use went 757 → 906 MB, compared with 818 → 981 before. Footprint was 0.70–0.98 GB for the first 600 s and 1.13–1.18 GB in the denser second half, with a peak of 1.30 GB.
- What still grows with distance: resolved landmark entries (`lms` 73 → 150, each holding its footprint input) and `bayCache` entries (2014 → 3988, one per street with parking bays in the held ring). Both are bounded by city size. (Measured in the second pass: 0.1 MB and 0.7 MB. See "long-ride footprint" below.)
- The per-tile tables stay flat: about 9k edges, 62 tiles held per copy, 6.5k nodes.
- Getting steady footprint to 1.0 GB or less would take merging the ride and build CityData copies, or dropping the ground City's `legacy.walls` / `garden` Json for compact structs. (Superseded: see "long-ride footprint" below. The Json was dropped, and the coarse grid and index were shared or trimmed instead of merging the copies.)

**Road-marking order dependence.** In the same build order as the whole-city load, the geometry is identical (14/14). In ahead-first order, only `markings` differs, on tiles that share a street's `bayCache` (city.ts:2155) with a tile built earlier. The TS game builds ahead-first and shares the cache the same way, so this was left as is.

### Memory: long-ride footprint (2026-12-15, second pass)

**Measuring.** `GP_MEMATTR=<sim s>` (port-only, ride_port.cpp `memAttrib`) stops the worker at that sim time, frees the big holders one at a time, prints the malloc-in-use each gave back (`RIDE-MEMATTR`, MB), then exits. These are live bytes, not estimates. `GP_MEMATTR_WAIT=<s>` keeps the process alive afterwards for `leaks` / `vmmap`. paris-centre mobile at 60 s sim, before → after this pass:

| holder | before | after | note |
|---|---|---|---|
| ground City (`g.*`) | 133 (legacy Json 20 + City 113) | 71 | index, legacy, coarse terrain dropped (below) |
| tile nodes (9 drawn tiles: meshes) | 143 | 143 | view-bound; grows with district density (198 at 900 s) |
| ride graph (resident) | 61 | 61 | |
| build / ride CityData terrain | 28 / 28 | 13 / 28 (shared grid) | |
| build / ride CityData index | 19 / 19 | 7 / 1 | |
| grade, edgesIn, tiles, buildingsIn (per copy) | 10, 5, 8 / 3, 3 / 0 | same | |
| sims, map graph, fleets (`simRoot` 32), veg 15, TilePrep+env 11, trams 5, textures 6 | | same | |
| landmark entries `lms` / pending manifest | 0.1 / 3.7 | same | |
| `bayCache` | 0.4 (0.7 at 900 s) | same | |
| rest (Godot itself ~91, statics, unexplained) | 266 | 228 | |
| **malloc in use** | **825** | **689** | |

The suspects named in the polish pass are small: resolved landmarks 0.1 MB, bayCache under 1 MB, the build copy's per-tile data 8 MB. Merging the ride and build CityData copies would save about 30 MB now that the index and terrain are shared, so it was not done.

**Changes** (all port-only; `GP_KEEPLEGACY=1` brings back the old behaviour for everything except the trim and the memo-model fix):
- **Coarse terrain grid shared.** Each of the three copies (ride, build, ground City) read the 2446x1585 grid (15.5 MB) into `pt` and copied it into its Terrain, so there were six copies. `Terrain::t` is now a `shared_ptr<const PackedTerrain>`, and `Terrain::shareCoarse` takes another copy's grid only when it is identical. The `pt` vectors are freed after setup. `ground_distant.h` reads `terrain->coarse()`. This saves about 77 MB.
- **Index Json trimmed per copy.** The ground City builds `railingsOf` / `gardenTiles` / `gardenPlantOf` at start, then drops `legacy` (walls, garden), `tiles` and `dict`. The build copy drops `tiles` once the start is in; it keeps `dict`, which its reader uses. The ride copy drops `dict` at start and `tiles` after DeliveryGlue reads it. Entries are nulled in place, so no held reference moves.
- **Heap trimmed after forgets.** When the worker has forgotten tiles, it calls `geo::trimHeap()` at most once every `TRIM_EVERY_S` (10 s; `GP_TRIMHEAP=<s>`, 0 = off). The trim runs on the worker and takes at most 49 ms; the rider's frame max did not move. macOS otherwise keeps freed pages in the footprint: before this change, fp ran 150–250 MB over malloc in use. Trimming after builds as well, every 5 s, cut the peak a little further but showed up as main-thread step spikes (see the final soak).
- **Per-station furniture models let go** (found with `GP_MEMTRACE`, below). `memoModel` kept every velib station, bike-parking and moto-parking model it built (keyed by count and seed, so one per station), with its built mesh in `MODEL_MEMO`. That was +57 MB for velib and +11 MB for parking over 4 km, about 1 MB per station. `geo::forgetMemoModels` (models.hpp) now drops them, with their `AFFICHES` entry, after each tile build; the next build makes them again. Tile hashes in the deterministic order are unchanged against the previous binary (paris-centre 14/14 exact, san-francisco 9/9).

**Geometry.** `GP_TILEHASH` in the deterministic order (`GP_INDEXORDER=1 GP_DATARING=6 GP_AHEAD=0 GP_NOFIRST=1`), compared against `GP_KEEPLEGACY=1` on the same binary: paris-centre 14/14 sorted and per-part hashes equal, san-francisco 9/9 exact. In one paris `GP_KEEPLEGACY=1` run (parts not hashed), 14/14 exact (order) hashes differed, while sorted hashes and triangle counts were equal. A rerun of both matched exactly. The cause of that order flip is unknown.

**900 s soak** (paris-centre mobile, `--traffic --crowd=2`, headless, nothing else heavy running). fp per sim minute:

| | 60 s | 120–480 s | 540–900 s | peak (`time -l`) | malloc in use 60 → 900 s | max_frame_ms | hold_s |
|---|---|---|---|---|---|---|---|
| before | 469 | 953–1069 | 1078–1187 | **1.32 GB** (1.23 GiB) | 762 → 946 | 34.4 | 19.6 |
| after (intermediate build: index, terrain, trim after forgets) | 448 | 624–779 | 699–903 | **1.01 GB** (0.94 GiB) | 623 → 853 | 33.3 | 13.9 |

`fp_mb` / `heap_mb` are MiB; the peak column is `time -l` bytes. A second 900 s run of the after binary (`GP_MEMATTR=900`) agreed with these figures.

Both: PASS, nan=0, stalls=0, 92–95 tiles built.

**What still grows with distance.** With the first three changes, malloc in use still rose about 230 MB over 4.2 km. A 2700 s soak of that build flattened at 890–995 MB after about 1000 s, with fp 0.94–1.21 GB and a peak of 1.34 GB. 81 s of that was collision tumbles, which are not a streaming cost. `GP_MEMATTR` at 60 s against 900 s split the 230 MB as follows:
- About 55 MB is the drawn tiles' meshes. These are always 9 tiles; the later districts are denser.
- About 8 MB is car shapes (29 → 56 kinds, bounded by the kit).
- About 80 MB was in `rest`, which no holder above accounted for. It also grew with `--traffic=0 --crowd=0`, so it is on the tile side.

`heap`, `leaks` and `malloc_history` attach to the Godot app but never finish. `GP_MEMTRACE=1` (port-only, godot/src/memtrace.h) does the same job:
- It hooks macOS `malloc_logger` and keeps every live block with a 7-frame backtrace in mmap'd tables.
- With `GP_MEMATTR`, it prints the top call sites still holding memory after the frees (`MEMTRACE`, image+offset).
- To symbolise, build with `GP_LINKMAP=<file> scons ...` (SConstruct writes the linker map of the stripped library) and look the offsets up in the map.

60 s against 900 s found:
- **velib and parking models:** +57 MB and +11 MB. Fixed above.
- **Godot internal:** 2 MB blocks inside Godot went from 18 to 29 (+22 MB), but only under the tracer: `gdstatic_end` rose 90.9 → 114.9 with it, and stayed flat without it (92.8 → 90.9; 53.4 → 52.8 with the sims off). Most likely this comes from the tracer's slowdown, not from the ride.
- Everything else in `rest` is flat: the shared coarse grid 18 MB, GardenPlant 9 MB, hand looks 3 MB, avatarkit targets/proxies 17 MB, the route grid 3 MB.

**2700 s soak, final build** (all changes above, 10 s trims after forgets only; paris-centre mobile, `--traffic --crowd=2`, 13.4 km, 234 tiles built, PASS, nan=0, stalls=0):

| sim s | 60–120 | 120–900 | 900–1800 | 1800–2700 | peak (`time -l`) |
|---|---|---|---|---|---|
| fp MiB | 326–656 | 612–799 | 727–860 | 675–939 | **1.03 GB** (982 MiB) |
| malloc in use MiB | 586–653 | 651–762 | 760–853 | 732–821 | |

Malloc in use was 762 / 779 / 792 MiB at 900 / 1800 / 2700 s. It flattens, so the footprint is bounded by the view and data rings, not by distance.

Comparisons:
- The intermediate build (no memo fix) over 2700 s: malloc in use 890–995 MiB after 1000 s, peak 1.34 GB.
- The pre-change 900 s soak: peak 1.32 GB.

Other results:
- max_frame_ms 39.3: one draw frame (`draw=26.7`) and nothing from the sim or the trims. The intermediate build had 34.0.
- tile_build_ms avg/max 257/1440, against 257/1499 for the intermediate build.
- Hold 82.4 s: `loading` 1.4 s and `tumbling` 81.0 s from 45 car collisions, the same as the intermediate build.

Trim cadence:
- I first tried trimming every 5 s after builds as well (108 trims). It reached a 1.06 GB peak, but its 2100–2700 s runs had sim-step frames of 26–48 ms on the main thread, plus one unexplained 119.5 ms frame. A 2100 s run with `GP_TRIMHEAP=0` had none of them (max 37.3, a non-step frame), but its fp went up to 1017 MiB.
- So the trim stays at 10 s after forgets only (46 trims in 2700 s). This run's worst frame owes nothing to the trim (`trim_overlap=0`).
- `TRIM_GOAL_MB` / `GP_TRIMGOAL` caps how much one trim gives back. It is 0 now, meaning all.

**Final smokes** (final build, 60 s, one at a time; all PASS, nan=0, stalls=0, every hold `loading`):

| run | max_frame_ms | hold_s | peak fp |
|---|---|---|---|
| paris-centre mobile | 27.2 | 1.4 | 0.47 GB |
| paris-centre desktop | 32.9 | 1.5 | 1.34 GB |
| san-francisco mobile | 28.4 | 0.9 | 0.21 GB |
| san-francisco desktop | 21.2 | 0.9 | 0.35 GB |

Mobile smokes rerun on the final build: paris-centre 24.1 ms / 1.5 s hold, san-francisco 28.1 ms / 0.9 s hold, both PASS. `check.sh` passes 71/71 (5 s trim build; the final build changes only the trim constant). The paragraphs below were measured on the intermediate build.

**Smokes after** (60 s, one at a time; all PASS, nan=0, stalls=0, every hold is `loading`): paris-centre mobile max_frame 30.3 / 26.2 / 25.6 ms, hold 1.4–1.5 s, peak fp 0.79 GB. paris-centre desktop: 24.1 ms, hold 1.5 s, 1.68 GB (was 2.02–2.19). san-francisco mobile: 28.6 ms, hold 0.9 s, 0.19 GB. san-francisco desktop: 20.8 ms, hold 0.8 s, 0.58 GB. The start hold at the 60 s sample was 1.4–1.6 s with the old binary and 1.3–1.5 s with the new one.

Same binary, old path (`GP_KEEPLEGACY=1 GP_TRIMHEAP=0`) → new, 60 s smokes:

| run | hold_s | load_ms | max_frame_ms | fp at 60 s (MiB) |
|---|---|---|---|---|
| paris-centre desktop | 1.5 → 1.5 | 927 → 954 | 25.1 → 31.5 | 2109 → 1809 |
| paris-centre mobile | 1.6 → 1.4 | 966 → 919 | 23.4 → 20.1 | 1208 → 789 |
| san-francisco mobile | 1.0 → 1.2 | 315 → 398 | 61.4 → 35.3 | 390 → 296 |
| san-francisco desktop | 1.0 → 1.1 | 410 → 410 | 29.4 → 36.2 (22.2 on a rerun) | 631 → 556 |

The max frames move both ways between runs: they are the start-frame `drawSims` bakes (polish pass), and a `GP_FRAMEDBG` rerun of san-francisco desktop had no frame over 30 ms. `check.sh`: 71/71 ok. `RIDE-MEMT` now also prints `trims` and `trim_max_ms`.
