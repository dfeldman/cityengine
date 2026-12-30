# Map memory research — round 1 findings (2026-12-10)

(The round-1 scripts named below — measure.ts, ridebin-test.ts, ride-heap.ts — live in `research/tile-memory/`, which is git-ignored and local to the machine; the production code is `src/city/ridebin.ts`, and the browser tools are `tools/heap-compare.mjs` and `tools/heap-jumps.mjs`.)

Goal: get under iOS's ~384–400 MB tab limit by making map data cheaper to decode and hold, ideally with a
two-part format (typed-array binary + JSON sidecar for flexible fields) so the game can stay on the web.

Measured in Node (V8) with `--expose-gc`, retained = heap after a forced double GC. Absolute numbers will
differ on JSC, but proportions hold. Scripts: `research/tile-memory/measure.ts` (index, ride, tile ring).

```
node --expose-gc node_modules/vite-node/vite-node.mjs research/tile-memory/measure.ts paris-centre 63
```

## Headline: the tiles are not where the map's heap goes

| | file | retained heap | load time |
|---|---|---|---|
| paris-centre **ride-bike.json** → `unpackRide` | 27.0 MB | **94.6 MB** (peak ~140 MB while loading: text + parsed + graph) | 380 ms |
| paris-centre index.json (parsed, `legacy` = 8.6 MB of it) | 10.4 MB | 19.9 MB | 60 ms |
| paris-centre 63 tiles round the densest tile, `MapTile` | 3.4 MB | 5.4 MB | 22 ms parse |
| same 63 tiles, adapted `TileData` | — | 5.5 MB | 33 ms |
| san-francisco ride-bike.json → graph | 6.5 MB | 21.6 MB | 100 ms |
| san-francisco 63 tiles, `TileData` | 3.7 MB | 6.2 MB | 33 ms |

A phone's ring of tiles costs about **6 MB** as parsed JSON plus adapted objects. Even a perfect flat format
saves at most that. Per-tile decoding is quick (≈0.5 ms a tile) and its garbage is short-lived.

The **Paris ride graph is 95 MB retained**, about 130 bytes per point, for 729k points on 60k edges. It is the
largest single map allocation, and it is global, so it is held for the whole ride. `ride-run.json` (treadmill)
is twice the size again (55 MB of text).

### What the 95 MB is (strip-and-remeasure; overlapping, so the pieces sum to more than the total)

| piece | MB | flat equivalent |
|---|---|---|
| `points: {x,z}[]` (729k small objects) | 58.8 | Float32 x,z = 5.8 MB |
| edge objects + nodes + graph maps | 37.7 | SoA columns: a few MB |
| `over: {id,reversed,length}[]` (105k) | 14.8 | Int32 + Float32 = 0.9 MB |
| `heights: number[]` | 8.3 | Float32 = 2.9 MB |
| `name` strings | 1.5 | dictionary index |

A flat ride graph should be around **10–15 MB**, which saves roughly **80 MB retained**. It also removes the
~45 MB load-time spike of text plus parsed JSON, because an `ArrayBuffer` arrives with no parse step.

## What this does not cover yet

- **Downstream of `adaptTile`:** `prepare`, `conformTile`, `city.ingest`, and the map graph built per tile by
  `mapEdges`/`addEdges`. The meshes (CPU vertex copies plus GPU buffers) are what IOS_MEMORY.md found to dominate SF's
  footprint, and no file format touches them.
- **JSC numbers.** Validate with the IOS_MEMORY.md method: a production build, Chromium at 390x844, forced GC,
  and Paris as well as SF.

## Consequence for the format design

1. **Ride graph first.** Binary columns plus a JSON sidecar:
   - `ride-bike.bin` holds the typed arrays: point x/z/h as Float32, per-edge offsets, a, b, width, walk,
     length, kind/surface codes, flags bitfield, `over` as Int32 id and Float32 length.
   - `ride-bike.json` holds dictionaries (names, kinds) and the rare or open-ended fields (`service`, `lane`,
     `ease`, anything added later), keyed by edge index.
   - Consumers: `RideGraph` is used in 6 files, but its edges flow into `city/graph.ts` (12 importers) and
     `e.points` is read in hundreds of places. The cheap migration is to keep the `Edge` API and make
     `points`/`over` lazy getters over the flat arrays, materialized on demand and dropped behind a small LRU
     (the navigator touches only edges near the rider). Rewriting the call sites comes later, if ever.
2. **Index `legacy` next** (water, landmarks, walls: 8.6 MB JSON → ~17 MB heap). Water rings and wall polylines
   go to Float32.
3. **Tiles last.** Small win. Nodes, `terrain` and ring coordinates can become typed arrays, but `applyPatches`
   works on `MapTile` JSON by ref, so ways and refs must stay patchable.

---

# Round 1 prototype: flat ride graph (2026-12-10)

Code: `research/tile-memory/ridebin.ts` (encoder and decoder) and `ridebin-test.ts` (round trip, equivalence and heap).
Converted files go to `research/tile-memory/out/<city>/` (git-ignored). The shipped `public/cities` files are untouched.

```
node --expose-gc node_modules/vite-node/vite-node.mjs research/tile-memory/ridebin-test.ts paris-centre bike
```

## Format

- **`ride-<mode>.bin`** is a set of 8-aligned typed-array columns, viewed straight onto the fetched `ArrayBuffer`
  with no copy and no parse:
  - points: `pOff` u32[E+1], `px`/`pz`/`ph` f32
  - `over`: `oOff` u32[E+1], `oId` f64, `oRev` u8, `oLen` f32
  - booleans: `flags` (true) and `noflags` (explicitly false) as u32 bitfields
  - common numbers as i32/f64 columns
  - common strings as u16 dictionary columns
- **`ride-<mode>.side.json`** holds the column table, the dictionaries, and `extra[edgeIndex]` for rare or
  non-scalar fields (`layer`, `service`, `ease`, `lane`, …).
- **No hard-coded schema.** The encoder files each field by what it holds, so a field the bake adds tomorrow
  lands in `extra` on its own and gets a column once it is common. Tunables at the top: `COLUMN_SHARE`,
  `DICT_MAX`, `CACHE`.
- **Decoded edges keep the existing `RideEdge` API.** Scalars are own properties. But `{...e}`, `Object.keys`,
  `JSON.stringify` and `postMessage` DROP `points`/`heights`/`over`, which are prototype getters. The `...e` sites in
  `city/ridegraph.ts` (198, 295, 363, 510, 704) mostly pass points explicitly, but 510 and 704 need checking if they
  run on the decoded graph at runtime. No in-place writes to edge points or heights were found in `src`. `points`/`heights`/`over` are getters that materialize on first read and are dropped again behind a
  4096-edge LRU. Assigning one pins it, so game.ts's rewrite of heights on model levels still works.

## Results (Node/V8, forced GC; one path per process, holding only the decoded graph: `ride-heap.ts <city> old|new`)

| | JSON + `unpackRide` | bin + sidecar | saved |
|---|---|---|---|
| paris-centre file | 27.0 MB (8.2 gz) | 13.2 MB (6.7 gz) + 0.3 MB | |
| paris-centre retained | **121.1 MB** | **45.7 MB** (13.2 of it is the bin) | **−75 MB** |
| paris-centre load peak (sampled) | +163 MB | +68 MB | −95 MB |
| paris-centre load time | 3035 ms | 1318 ms | |
| san-francisco retained | 27.7 MB | 9.1 MB | −19 MB |
| san-francisco load peak (sampled) | +30 MB | +28 MB | |
| san-francisco load time | 1028 ms | 232 ms | |

(The machine was busy, so read the times as relative. The peaks are sampled at only two points, so the true JSON peak is
higher still. JSC will differ in absolute terms.)

**What this does not do:** it is not an SF fix (−19 MB against a footprint that is mostly meshes and GPU buffers).
Nothing is wired into the game yet. Everything downstream of `adaptTile` is still unmeasured.

Equivalence: every edge field, node and adjacency matches `unpackRide`. All 59,920 Paris edges and all 11,737 SF
edges pass, with coordinates matching to float32 (under 1 mm).

## What must change in the game to bank this

1. **`minimap.setRide([...].map(e => e.points))` (game.ts ~2270)** holds every point as an object, which alone
   undoes the saving. The minimap should take the flat `px`/`pz`/`pOff` columns and draw from them.
2. **Graph consumers beyond game.ts are not audited.** The graph goes on as a `CityGraph` to routing, traffic and
   signs (`g.edges.get(id).points`). `CACHE = 4096` and "the navigator touches only edges near the rider" are
   ASSUMPTIONS. Round 2: put a materialization counter on `Store` and ride with it, and assert equivalence again
   after eviction. Note that `e.heights = undefined` does not stick (the getter re-materializes).
3. **One-off whole-graph sweeps** (`nearestStart`, `nameAt`, `startPoint`, the `rideable`/`streets` sets, the
   model-levels pass at line 470) still work, but each one runs every edge through the LRU (~0.2–0.9 s on this
   machine). Give them flat helpers (a nearest point, over ids) that read the columns directly.
4. **`loadRide`** fetches `.bin` + `.side.json` and falls back to the JSON while old bakes exist. The bake writes both
   files (tools/bake-files.ts).
5. **Ride on a real phone** with the IOS_MEMORY.md method (production build, 390x844, forced GC), in Paris and SF.

## Further savings, if needed

- Nodes are 13 MB for 38k entries (a Map + `{id, at, edges[]}`), and could be columns behind the same kind of
  facade.
- Scalar getters on edges instead of own fields would save about 5 MB more, but spread would then lose those
  fields, so every `...e` would have to be audited first.
- `ride-run.json` (55 MB text, treadmill) is untested; the same encoder should apply unchanged.
- Next targets in order: index `legacy` (~17 MB heap in Paris), then the mesh/GPU side, which is where SF's
  footprint mostly is (IOS_MEMORY.md).

---

# Round 2: wired in, and the next leaks (2026-12-10)

Measured in the browser with **`tools/heap-compare.mjs`**: Chromium at 390x844, `tier=ultra`, forced GC; it reports retained
JS heap, renderer/GPU RSS, GPU buffers and textures, and top allocators. Also **`tools/heap-jumps.mjs`**, which jumps round the
city and reports heap and map-graph size after each hop. Dev-server numbers include ~41 MB of inline source maps, which a
production build has not.

| change | where | saved (Paris, ultra) |
|---|---|---|
| ride graph as columns (`.bin` + `.side.json`, all 30 cities converted; the bake writes them) | city/ridebin.ts, tilestore.ts `loadRide`, tools/ride-bin.ts, bake.ts | retained heap 415 → 355 MB; renderer RSS ~1.78 → ~1.2 GB |
| whole-graph sweeps read columns (start point, nearest named street, rideable set, minimap's whole-city lines) | game.ts, ui/minimap.ts | without this the minimap alone held every point again |
| `nearestOnGraph` on the columns with a 100 m grid (500/500 agree with the sweep; 1.9 ms vs 127 ms a call) | sim/route.ts, ridebin.ts `rideGrid` | first frame 30 s → 19 s (the lazy points had thrashed the LRU) |
| `WallGround` flat (Float64 pieces, int hash of cells, Uint32 runs; only cells in reach; cell grows with reach) | city/wall-ground.ts | 140 → 12 MB for the two instances (Node); 0 differences in 200k reads |
| `wallJoints` → one Float64Array | render/quays.ts | ~12 MB |
| `wetMemo` blockwise instead of two whole-grid Float32Arrays | render/city.ts | ~7 MB |
| water rings' cell classes 2 bits a cell | render/watermask.ts | ~7.5 MB of 10 |
| facade page sets drop their 6 MB staging array once uploaded | render/facade-material.ts | 12 MB (two sets) |
| **the map graph forgets**: each edge counts the kept full tiles that file it; orphans pruned on drop, never one a car or walker is on | game.ts `fileTileEdges` / `pruneMapGraph`, traffic/crowd `edgesInUse` | the leak: 8 jumps took the graph from 2.7k to 27.5k edges and the heap +100 MB |

After the first five rows (before the graph pruning): retained heap **415 → ~267 MB** on load.
| CPU vertex copies of the tree/plant library models and the vases dropped once uploaded (`clearCachedData`; thin instances only need the bounding box) | render/vegetation.ts `TREE_DROP_CPU`, plants.ts, vases.ts | 45 MB after four jumps (404 `LOD#_primitive` meshes); trees verified on desktop tier: 4,984 instances in the Luxembourg, drawn |
| **the street grade forgets**: StreetGrade's corridors leave with the last ingested tile that carries the street; a light tile coming back refiles them | city/grade.ts `remove`, render/city.ts `fileTileGrade` / `forgetTileGrade`, `GRADE_FORGETS` | ~20 MB over ten jumps; A→B→A round trip gives identical heights at 6000 points (tools/.grade-roundtrip.mjs) |

Ten hops round Paris (dev server, retained MB after each hop):

| | start | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| before the grade forgets | 284 | 287 | 299 | 312 | 342 | 339 | 343 | 348 | 359 | 381 | 376 |
| after | 272 | 285 | 292 | 302 | 328 | 322 | 322 | 326 | 331 | 355 | 343 |

Before round 2 the same run went past 500 MB and kept climbing (the map graph alone reached 27.5k edges).

## Production build, before and after (2026-12-10)

`vite build`, served by `vite preview`; Chromium at 390x844, tier ultra, forced GC (tools/heap-compare.mjs, tools/heap-jumps.mjs).
Before is 12aa2e54, the commit before this work; after is 492efa8d plus whatever other sessions had in the working copy.

| | Paris before | Paris after | SF before | SF after |
|---|---|---|---|---|
| retained JS heap at load | 360 MB | **217 MB** | 164 MB | 153 MB |
| peak live heap during load (garbage included) | 816 MB | 634 MB | 308 MB | 318 MB |
| after the jump run (Paris 10 hops, SF 8) | 472 MB | **290 MB** | 280 MB | 232 MB |
| renderer process RSS at load | 1507 MB | 1202 MB | 1343 MB | 1119 MB |
| first frame | 35 s | 15 s | 8 s | 9 s |
| GPU vertex buffers / CPU vertex copies | 193 / 64 MB | 193 / 57 MB | 157 / 62 MB | 155 / 60 MB |
| textures (estimate) | ~167 MB | ~166 MB | ~451 MB | ~345 MB (timing; nothing here changed textures) |

**Correction (later the same night):** the texture rows above count every Babylon `Texture` object, and materials that share one
GPU texture (the facade atlas ×9, the rock maps ×14–17) were counted again each time. Counted once per GPU texture
(heap-compare.mjs now does), textures are **~99 MB in Paris and ~117 MB in SF**. The largest single ones in SF: the US road-sign
atlas and carkit's lettering page, 2048² each (21 MB apiece; at 1024² they would be 5 MB), and the two 256²×24 facade page arrays,
`pages-far` and `pages-roof` (~8 MB each; PAGE_PX in facade-material.ts — 128 on phones would quarter them, but changes how
distant buildings look, so it wants the owner's eye). Flags are 720×375 on phones (82e578fb). The road-sign atlas is now 1024² on the memory-lean tiers (4c112dff). carkit's lettering page is the next one: its
size is `LETTER_CELL` in carkit's src/render/letters.ts (assetkit repo), not exported, so halving it (512×56 cells on a 1024² page,
same 36 labels) is a change to carkit — an option on `Fleet`, say.

The JS heap is no longer the problem in Paris. What is left on iOS is the GPU side (vertex buffers + textures: ~290 MB in
Paris, ~270 MB in SF), the load-time PEAK (634 MB of live heap before a GC, which a phone may not survive even though the
retained figure is 217), and the slow growth listed below.

## Still growing, and still large (heap snapshot diff j0 → j1, `tools/.snapchain.mjs` with `SEL=array MINB=0`)

- **City keeps every street it ever ingested** — `forget` drops buildings, areas, courts and stalls, but not `edgesIn`, `nodes`
  (junction `arms`, ~2 MB at 22k nodes), `edgeSeen`, `raisedIds`, `outlines`, `waterBands`. The same ref-count-by-tile pattern as
  the grade and the map graph would bound them; `edgesIn`/`nodes` feed junction cut-backs across tile borders, so the release has
  to wait until no kept tile's junction reads them.
- **ride graph `nodes[].edges` arrays**: 5.5 MB in 40k small JS arrays — one more CSR column in ridebin.ts.
- **Boxed scalars**: `_Vector3` x/y/z ~10 MB as HeapNumbers, FlatEdge scalars ~3.5 MB.
- **Two WallGround instances** over the same quay walls: they now share their 3.1 MB of pieces (56ad55db); each keeps its own
  cells (2.4 MB each), since one index at the water's 30 m reach would slow the terrain's hot lookup.
- **CPU vertex copies**: riverboats, crowd templates (1cae8c3f) and carkit cars (2a1c005f) now drop theirs on phones:
  at load SF 60 → 23 MB, Paris 57 → 36 MB; the zoo herds too (2eba7c3f, ~6 MB where a zoo is loaded). Left: `midroads` (~3 MB; the busker/entertainer probes ray any visible mesh,
  so dropping it could move where they stand), `pathsoft` (the entertainers ray it), tunnel meshes (tried and left out).
- **GPU side**, which the JS heap does not show: vertex buffers ~193 MB and textures ~167 MB in the production build at
  load. On iOS these count against the same tab limit; this is now the larger half, and SF's footprint is mostly here.
- Dev-only: ~41 MB of `source_mapping_url` strings and ~110 MB of external script source; a production build has neither.

## The load PEAK: what churns (tools/.load-garbage.mjs, Paris ultra, dev server, 2026-12-11)

Sampling heap profile with collected objects kept, page open → first frame: **~7.9 GB allocated**, almost all of it garbage. The
peak (550–630 MB live before a GC) is this churn outrunning the collector, so the fix is fewer temporary objects in the hot loops,
not smaller retained data. Largest sources:

| MB | where |
|---|---|
| 609 | `quad` render/buildings.ts:73 |
| 500 | `wetAt` render/city.ts:1133 (+195 `wetLat` :1192) |
| 451 | `build` render/city.ts:1233 |
| 327 | `planRoute` sim/route.ts:125 |
| 284 | `dropCoincidentFacesSteps` render/landmarks/coplanar.ts:11 |
| 467 | render/shadows.ts:371–373 (`cross`, `half`, the anon above them) |
| 250 | city/model-walks.ts:8 |
| 147 | `modelShadowHullsSteps` render/landmarks.ts:140 |
| 137 | `into` landmarks/paris/louvre-palace.ts:150 |
| 132 | `heightAt` city/terrain.ts:167 |
| 128 | ride graph `get points` city/ridebin.ts:131 — the lazy points re-made during load. Not the cache size: CACHE 16384 gave 120 MB and +12 MB retained, so it stays 4096; the load reads most edges once (the sweep is game.ts after `loadRide`: every foot edge with heights goes through `onLevels(modelLevel, e.points, e.heights)` — it reads all their points, and `e.heights = …` PINS each one it changes. Fix: give each ModelWalkSpec a world-space bounding circle (`at` projected, radius over its levels' corners) and skip edges whose column points (ridebin `rideColumns`) miss every circle; that should also take most of model-walks.ts's 250 MB) |

Each is most likely `{x, z}` objects or small arrays made per vertex or per sample; scratch objects or flat arrays in the top five
would roughly halve the churn.

# Round 3: the whole process, not the JS heap (2026-12-11)

The JS heap was the wrong yardstick. iOS kills a tab on the web process's **physical footprint**, so this round measures that
(`footprint -p`, tools/.footprint.mjs) in WebKit 26.6 (Playwright's build of Safari's engine) and Chromium, production build,
Paris, tier ultra, 390x844.

| | web / renderer process | GPU process |
|---|---|---|
| WebKit, at first frame | 1.4–2.0 GB (peak up to 2.1 GB) | |
| WebKit, settled (+15–75 s) | 1.3–1.4 GB | 650–690 MB |
| WebKit, after simulated memory pressure (`notifyutil -p org.WebKit.lowMemory`) | **~1.2 GB** | |
| Chromium, settled | 1.25 GB (peak 1.45 GB) | ~600 MB |

The retained JS heap (217 MB after rounds 1–2) is a minority of that.

**WebKit web process by category** (dev server, settled): WebKit malloc (libpas: JSC objects and WebCore) **999 MB**, JS VM
Gigacage (typed-array and butterfly storage) 268 MB, JIT code 40 MB, graphics 23 MB.

**Chromium by allocator** (memory-infra dump after a forced GC, tools/.memdump.mjs):
- renderer: partition_alloc 420–477 MB (of which ArrayBuffer partition only 21 MB: the rest is native objects, owner unknown
  yet), webgl context 257 MB, v8 252 MB, malloc 119 MB, canvas 22 MB, cc 30 MB;
- GPU process: ANGLE (the Metal buffers and textures) 487 MB, ioaccelerator 577 MB.

**What switching subsystems off does in WebKit** (`?without=`, one run each, dev server — WebKit's GC timing makes single runs
noisy by ±250 MB, so these are pointers, not numbers): `life,carkit,crowd` −390 MB web / −177 MB GPU; `landmarks` −256 / −122;
`fringe` −170 / −40; buildings, trees+plants, roads each under the noise.

## What this means

- The memory iOS counts is ~3–5× the JS heap, in both engines. The JS work in rounds 1–2 was real but was working on the
  smaller part.
- The biggest unexplained piece is native: ~1 GB of WebKit malloc, ~400 MB of Chrome partition_alloc objects. Candidates: the
  WebGL implementation's own copies (Chrome's renderer reports 257 MB for the context), decoded images, canvas backing stores,
  and allocator high-water marks left by the ~7.9 GB of load churn (libpas and PartitionAlloc keep pages after a peak).
- Next measurements: Chrome's native heap profiler (`--memlog`) for stacks behind partition_alloc; Safari's Web Inspector memory
  timeline on a real iPhone (the only true iOS number); and a one-tile prototype of geometry baked server-side (GLB or a raw
  vertex format uploaded straight to GPU buffers) to see how much of the native and churn cost goes with it.

## Chromium A/B by allocator (forced GC, steadier than WebKit; renderer MB)

| switched off | partition_alloc | webgl | v8 | malloc |
|---|---|---|---|---|
| (baseline) | 430 | 258 | 253 | 110 |
| life, carkit, crowd | 344 | 229 | 219 | 104 |
| landmarks | 413 | 177 | 232 | 106 |
| fringe | 431 | 253 | 252 | 118 |
| buildings | 433 | 254 | 251 | 120 |
| ~35 subsystems (everything optional) | 295 | 112 | 188 | 91 |
| … and the rider | 235 | 109 | 171 | 82 |

So the floor — terrain, tiles, the street graph, the engine and the code — is ~600 MB of the renderer's ~1.1 GB, and most of the
native partition_alloc (~250 MB at the floor) is not any one feature. Heap snapshot of the production page after GC: 416 MB
JS-visible, of which ArrayBuffer data 159 MB, the bundles' source text 40 MB (game chunk 10 MB, buildings 7 MB, plus a 22 MB
`__vite__mapDeps` group), compiled code 34 MB, ride-graph columns 13 MB. The ~250–300 MB of native objects at the floor needs
Chrome's native heap profiler (`--memlog`, unsymbolised in Playwright's build) or Safari's Web Inspector on a device to name.
