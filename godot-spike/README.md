# Godot 4 + C++ performance spike

A research spike, not a port. It answers one question: what frame cost does the game have as native C++ on Godot?
Findings and the porting estimate are in `docs/archive/GODOT-SPIKE.md`.

## What it is

- `tools/dump-scene.mjs` rides the real game in headful Chrome to steady state and measures the Babylon baseline. It
  then dumps every built mesh (GPU read-back where the CPU copy was freed), the camera path, and the traffic's street
  graph to `../godot-tools/dump/<name>.{json,bin}`. That folder is outside the repo, and a dump is 0.7–0.9 GB.
- `src/` is a GDExtension:
  - `city_bench.cpp` loads a dump into Godot meshes and multimeshes, replays the camera, and reports stats or runs the
    demo HUD;
  - `traffic.cpp` is C++ traffic, the per-frame shape of `src/sim/traffic.ts`;
  - `crowd.cpp` is a C++ crowd using the dumped avatar-kit bodies.
- `project/` is the Godot project (Mobile renderer, 0.87 render scale, as the web build).

## Setup (once, macOS arm64)

The toolchain lives in `~/godot-tools`, outside the repo:
- Godot 4.8-stable, `Godot_v4.8-stable_macos.arm64.zip` from github.com/godotengine/godot releases, unzipped there.
- `godot-cpp` at tag `godot-4.5-stable`. Bindings are forward compatible, so they run on 4.8.
- `brew install scons`.

```bash
cd ~/godot-tools/godot-cpp && scons platform=macos arch=arm64 target=template_release -j8
```

```bash
cd godot-spike && scons platform=macos arch=arm64 target=template_release -j8
```

```bash
~/godot-tools/Godot.app/Contents/MacOS/Godot --headless --path godot-spike/project --import
```

The import registers the extension. It may print a crash backtrace at exit; that does no harm.

For iOS (compile check only), add `DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer` and use
`platform=ios arch=arm64 ios_simulator=no`, in both folders. Running on a device needs Godot's export templates and a
signing identity.

## Run

The dev server must be on :5200. Each of these takes about 5 minutes.

Dump the Louvre slice:
```bash
node godot-spike/tools/dump-scene.mjs --out=../godot-tools/dump/louvre
```

Dump a busy boulevard:
```bash
node godot-spike/tools/dump-scene.mjs --at=48.8735,2.3290 --out=../godot-tools/dump/opera
```

Measure Babylon only:
```bash
node godot-spike/tools/dump-scene.mjs --nodump
```

Tile build time with and without a JIT (`--jitless`):
```bash
node godot-spike/tools/tile-build-time.mjs --secs=240
```

Babylon's GPU with real against plain materials:
```bash
node tools/perf/ab-headful.mjs --phases=godot-spike/tools/phases/plain-materials.mjs --settle=150 --secs=8 --reps=3
```

The Godot benchmark prints one `GODOT_RESULT` line per configuration:
```bash
godot-spike/tools/bench.sh 20
```

The demo runs on the Opéra boulevard dump (`opera4`: textures, real crowd skinning, float road colours, instance paints; grass mask copied from opera2; after a new dump run `tools/car-roles.ts <dump>` and copy a `.grass.*` pair or run `tools/dump-textures.mjs --maskonly`), with the ported shaders, bloom and FXAA:
```bash
godot-spike/tools/demo.sh
```

It drives the dump's real carkit car models through the C++ traffic. For the Louvre slice (box cars, since no carkit
car was in its dump):
```bash
godot-spike/tools/demo.sh ~/godot-tools/dump/louvre
```

Demo keys:
- `1` replays the Babylon camera;
- `2` is free fly (WASD, Q/E, right-drag to look, Shift for fast);
- `3` chases a car, `N` the next car;
- `Esc` quits.

Bench flags (after `--`):
- `--dump=<path>`, `--secs`, `--warm`, `--label`;
- `--traffic=<cars per km>` and `--range=<m>`;
- `--crowd=<walkers per km>` and `--crowdrange=<m>`;
- `--shadows=1`, `--fog=0`, `--skip=<name prefixes>`;
- `--realshaders=1`: the ported game shaders (`project/shaders/`) instead of stand-ins: cartoon, facade, road variants and sky;
- `--post=1` for bloom, FXAA and the game's colour grade;
- `--view=fx,fz,h,tx,tz` to stand the camera like `tools/look-at.ts --from/--at` (Babylon x, z) for side-by-side checks; `--hud=0`;
- textures: `tools/dump-textures.mjs` (or dump-scene, which calls the same `tools/tex-capture.mjs`) writes `<dump>.tex/`, `<dump>.tex.json` and the grass mask `<dump>.grass.{png,json}`;
- `--shot=<png>`;
- `--rider=<path>|0` (the player capture, default `~/godot-tools/dump/rider`; make it with `node godot-spike/tools/rider-dump.mjs` while the dev server runs);
- `--demo=1` with `--cam=0|1|2`, `--car=<n>`, `--demoshot=<png> --shotat=<s>`.

Tile streaming (`--tiles=<dir>`, instead of `--dump`): `<dir>/index.json` lists the 200 m tiles (`t_<tx>_<tz>.json/.bin`, each a standalone dump) plus `global.json/.bin`;
`tex/`, `tex.json`, `grass.png/json` are shared. The global file loads once; tiles within `--view-tiles` (Chebyshev, default 3) of the camera stream in nearest
first and are freed beyond `view+--unload-extra` (1). File read, JSON and vertex arrays run on `WorkerThreadPool` workers (`--tile-workers`, 2); Godot meshes and
nodes are built on the main thread in `--tile-budget-ms` (4) slices per frame; materials are shared across files by name+shader+look.
- `--route="x1,z1;x2,z2;..."` (Babylon x, z) flown at `--route-speed` m/s (8), `--route-eye` m above ground (2.5), `--route-mode=pingpong|loop`; key 2 is free fly, key 1 back to the route;
- `--preload=<r>` builds the (2r+1)^2 tiles around the start synchronously (1); `--stream-from=<s>` start of hitch counting (1); `--view=...` works as for a dump;
- `--height-window=<cells>` (1024) and `--height-interval=<s>` (1): the near-grass height texture is a window around the camera on big maps;
- output: a `TILE` line per tile (worker ms, main-thread ms, worst slice), `HITCH` lines for frames over 50 ms, and a `GODOT_TILES` JSON line (tile times, `worstStep`, `streamUpdMax`, `worstFrame`, `hitch33/50`);
- crowd, carkit and bus meshes must sit in the global file (they feed singletons built once); in a tile they are skipped and counted in `lateKitSkipped`;
- traffic and the crowd's street graph come from `index.json`'s `traffic` block. Demo: `demo.sh x --tiles=<dir> --route=...`.

## Caveats

- vsync is enforced by the macOS display driver, so fps reads 60. Compare the per-frame milliseconds.
- Without `--realshaders=1` materials are stand-ins. With it, the ported shaders take fixed looks (see docs/archive/GODOT-SPIKE.md).
- Traffic and crowd reproduce the per-frame cost shape only, not the game's behaviour.

## The game's own shaders (`--bjs`)

**Make the shaders**

1. Capture the game's shaders with either tool:
   - `node tools/fx-dump.mjs` captures one view and writes `~/godot-tools/fx/opera`.
   - `tools/dump-tiles.mjs` captures at every stop and merges into `<tiles>/fx`; pass `--nofx` to skip it.
2. Translate: `node tools/bjs2godot.mjs --fx=<fx dir>`. It writes `project/bjs/*.gdshader` and `<fx>/godot.json`.
3. Check that everything compiles: from `project/`, run `Godot --path . --headless --script res://../tools/shader-check.gd` and grep the output for `SHADER ERROR`.

**Flags**

- `--bjs=<fx dir>`: materials with a binding use the translated shader.
- `--nobjs=a,b`: materials whose name contains one of these keep the hand-made path.
- `--groundpass=1` (default): Babylon rendering groups 0–2 are drawn in the transparent pass, in group order. Group 2 writes depth.
  - `--grounddepth=all` makes every group write depth. It is for debugging.
- `--prewarm=1` (default): every binding's material and its ground variants, and the hand-made `.tres` shaders, are built at load. This takes about 5 s and stops shader-build hitches while streaming.
- `--split=30000` (default): static meshes over this many triangles are cut into spatial patches on the tile worker. `--split=0` keeps them whole.
- `--tilepools=1` keeps the game's moving pools frozen in the tiles. By default, cars and bikes are skipped when `--traffic>0`, and the people pools and two-wheel riders when `--crowd>0`.

**Shot tools**

- `tools/babylon-shot.mjs --view=x,z,eye,tx,tz` takes the same view in the browser.
  - A city_bench `--shot` prints `SHOTVIEW` with that pose.
- `tools/graph-route.py <tiles> x1,z1 x2,z2 [--car]` prints a `--route` that follows streets: the shortest path on the tile set's traffic graph.
- `--trees=1` (default): trees from the export's tree kit (`index.json` `trees`, plantings per tile), tiered by distance as the game does. `0` leaves them out. Exports made before 2026-12-12 have frozen tree pools in the tiles instead.
- `--viewy=eyeY,targetY`: absolute camera and target heights for `--view` (compare-view passes the game's).
- `--workermesh=1` (default): mesh surfaces are packed on the loader thread (`add_surface_from_arrays` there; only the GPU upload waits for the render thread). `0` packs them on the main thread, as before.
- `--far-from=3` (default): tiles this many rings away or more use their `_far` variant, if the export has one (`dump-tiles --far=3`, the default). This is Babylon's own mid-ring stand-ins. `0` draws every tile in full.
- `--visrange=prefix=m,...`: a distance cut-off per mesh family. The defaults cover street furniture, café diners, signs and near tree LODs.
