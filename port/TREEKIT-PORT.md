# treekit port — on-device tree generation (2026-12-13)

Code `port/geo/treekit/{rng,np,curves,spine,mesh,tree,lod,species}.hpp` (+ `ziggurat_tables.hpp` generated, umbrella `geo/treekit.hpp`). Golden `port/golden/treekit.py` (+ `treekit_ziggurat.py`). Test `port/tests/treekit_test.cpp`.

    PY=/Applications/Blender.app/Contents/Resources/5.2/python/bin/python3.13   # has numpy; never starts Blender (bpy stubbed in the golden)
    $PY port/golden/treekit.py both        # detail (32 trees, full meshes, ~15 s) + all (every library tree, ~4 min)
    clang++ -std=c++17 -O2 -ffp-contract=off -Ibase -Igeo -Itests port/tests/treekit_test.cpp -o port/build/treekit_test && port/build/treekit_test [detail|all|both] [mutate]

## Survey
- **Pipeline** (assetkit `tools/treekit`, 1.8k lines): species JSON (+`extends`, `--set`, library jitter via `resolve_relative`) -> `build_tree` (trunk, leaders, levels by distribution/whorls, envelope pruning, leaf cards or conifer fronds) -> `fit_budget` (LOD0 triangle fit) -> `derive_lod` x3 (`apply_lod` keep flags) -> `assemble` (tube sweeps + cards into flat arrays). ALL of that is pure Python + numpy. Blender (`blendkit.py`, `genkit.build_one`) only wraps the arrays: `from_pydata`, vertex colours, custom normals, material nodes, glTF export, previews. No modifier, decimate, UV unwrap or bake anywhere: UVs are computed in `tube`/`card`. So the port stops at no gap: the "pre-Blender mesh" IS the mesh.
- **Variants**: `deciduousgen` (500 trees, 10 species), `conifergen` (180, 7), `bushgen` (120, into public/plants), cityengine `sftrees` (105: 18 species + `tt:`/`ttc:` extends, `compact`, `set`). `plantgen` (flowers, grasses, palms, cacti; `plantkit.py` 332 lines + `paint.py` 832 texture painter) reuses curves/spine/mesh/rng but is a separate generator: NOT ported.
- **RNG**: `np.random.default_rng([seed, level, node, purpose])` per node, so every stream is SeedSequence -> PCG64 (XSL-RR 128/64) -> `uniform`, `normal` (ziggurat, tables read out of the numpy binary), `integers` (buffered 32-bit Lemire, with the has_uint32 half-word state). Reimplemented in `rng.hpp`; 100k normals sum matches to the last digit. No Python `random` in the geometry (only `library.py` uses it, to WRITE library.json, which is data).
- **Outputs**: 3 LODs, each a bark mesh (pos, normal, uv, rgba) + leaf mesh; materials are texture lookups by species keys (`bark`, `leaves_page`, `snow`, `season`), not generated here.
- **Textures are files, not code**: bark = Poly Haven CC0 photographs (diff/arm/normal 512 jpg), leaf/needle pages = atlases composited by `pages.py` (PIL) from fetched Poly Haven model textures. Not reproducible on device; ship as shared textures (the GLBs already reference them by hash). public/trees/textures 36 MB (all seasons, snow), sftrees 29 MB.

## Exactness
- C++ vs Python: 32 trees x 3 LODs, 2.32 M checks, **0 mismatches, max abs error 1.9e-14** (eps 1e-9; indices/counts exact). Resolved species specs (extends, compact, set, library `set` list) compare equal as JSON. All 905 library trees (deciduous 500, conifer 180, bush 120, SF 105): node and leaf counts, triangles per LOD and bounds all equal (0 mismatches).
- Python vs the shipped GLBs (closest comparable stage, `glb_compare` in each case JSON): triangle counts per LOD AND `index.json` bounds equal for all 905 shipped library trees (GLB vertex-level check on 29); vertex positions match the GLB at 1e-2 for 99.8-100 % (the rest is float32 storage and Blender re-welding). So the shipped library is reproduced, not approximated.
- Mutation check: `treekit_test detail mutate` (seed+1) gives 94k mismatches, so the test bites.
- Risky spots that happened to hold: `np.sum` pairwise (spine length, `np_sum`), `np.interp` (`interp1`), `np.argsort` ties (std::stable_sort, index order), libm `sin/cos/log1p/exp` (numpy may use its own SIMD sin/cos; 1 ulp, harmless at eps 1e-9 but a threshold flip is conceivable on other platforms: re-run `all` on device targets).
- Approximate by design: none in geometry. Differences from the GLB are only float32 rounding and vertex order.

## Size and speed
- Generator: ~100 KB machine code (arm64 -Os, whole path), species JSON 58 KB minified (35 files; ~15 KB gzip), library tables 0.1-0.15 MB for 500 trees (or just (species, seed, set-list) per used tree). ~0.2 MB total.
- Per tree (all 3 LODs): 3-8 ms on the Mac (32 trees incl. comparing 2.3 M values: 0.2 s). Peak memory <1 MB per tree; 66 SF models generate in <0.5 s, so generate at tile-load or behind a loading screen, cache in RAM only (no persistence needed; "no computed caching" rule).
- GLB library today: 228 MB trees + 57 MB plants (web); per city 7 MB (Paris mini, 20 models) to 29 MB (SF mini, 66 models), 285 MB all. Texture sets per city stay: ~4-9 MB PNG/JPEG (Paris: 3 broadleaf pages ~1 MB each, spruce needles 2 MB, 3 barks x 3 maps ~1.2 MB; SF ~15 pages), ~1.5-3 MB as ASTC/ETC2. Net: 7-29 MB per city -> ~2-9 MB (textures only) + 0.2 MB generator; the 3 LOD vertex data lives in RAM/GPU (LOD0 ~1-5 k tris x 20-70 models = a few MB).

## Gaps / next
- Native glue: upload `MeshData` (flat arrays; y-up conversion is (x, z, -y) as the glTF exporter did; v flip 1-v for glTF-style UV; vertex colours are float rgba) and apply materials (bark PBR, leaf alpha-mask 0.5, double sided, `surface_render_method` dithered).
- Not done: plantgen (flowers, tussocks, palms, cacti; its `paint.py` also paints textures), `season` leaf pages (art swap only, geometry identical), `snow` winter bark texture (geometry path covered: oak_004).
- Placement still needs the library table to pick species/seed/jitter per planting; port `library.py` only if per-planting variety beyond the baked 500 is wanted (it uses Python `random`: replicate MT19937 + `random.uniform/choice` then).
- Paris-species note: `assetkit/public/trees` is deciduousgen + conifergen, both covered. Chosen species per region stay in `flora.ts` (already in `trees.hpp`).
