# Vegetation port (trees, plants, palms) — status 2026-12-13

Code: `port/geo/veg/{palms,trees,plants}.hpp`. Goldens: `port/golden/veg.ts` (+ `veg.vite.config.ts`, `veg-stubs/`). Tests: `port/tests/veg_palms_test.cpp`, `veg_test.cpp`.

    npx vite-node -c port/golden/veg.vite.config.ts port/golden/veg.ts -- city=cite-mini tiles=60     # sf-mini tiles=24 also writes veg-palms.jsonl
    clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/veg_test.cpp -o port/build/veg_test && port/build/veg_test sf-mini

## Survey (src/render + src/city)
- **Trees are GLBs**, not procedural: 680 library files (`assetkit/public/trees`, 228 MB, 3 LODs each; `public/sftrees` = SF species) chosen by `flora.ts` per region. Only PALMS are procedural.
- **Placement is baked**: `city/plantings.ts plantCity` + `park-planting.ts` + `zone-planting.ts` run at bake time; the result is `tile.plantings` (x,z,height,spin,park+2*form), already in `tile.hpp`. NOT ported (bake-only). `street-trees` (SF register), `thickets`, `deckPlantings` likewise.
- **Runtime trees** (`vegetation.ts`): `layer().build` = unpack -> `infill.ts thicken` (x3 canopy satellites by hash) -> `cleared` (landmark clearings). `load()` builds model pools (picks by species weight, palms, form pools); `seat()` picks the model by `plantHash` and scales by height/top; `plant()` buckets by LOD tier with a detail budget (MAX_FULL 50 / MAX_LIGHT 300), far crowns past 350 m (Paris), `collapseFarTiers` shares the median model's LOD2.
- **Runtime plants** (`plants.ts`): `plantTile` = a 4.5 m hashed lattice over park/grass areas, kept off paving (Carriageways) and thinned/walled by `woodAt` of the tile's trees; zone shrub rules (`PlantZones.shrubs`); model pick by hash; shrub "core" mound mesh.
- **Palms** (`palms.ts`): `palm(kind,seed,lod)` pure geometry, 6 kinds x 3 LODs, trunk/collar/leaves builders (textures `public/palms/*.png`, 1.7 MB).
- Not in this layer: `topiary.ts` (clipped balls/cones, called from garden.ts/landmarks), `roses.ts`/`flower-gardens.ts` (garden.ts + landmarks), `garden.ts` plants (J6), `shadows` under trees (render only).
- Babylon-only: GLB import, material merge/freeze, thin-instance buffers, `castShadows`, `foliageLights`, `makeCrown` leaf-material probe.

## Ported (exact; eps 1e-9, matrices bit-equal as float32)
- `palms.hpp`: `palm()` for all kinds/LODs, seeds `1000*family + i*7919`; `palmSeed`, `palmLeafTexture`, `palmTextures`. All `r()` calls hoisted in source order.
- `trees.hpp`: `unpackPlantings`, `plantHash`, `thicken`, `Flora` (paris, sf incl. palmChance/formAt/districtOf from districts.json), `Vegetation::load` (pools, `ordered` Set semantics, collapseFarTiers), `build`, `cleared`/`clear`, `seat` (Float32 `Matrix.Compose`), `plant(focus)` (tiers, budget, borrowed LOD2 rescale, crown matrices), `makeCrownMesh`.
- `plants.hpp`: `plantTile`, `bedPlanting` (code only, deck use), `woodAt`, `PlantZones` (shrubs/allShrubs order), `Plants::load/build/update` (picks, matrices, core matrices), `makeCoreMesh`.

## Goldens and results
- Harness runs the REAL `Vegetation`/`Plants`/`palm` under NullEngine with a stub GLB loader (alias in `veg.vite.config.ts`) and stub terrain `3 sin(.013x)+2 cos(.017z)` (mirrored in the test; real terrain is `terrain_test`).
- cite-mini (Paris, 52 tiles): 4,223 trees seated, 12,669 LOD instances (3 eyes incl. far crowns), 148 plants, 248 plant instances: 0 mismatches / 319,549 checks.
- sf-mini (24 densest tiles): 21,525 trees (19 palm models, 25 form pools), 67,809 LOD instances, 17,438 plants (zones), 34,876 plant instances: 0 / 2,292,444.
- palms: 72 builds (6 kinds x 4 seeds x 3 LODs), 81,648 vertices: 0 mismatches. A thickness mutation (3 -> 2) gives 34k mismatches, so the test bites.

## Not covered / gaps
- Call-site only: quay `setTrees`, `addDeck`, `addPlants`/named landmark plants (`Planted.species/dy/raw`), the real game's clearings (one synthetic ring tested), game terrain grade hooks, `?veg=` thickness other than 3.
- Native renderer must map `Model.part[tier]` ids to instanced mesh groups; a palm's trunk/collar/leaves share one matrix list under the trunk id (test aliases them).
- `grass-mask.ts` (per-tile byte raster of lawn types, 238 lines) and `grass-near.ts` (shell/card geometry in vertex shader, shaders already in port/shaders) were surveyed but NOT ported. `topiary.ts` (267), `roses.ts` (308), `flower-gardens.ts` (235) not ported (builder-called geometry).

## Mobile note
- Instancing is already how it works: ~1 matrix (64 B) per tree; 21k trees = 1.4 MB. Keep thin instances per (model, tier).
- Asset size is the cost: library 228 MB (trees) + 57 MB (plants). Paris cite-mini needs 20 tree models = 7 MB + 9 plants 0.7 MB; SF mini 66 models = 28.7 MB + 13 plants 0.9 MB. Ship per-city packs of only the picked species; LOD0 is ~1,100 tris, LOD2 ~190-500.
- Native should skip LOD0 on mobile (start at LOD1), always use crowns past ~150 m (`farCrowns` is Paris-only on web), and replace far crowns with a cross-billboard impostor atlas per species; palms' LOD2 (8-22 fronds) already fits an impostor.
- Plants: 148-17k per 24 tiles at ~900 tris each, the heaviest layer (web thins by distance only in Paris `woodWalls`); on mobile thin everywhere (90 m full, 180 m one in three) and drop the core mound.
