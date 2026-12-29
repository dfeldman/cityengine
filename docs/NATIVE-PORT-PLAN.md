# Plan: the whole game as a native C++ package (2026-12-13)

**Goal.** Ship the game as a native app (iOS first, then macOS, Windows, Android). It builds its world at run time from
the bake's data, as the web game does. It does not ship pre-built meshes of the city.

**Starting point.** The Godot spike (`docs/GODOT-SPIKE.md`, `godot-spike/`) showed:
- native rendering costs about a tenth of Babylon's CPU per frame;
- the game's GLSL translates to Godot shaders mechanically;
- a 2 km × 2 km area runs at 80–95 fps on an M4 from exported meshes.

That export route is now a test fixture only. Everything it drew from mesh dumps has to be built natively.

## 1. What ships

| shipped | source | size |
|---|---|---|
| Bake output, as today: tile JSON (or a binary form of it), ride graph, terrain heights, farmass, region config | `tools/bake.ts`, unchanged | ~43 KB a tile in JSON; binary perhaps half |
| Shared assets: textures (KTX2), facade atlases, signs and affiche atlases, kit GLBs (statues, Modly models, aircraft) | `public/`, as today | a few hundred MB |
| The native binary: engine, builders, sim, shaders, UI | this plan | tens of MB |

No per-tile meshes. A city is then about its bake size plus shared assets, roughly the web build's download.

## 2. Architecture

- **Engine: Godot 4 with a C++ GDExtension**, as in the spike. Godot supplies the renderer (Mobile and Forward+),
  iOS and Android export, input, audio and UI. All game code is C++ in the extension. GDScript is used only for menus,
  if at all.
- **One geometry layer, `geo::`.** A small C++ library with the vocabulary the TypeScript builders use:
  - `MeshBuilder`, prisms, extrusions, roofs, polygon clip and triangulate, CSG;
  - vertex colours and `uv2` tags, merging, thin instances.

  Every builder writes into it. It hands Godot finished `ArrayMesh` surfaces on a worker thread; the spike's
  `--workermesh` path already does this.
- **Tile pipeline:**
  1. On a worker: read tile data and run the builders, giving per-family vertex streams.
  2. Still on the worker: pack them into `ArrayMesh`.
  3. On the main thread: attach, within a per-frame budget.

  Steps 1 and 2 replace `stepJob` in `city.ts`. Step 3 already exists in the spike.
- **Shaders:** the 24 GLSL sources are translated once by `bjs2godot.mjs`, then kept and maintained as Godot `.gdshader`
  files in the repo. They are not re-captured from a running game.
- **Determinism:** every builder takes its seed from the same inputs as in TS (tile key, way id), so native and web
  produce the same city. This is what makes the verification below possible.

## 3. The verification harness (build first)

Porting 290k lines only works if every piece can be checked automatically against the TypeScript it replaces.

- **Golden geometry.** A Node tool runs one TS builder on fixed inputs, through the Vite import hook as the spike's tools
  do, and writes its output: per-mesh vertex count, bounding box, quantised triangle hash, and the vertex streams.
  - The C++ unit runs the same inputs through the same comparison: exact count, bounding box within 1 mm, a hash of
    triangles quantised to 1 cm, and a per-vertex error histogram where hashes differ.
  - Inputs come from real tiles in the cite-mini and paris-centre bakes.
- **Golden shots.** Matched Babylon and Godot images of the same view, using `compare-view.sh` and `babylon-shot.mjs`
  from the spike, scored with a perceptual diff and run per district for overall look.
- **Sim traces.** Seeded traffic, crowd and ride runs logging state every N frames in TS and C++, diffed. Use the
  `traffic-soak` style.
- **CI.** Every ported module carries its golden tests. A module counts as done when it matches on the reference tiles,
  not when it looks right.

## 4. Workstreams

Line counts are from `src/` today, excluding tests.

### A. Core geometry library (`geo::`) — about 8k lines of TS behind it

The landmark kit and the tile builders share it: `render/buildings.ts` MeshBuilder, `landmarks/kit.ts`, `fit.ts`,
`parts.ts`, `tower.ts`, `common.ts`, polygon clipping (`vendor/`), triangulation, CSG.
- **Port by hand, line by line.** Use Clipper2 and earcut.hpp in place of the JS libraries, after confirming identical
  output on the golden set (or port the JS versions if not).
- Everything else depends on it, so it comes first.

### B. Tile builders — about 45k lines (`render/` minus drawing glue, `city/`, `map/`)

`city.ts` (7.5k) and what it calls: buildings, roofs, facades, roads, carriageways, junctions, pavement, ground and
grass masks, bridges, quays, tunnels, fringe, plantings, parks, lamps, signs, arcades, passages, cemeteries, sports and
the rest.
- **Port by hand in dependency order, district-type by district-type**, so playable areas grow: Paris Haussmann
  streets first, then parks, river and bridges, then SF.
- Each builder is a pure function from tile data to geometry, so they port and test one at a time.
- Measured cost to beat: the JIT web build takes a median of 1.4 s of CPU per tile. Native C++ should be several times
  faster, on worker threads.

### C. Landmarks — 210k lines in 1,156 files

Too large to port by hand, and **mostly mechanical code over a narrow API**. The imports are dominated by `buildings.ts`
(1,244 files), `fit.ts` (1,030), `kit.ts` (780), `models.ts`, `common.ts` and `cartoon-material.ts`. Direct `Mesh`
or `MeshBuilder` calls are rare.
- **Route: a TS-to-C++ translator for the builder subset**, with model-assisted fix-ups:
  1. Write a translator on the TypeScript compiler API that handles what the builders use: numbers, arrays, objects
     as structs, closures, loops, and calls into the kit. It emits C++ against `geo::`.
  2. Run it over all 1,156 files. Files it can't translate cleanly go to a Sonnet subagent with the failing file, the
     kit headers and the golden test. Batch it the way monument agents are batched today, up to 5 at a time.
  3. A landmark is accepted only when its golden geometry matches.
- Once translated, **new landmarks are still written in TS** and translated in CI. Authors keep the current workflow
  (`look-at`, `site-sheet` and the rest).
- **Fallback for the hardest few percent.** These are files that resist translation, such as heavy CSG or generated
  tables. Ship their meshes as assets, about 0.07 MB a tile on average. This is the only place a generated mesh would
  ship, and it is a bounded, named list, not the city.

### D. Kits — about 20k lines (`../avatarkit`, `../assetkit/*kit`)

People, cars, birds, critters, dogs, signs.
- Port the generators to C++ on `geo::`, golden-tested like B.
- Crowd bodies are already baked to vertex-animation textures; the bake stays and the loader is ported.
- The rider (skinned, 22 morphs) maps onto Godot's `Skeleton3D` and blend shapes.

### E. Runtime systems — about 15k lines

Drawing and life systems in `render/`: vegetation tiers and leaf map, traffic and crowd drawing, shadow blobs, lamps
and night pools, birds, critters, aircraft, boats, flags, rain, posters, entertainers, ivy, litter.
- The spike already has working C++ versions of trees, the leaf map, blobs, traffic and crowd drawing to start from.
- The rest port module by module.

### F. Simulation — about 7k lines (`src/sim`)

Ride physics, traffic, crowd, navigation, signals, ride graph.
- Port line by line and check with sim traces.
- It must keep the hands-off requirement: the game runs indefinitely with no input.

### G. Shaders — 24 sources

- Convert `bjs2godot.mjs`'s output into maintained `.gdshader` files: cartoon, facade, road variants, water, sky,
  grass, litter, leaf map, baked crowd and the others.
- Godot's own post-processing replaces Babylon's.
- Tier switches (Low, Medium, High) become shader defines, as the `#if X > 0` rule already does.

### H. Game shell — about 12k lines (`game.ts`, `ui/`, top-level)

Loop, modes, HUD, menus, telemetry, trainer input (Bluetooth FTMS on iOS through a small native plugin), tours, settings.
- The UI is DOM today, so it is rewritten in Godot Control nodes.

### I. Data path

- A binary tile format: the same content as the JSON tile, as flatbuffers or a custom LE layout, written by a new last
  stage of `tools/bake.ts`, plus its C++ reader.
- Farmass, ride graph and terrain readers.
- Streaming from R2 with an on-device cache.

## 5. Phases

| phase | content | result |
|---|---|---|
| 0. Harness | golden geometry, shots and traces tools; CI | every later step is checkable |
| 1. Core | `geo::` (A), binary tile format and reader (I), shaders as `.gdshader` (G), spike engine shell | blank city with terrain and shaders |
| 2. First district | Haussmann street builders (B part), trees and leaf map (E), sim (F), rider (D part) | rideable Opéra area built natively; compare with the spike's mesh-dump fixture |
| 3. All tile builders | rest of B, rest of E | all of paris-centre and SF without landmarks |
| 4. Landmarks | translator, mass translation and fix-up, fallback list (C) | full cities |
| 5. Kits and life | rest of D and E | crowds, animals, aircraft, boats |
| 6. Shell and platforms | H, iOS trainer plugin, Android, store packaging | shippable |

Phases 3–5 can run in parallel once phase 1 is in: they share only `geo::`.

## 6. Effort

| workstream | TS lines | route | rough effort |
|---|---|---|---|
| A core geometry | ~8k | by hand | 3–4 weeks |
| B tile builders | ~45k | by hand, golden-tested | 3–5 months |
| C landmarks | ~210k | translator plus model fix-ups | translator 4–6 weeks; fix-up 1–2 months of supervised batches |
| D kits | ~20k | by hand | 1–2 months |
| E runtime systems | ~15k | by hand, spike as base | 1–2 months |
| F simulation | ~7k | by hand | 3–4 weeks |
| G shaders | 24 files | translated, then hand-kept | 2–3 weeks |
| H shell and UI | ~12k | rewrite | 1–2 months |
| I data path | — | new bake stage and reader | 2–3 weeks |

These estimates assume model-assisted work with golden tests doing the checking. The long pole is B. A and the harness
gate everything.

## 7. Risks and decisions

- **Two codebases during the port.** The web game keeps changing, so every port is against a moving target.
  - Mitigation: golden tests run against `master` in CI and flag drift.
  - Decide early whether new features freeze in TS or are written twice.
- **Exactness of clipping and triangulation.** Small differences in polygon libraries change every building's
  triangles. Settle this in phase 1, and port the JS libraries if Clipper2 and earcut.hpp don't match.
- **Translator coverage.** If clean translation of the landmarks falls below about 70%, the fix-up cost grows.
  Measure on a 50-file sample first, in the first week of phase 4.
- **Tile build time on phones.** The web build needs 1.4 s of JIT CPU per tile. Measure native build time on an iPhone
  in phase 2. If it is too slow, the fallback is a lower-detail near ring, not shipping meshes.
- **Shader maintenance.** Once the shaders are hand-kept, GLSL changes in the web game must be ported by hand. Keep
  `bjs2godot.mjs` to regenerate a diff for review.
- **Godot itself.** The spike found nothing blocking. Keep the renderer use plain (no exotic features) so a later move
  to a custom Metal or Vulkan renderer stays possible.

## 8. First concrete steps

1. Golden-geometry tool for one builder (`buildings.ts` prism walls) and its C++ counterpart; prove exact match.
2. `geo::` MeshBuilder and polygon library choice settled on 20 real tiles.
3. Translator prototype on 50 landmark files; measure clean-translation rate.
4. Binary tile format plus reader; load paris-centre tile data in the spike shell.
