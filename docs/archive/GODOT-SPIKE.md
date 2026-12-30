# Godot 4 + C++ spike (2026-12-10)

**Question:** how much faster would the game be as native C++ on Godot, and how hard is the port? The motivation is
iOS: the web build hits performance limits there, and Babylon Native on iOS runs its JavaScript with no JIT.

Code is in `godot-spike/` (README there). Nothing is committed.

## Answer in brief

- **CPU per frame drops about tenfold.** Godot spends about 1 ms of render CPU on the same meshes (Godot ~820 draws,
  Babylon 650–775) for which Babylon spends 20–33 ms in `scene.render`. Traffic and crowd sims drop about 5–10 times.
  - Louvre: Babylon's whole loop is 31–36 ms of JS. Godot is 2.7 ms on the main thread with traffic and crowd.
  - Opéra: Babylon 28–49 ms (two runs), Godot 3.1 ms.
  - With the unported game logic projected (below), a native frame is about 4–6 ms of CPU.
- **The game then becomes GPU-bound, so fps is decided by the ported shaders and the resolution, not the CPU.**
  - In Babylon, swapping every material for one plain lit material cuts GPU time from 16.5 to 10.9 ms, so the real
    shaders add about 50%.
  - With the game's shaders ported line for line, **Godot's GPU time is 6.2–8.0 ms on the M4** (measured), against
    Babylon's 16.5 ms with its real materials. The ported shaders are cartoon, facade, road (5 variants) and sky.
  - So a native frame on the M4 is limited by neither CPU nor GPU at 60 fps. Today's figure is 19–28 fps.
- **iOS.** Against **Babylon Native**, native wins outright. Babylon Native runs the JS with no JIT: V8 without a JIT
  costs 3.1 times here (110 ms of JS a frame, 8.7 fps on the M4 itself), and JSC without a JIT was 14 times slower on
  micro-benchmarks (`docs/NATIVE.md`).
  - Against **today's iOS build** (Safari, with a JIT, `ultra` tier), the gain on a phone is unmeasured. On the M4 the
    `ultra` slice's CPU falls from 12.6 ms of JS to about 1.5 ms in Godot, so a phone would end up GPU-bound.
  - Native also escapes Safari's ~384 MB WebContent memory kill (`docs/NATIVE.md`).
- **A 2 km × 2 km area runs from exported meshes (2026-12-12).** Godot streams the Opéra–Louvre area, 100 tiles, from meshes
  exported out of the running game. It draws them with the game's own GLSL, translated automatically for 277 materials,
  and runs its own traffic, crowd, trees and leaf litter.
  - On the M4, a 2.6 km ride with 80 cars and 60 walkers gives 80–95 fps, with GPU time 8–9 ms. The worst loading step
    on the main thread is 14–18 ms. Those figures are from rides at a load average of 10–15; other sessions shared the
    machine, so treat them as ±30%.
  - Matched shots match the game closely at street level (pavement, markings, buildings, trees). The remaining
    differences are listed in the sections below.
  - The raw export is 23 MB a tile, 2.8 GB for the area, and packs to about 1 MB a tile (1 cm quantisation plus zstd). That puts
    paris-centre at roughly 3 GB of tiles, so shipping pre-built meshes is practical without porting the builders.
- **The port is large but bounded.** About 50–60k lines of runtime TypeScript and 24 shaders need rewriting, the tile
  builders being the hardest part. Streaming pre-built tile meshes (3–5 MB per dense tile, ~3–4 Mbit/s while
  riding) would take the builders off that list. The 205k lines of landmark builders and the whole bake pipeline can stay in
  TypeScript as an offline asset pipeline. Details in "How hard is the port".

## Method

The comparison has to be like for like, so the Godot side does not rebuild the city from map data. It loads exactly
what Babylon built:

1. `godot-spike/tools/dump-scene.mjs` rides the real game (headful Chrome, Auto tier, Paris, Louvre start, hands-off
   `mode=debug`) for 150 s to steady state. It hides the skinned meshes (rider), then measures 30 s of Babylon:
   - render-loop JS;
   - `scene.render` alone;
   - `traffic.update` and `crowd.update`;
   - GPU time from a timer query;
   - draws.

   It records the camera path every frame, then dumps every enabled mesh: world matrix, vertices (read back from the GL
   buffers when the tile builders have freed the CPU copy), sub-meshes, material keys, thin instances and instances.
   It also dumps the traffic's street graph and signal controls.
2. A GDExtension (`godot-spike/src`) builds a Godot ArrayMesh, MeshInstance or MultiMesh for every Babylon mesh. It
   keeps Babylon's mesh granularity, so draw counts match: about 820 in Godot against 650–775 in Babylon. Godot does
   its own culling. The extension replays Babylon's camera path and reports per-frame figures:
   - main-thread CPU (thread CPU clock, so the vsync wait is excluded);
   - CPU across all threads;
   - GPU (Godot's own measure);
   - draws.
3. Traffic and crowd are re-implemented in C++ with the same per-frame shape as `sim/traffic.ts` and `sim/crowd.ts`:
   - Traffic: per-frame lane, box, toward and near indexes; IDM following; signal aspects; swept-box junction checks.
     Cars are drawn as per-shape multimeshes (body, glass, four wheels, lights) with far stand-ins.
   - Crowd: groups, pavement offsets, oncoming sidestep, spatial-hash separation. It uses the dumped avatar-kit
     bodies, drawn as one multimesh per variant, with a vertex shader doing baked-animation-style bone texture fetches.

   These are approximations, not ports, so their timings are indicative.

The display enforces vsync (60 Hz) while the window is on screen, so Godot's fps mostly reads 60. The comparison is
therefore milliseconds per frame.

## Results (M4 MacBook Air, 1252×736 render, Louvre slice)

### Babylon (WebGL2 / ANGLE Metal, Chrome, Auto tier), steady state, rider hidden

| run | fps | loop JS ms | scene.render ms | traffic ms (cars) | crowd ms (walkers) | GPU ms | draws |
|---|---|---|---|---|---|---|---|
| A (scons build running) | 29.0 | 32.4 | – | – | – | 11.5 | 775 |
| B | 42.0 | 20.4 | – | – | – | 17.2 | 645 |
| C | 25.2 | 36.0 | 25.9 | 1.1 (43) | – | 11.9 | 752 |
| D | 26.1 | 31.0 | 19.7 | 1.5 (71) | – | 29.2 | 747 |
| E | 22.5 | 36.0 | 25.9 | 1.3 (85) | 1.1 (132) | 31.5 | 695 |
| F | 20.8 | 35.0 | 25.2 | 1.3 (78) | 1.1 (140) | 20.8 | 690 |
| without `life` (no traffic or crowd) | 34.3 | 22.3 | 17.3 | – | – | 22.6 | 602 |

Run B is unexplained: it had the same mesh count as A. Across all runs, Babylon's loop JS is 20–36 ms.

### Godot 4.8, Mobile renderer (Metal), same slice and camera path

| config | main-thread CPU ms | all threads ms | render CPU ms | GPU ms | sim ms | draws |
|---|---|---|---|---|---|---|
| static slice | 1.5 | 2.5 | 0.7 | 14.0* | – | 820 |
| + traffic (85 cars) | 2.4 | 3.7 | 1.1 | 8.3 | 0.20 | 821 |
| + crowd (196 walkers) | 2.7 | 3.9 | 1.0 | 7.3 | 0.20 + 0.23 | 821 |
| + directional shadow map | 4.0 | 5.7 | 1.9 | 15.3 | 0.24 + 0.25 | 939 |
| stress: 606 cars, 5,145 walkers | 8.0 | 9.2 | 1.6 | 33.9 | 0.82 + 4.5 | 821 |

\* The first run's GPU reading is unstable (7–14 ms across runs).

### A busy street (Boulevard Haussmann by the Opéra, `--at=48.8735,2.3290`)

The Louvre path has no cars in frame, so near-car rendering was not exercised there. This second dump and baseline
are on a trafficked boulevard.

| engine | loop / main-thread CPU ms | render ms | traffic ms (cars) | crowd ms (walkers) | GPU ms | draws |
|---|---|---|---|---|---|---|
| Babylon, run 1 | 49.2 (19.1 fps) | 33.0 (scene.render) | 3.7 (164) | 1.8 (297) | 35.1 | 733 |
| Babylon, run 2 | 28.3 (27.9 fps) | 15.4 (scene.render) | 2.7 (173) | 1.4 (266) | 24.4 | 716 |
| Godot, Babylon's cars frozen in place | 2.0 | 0.9 | – | – | 6.5 | 853 |
| Godot, C++ traffic and crowd (Babylon's `carkit` cars skipped) | 3.1 | 1.0 | 0.38 (245) | 0.35 (380) | 7.0 | 868 |

### The `ultra` tier (what iOS runs today), Louvre

| engine | CPU ms (loop JS / Godot main thread) | render ms | traffic ms (cars) | GPU ms | draws |
|---|---|---|---|---|---|
| Babylon (Chrome, `?tier=ultra`, dpr 1, 1440×847) | 12.6 (59.5 fps, vsync) | 7.2 (scene.render) | 1.2 (42) | 8.2 | 279 |
| Godot, static | 1.3 | 0.6 | – | 2.8 | 507 |
| Godot, C++ traffic (`carkit` skipped), two runs | 1.5–1.6 | 0.6 | 0.18–0.20 (82) | 2.8 | 508 |

Godot ran uncapped here (window off-screen): median frame 3.0 ms. The `ultra` tier has no crowd, and it was run at
dpr 1 on the Mac. A phone's own numbers (Safari, smaller GPU) need a device.

### How much of Babylon's GPU time is its shaders

`tools/perf/ab-headful.mjs --phases=godot-spike/tools/phases/plain-materials.mjs`: Louvre, steady state, three
alternating reps of 8 s.

| phase | fps | loop JS ms | GPU ms | draws |
|---|---|---|---|---|
| real materials | 42.7 | 20.1 | 16.5 | 741 |
| every opaque material swapped for one plain lit StandardMaterial | 46.2 | 19.0 | 10.9 | 672 |

The real shaders add about 5.6 ms (+50%). This ride was another of the faster Babylon runs (like run B), which shows
the run-to-run spread again.

### Godot with ported shaders (measured)

The ported shaders live in `godot-spike/project/shaders/`. They are line-for-line ports of `render/cartoon-material.ts`,
`render/facade-material.ts`, `render/road-material.ts` (five variants: carriageway, pavement, grass/ground, trail,
asphalt trail) and the sky dome. Each is unshaded, with the game's own lighting, fog, noise and texture fetches, on the
default desktop path.

- They are switched on with `--realshaders=1`.
- A mesh family picks a variant through `<shader>-<family>.tres`.
- Traffic draws the dump's real carkit car models.

Alternating runs, with traffic and crowd on:

| slice | GPU ms, stand-ins | GPU ms, ported shaders | main-thread CPU ms |
|---|---|---|---|
| Louvre (83 cars, 196 walkers) | 5.4 / 6.3 | 6.5 / 6.2 | 2.3–3.5 |
| Opéra (~248 cars, ~390 walkers) | 6.1 / 6.2 | 8.0 / 7.9 | 3.8–3.9 |

Simplifications in the ports:
- **Fixed looks.** The cartoon port uses the landmark look (stone and flood) everywhere, and only its static vertex
  variant is ported. The facade port draws every building in the haussmann wall page, so other styles look haussmann.
  It fakes the per-building seed and foot height (no uv2 in the dump).
- **Skipped paths.** Traced shop interiors, LITTER (High only), grass types other than the default, and wet or night
  states.
- **Glass tints.** The dump stores vertex colour as bytes, so facade glass-tint codes are lost.
- **Textures.** Loaded as lossless PNGs, not KTX2: about 58 MB of facade atlas in VRAM.

### Full-fidelity run (opera2 dump)

`opera2` is a fresh Opéra dump. Besides the geometry it carries:
- the colour textures of every Standard/PBR material, read back from the GPU (`tools/tex-capture.mjs`);
- the crowd's skinning data, baked-animation texture and hair textures;
- the game's grass mask (`window.__grassMask`, a one-line debug global in `src/game.ts`).

On top of the ported shaders above, Godot then draws:
- **Trees and plants** with their real bark and leaf textures (alpha cut-out).
- **Near grass** with its card and shell shaders, placed by the game's own grass mask, on ground heights from the
  dump.
- **Walkers** with the JS crowd's real skinning: four bones per vertex from the baked animation texture, coloured per
  part like CrowdTint, with hair texture. The C++ crowd simulation still moves them. Colours are a per-walker palette,
  not the dumped instance colours.
- **Cars** from the carkit bodies, painted per car, with turning wheels. Buses are still boxes.
- **Bloom and FXAA.**

Alternating runs, traffic 80, crowd 60:

| | main-thread CPU ms | all threads ms | GPU ms |
|---|---|---|---|
| stand-in materials | 3.2–3.7 | 4.3–4.9 | 6.9–7.9 |
| everything on | 4.0–4.1 | 5.5 | 9.6–9.7 |

So the full-fidelity native frame on the M4 is about 4 ms of CPU and 10 ms of GPU. That's 60 fps with room to spare,
against Babylon's 19–28 fps at the same spot. Bikes, prams and skaters in the crowd aren't drawn.

### Closer to the game's look (opera4 dump)

Comparing Godot and Babylon at the same view (`--view=fx,fz,h,tx,tz`, the same framing as `tools/look-at.ts --from/--at`)
turned up these differences, now fixed:
- **Ground draw order.** Babylon draws the ground in render groups with depth cleared between them (pavements under
  roads and markings, whatever their heights). The ported shaders now take a `groundLayer` per mesh that pushes
  lower groups back along the view ray. Babylon's colour-less occluder copies are hidden.
- **Lost road data.** The road shaders' vertex alpha is a signed half-width in metres, which the 8-bit dump clipped,
  breaking lanes, kerbs and markings. The dump now writes float colour where needed (`colf`).
- **Texture filtering.** Mipmaps and 4× anisotropic filtering are on for the ported textures.
- **Colour grade.** A port of `render/grade.ts` (exposure, saturation, contrast, vibrance, tone curve, split tone,
  vignette) runs as a full-screen canvas pass. Godot's own fog is off under the ported shaders (they fog
  themselves). Bloom only takes the bright parts, at the game's threshold.
- **Cars.** `carkit.gdshader` ports carkit's material: paint, roof, glass with sky reflection and glint, lamps.
  Face roles aren't in the dump, so `tools/car-roles.ts` rebuilds each dumped body with carkit's builder and
  writes `carkit.roles.bin`; rerun it after every dump. Parked cars and the game's bus model take their per-copy
  paint (`instColor`, dumped as `tinst`), and the C++ traffic drives the bus model instead of boxes.

Everything on (opera4, traffic 80, crowd 60): main thread 4.0 ms, all threads 5.4–5.5 ms, GPU 9.3–10.3 ms.

Still different:
- carriageway cobbles where Babylon shows them at that view;
- bus liveries and car lettering;
- night and wet states;
- shop interiors.

Why Godot's GPU time is lower than Babylon's for similar shaders is not established. Babylon also draws the
depth-cleared ground groups and occluders and runs post passes (grade, FXAA); Godot draws one forward pass.

### Babylon without a JIT (the Babylon Native-on-iOS question)

Chrome with `--js-flags=--jitless`, Louvre, 360 s settle (steady state):

| | loop JS ms | scene.render ms | traffic ms | crowd ms | fps |
|---|---|---|---|---|---|
| with JIT (runs C–F) | 31–36 | 20–26 | 1.1–1.5 | 1.1 | 21–26 |
| jitless | 110 | 58 | 4.3 | 3.3 | 8.7 |
| ratio | ≈3.1× | ≈2.3× | ≈3.3× | ≈3× | |

This is V8's interpreter, which is not JSC's. JSC with `useJIT=false` measured 14 times slower than its JIT on the
micro-benchmarks in `docs/NATIVE.md`, so 3 times is a floor for iOS, not a forecast. An early jitless run that was
not at steady state (6.6 fps, 135 ms) is not used.

### What Babylon's 25 ms of `scene.render` is

A CPU profile (`tools/perf/ab-headful.mjs --cpuprof=10`, Louvre, steady state). That run went slower under the
profiler (65 ms loop, 14.9 fps), so use it for shares only. Shares of the whole frame:

- `scene.render`: **67%**, nearly all engine internals:
  - `_evaluateActiveMeshes` 24% (static-cull's candidate walk is 7% of that);
  - rendering groups 36%: material `isReady` and `bind`, uniform uploads, draw calls.

  Game callbacks inside it (`clearBehind`, `passageAt`) are about 3%.
- Game logic outside it: **about 24%**. Crowd 4.6%, life 3.2%, terrain heights 3%, birds 1.7%, traffic 1.3%, the rest
  small.

So the like-for-like comparison is Babylon's ~20–25 ms of engine render CPU against Godot's ~1 ms of render CPU
(about 2 ms of main thread with nothing else running), for the same meshes and camera path. Godot culls in C++, sorts and draws through Metal without per-draw
JavaScript, and needs no `isReady` or `bind` walk.

### Projecting the native frame

| part | Babylon today (Louvre) | native estimate | basis |
|---|---|---|---|
| engine render (culling, submission) | 20–26 ms | 1–2 ms | measured in Godot on the same meshes |
| traffic + crowd | 2.2–2.6 ms | 0.4–0.5 ms | measured (C++ approximations, so indicative) |
| other game logic (rider, camera, terrain, birds, tile scheduling, HUD) | ~8–10 ms | ~1–2 ms | assumes the same 5–10× as the sims |
| **CPU per frame** | **31–36 ms** | **~3–5 ms** | Opéra: 28–49 ms against ~4–6 ms |

Tile building (a median of 1.4 s of JS per tile, spread over frames) moves off the main thread in native code, so stutter
should fall too. That is not measured.

### iOS

- The GDExtension builds for iOS arm64: `scons platform=ios arch=arm64 ios_simulator=no`, giving
  `libcitybench.ios.template_release.a` (iOS, min 12.0).
- Not done, owner steps:
  - Godot's export templates (1.35 GB) and an Xcode project;
  - a signing identity and a device (this Mac has neither, see `docs/NATIVE.md`).

  The simulator is not a fair performance test.
- Extrapolation, unmeasured:
  - **CPU.** A recent iPhone's CPU core is roughly 80–90% of an M4's, so a native frame's 4–6 ms of CPU becomes about
    5–7 ms.
  - **GPU.** The GPU is several times weaker than the M4 Air's: at 6–8 ms on the M4 with the game's shaders, perhaps
    20–30 ms on a phone at the same resolution. Frame rate will therefore be set by shader cost and render scale. The web build's iOS `ultra` tier already cuts content for this, and native keeps those levers.
  - **Babylon Native.** Without a JIT, its CPU alone would be 110 ms or more a frame on an M4-class core. That rules
    it out.
- Memory was not assessed. The Godot demo's footprint (1.7 GB) is mostly the dump's geometry, 18 M triangles of it
  Babylon's ground-occluder chunks, which a native build would not need.

## How hard is the port

### Code that exists today (lines of TypeScript)

| part | lines | what it is |
|---|---|---|
| `src/render/landmarks` | 205k | procedural builders for unique buildings |
| `src/render` (rest) | 58k | tiles to meshes (`city.ts` 7.4k), buildings, bridges, roads, shaders, crowd and traffic drawing, effects |
| `src/city` + `src/map` | 18k | map format, tiles, terrain, graph, facades, planting |
| `src/sim` | 7k | ride, traffic, crowd, navigation, signals |
| `src/game.ts` + `src/ui` + rest | 15k | game loop, HUD, menus, modes |
| kits (`../avatarkit`, `../assetkit/*kit`) | 20k | avatars, cars, birds, critters, dogs, signs |
| GLSL in TS strings | 24 files | cartoon, road, facade, water, sky, grass, baked crowd and more |

### What has to become C++ (or Godot shader language), and what need not

| part | route | effort | why |
|---|---|---|---|
| Landmarks (205k lines) | **Keep in TypeScript, run offline**, bake to mesh files | small: exporter plus a loader | They are static geometry, which this spike's loader already reads. Average about 0.07 MB per tile quantized, but heavy around big monuments: the Louvre ring is 2 M triangles. The total download for a city needs measuring. |
| Tile builders (`city.ts`, buildings, roads, ground, fringe) | port to C++, or stream pre-built meshes (an embedded no-JIT JS engine is too slow) | large (port) to small (stream) | See "Tile builders: three routes". |
| Simulation (traffic, crowd, ride, navigation, signals) | port to C++ | medium: about 7k lines, direct translation | The spike's approximations took a day. The real ones need the same behaviour, so port line for line and check against `traffic-soak`-style determinism. |
| Kits (avatar, car, bird, critter, dog) | geometry generation in C++, or bake variants offline | medium | The crowd already draws baked bodies, and a fixed set of variants can be exported like landmarks. The rider (skinned, 22 morphs) needs Godot's Skeleton3D and blend shapes. |
| Shaders (24 GLSL files) | rewrite in Godot shading language | medium: GLSL-like, mostly mechanical | Not done in the spike: every GPU number here is for stand-in materials. |
| Game loop, HUD, menus, modes, trainer input | rewrite (GDScript is fine for UI) | medium | The UI is DOM today. |
| Map format, terrain, tiles index | port the readers | small to medium | The JSON tiles can stay as they are. |
| Bake pipeline (tools/) | stays in TypeScript | none | It is offline. |

#### Tile builders: three routes

1. **Port to C++.** About 20–25k lines (`city.ts` and what it calls). This is the biggest single item.
2. **Keep them in TypeScript in an embedded JS engine on a worker thread: ruled out.** Measured with
   `godot-spike/tools/tile-build-time.mjs`, which wraps the city's `stepJob` during a hands-off Louvre ride:
   - with the JIT, a tile takes a median of 1.4 s of JS (p90 2.5 s; 6 tiles);
   - with V8 jitless, 14.2 s (1 tile in 5 minutes), about 10 times slower;
   - JSC without a JIT will be no faster.

   A new row of three near tiles arrives about every 29 s at riding speed, which leaves about 10 s per tile, and that
   is on an M4-class core.
3. **Build tiles in the bake and stream the meshes.** Measured from the dump, quantized and Brotli-compressed, a dense
   near tile (369k–554k triangles) is **3.0–5.4 MB**, and an empty one 0.13 MB. The JSON tile is ~43 KB.
   - At riding speed (7 m/s, 200 m tiles) a new row of three near tiles every ~29 s is about **3–4 Mbit/s**.
   - Hosting is perhaps 10–30 GB per city.
   - This removes the port entirely, but costs bandwidth and storage, and every bake rebuilds meshes. A mesh codec
     such as meshopt would cut it further.

Rough size: about 50–60k lines of runtime TypeScript to rewrite (about 30–35k if tiles are streamed), plus 24 shaders. The 205k lines of landmarks and all
the tools stay as an offline TypeScript pipeline.

### What the spike did not test
- Tile building and streaming cost: it loads a finished ring, so it measures steady state only, not stutter.
- The real materials, textures, AO, bloom and the depth-cleared ground scheme: GPU figures are not comparable.
- The rider (skinned, morphs), birds, aircraft, entertainers as live systems: they are frozen geometry in the dump, or
  hidden.
- A device: this Mac has no signing identity, so the iOS figures above are extrapolations.


## The player on the bike (2026-12-11)

The rider was missing because the scene dump hides every skinned mesh. It now has its own capture, `godot-spike/tools/rider-dump.mjs`:
- loads the game and stops the render loop;
- steps `Rider.update` by hand through three pedal strokes with an explicit crank angle, at the origin, heading 0;
- samples the last stroke 32 times into a matrix palette: the avatar kit's 21 bones (each times the body's world matrix), then one entry per bike part;
- holds the wheels still while sampling.

Its output is `~/godot-tools/dump/rider.json` plus textures; it needs `window.__rider` (one line in `game.ts`, next to `riderReady`).

`godot-spike/src/rider.cpp` skins the body and bike in a vertex shader from that palette, blending two frames, the same way the crowd does:
- the legs follow a cadence from the speed (`rider.ts`: speed × 9 rpm, held between 40 and 110);
- the wheels turn about their centres from the road speed;
- the lean comes from the turn rate (clamped at 0.35 rad);
- the face parts are dropped, as the game hides them from the chase camera.

The bench has no ride model, so the rider is placed from the replayed camera using the chase offset recorded at capture, and faces the way it moves. It is on by default; `--rider=0` turns it off and `--rider=<path>` loads another capture. It is hidden in car-chase mode.

Cost: about 56k triangles in 12 draws. The Opéra run with the rider measured GPU 8.4 ms and main thread 1.4 ms, inside the earlier range, so the rider costs nothing measurable.

Not ported:
- the hands' morph targets (the grips);
- steering the bars;
- the tumble;
- first-person view.

Each capture picks the avatar preset the game picked, so look and hair vary between captures.

![rider](shots/godot-spike-rider.png)

## The game's own shaders, translated (2026-12-12)

The hand ports covered six shader families. All the others are now translated automatically from what the game itself compiles, so Godot draws with the game's own shader code and uniform values.

**Pipeline**

1. `tools/fx-capture.mjs` reads data from the running game in Chrome:
   - the GLSL each effect was linked with (`gl.getShaderSource`);
   - every material's uniform values, captured while one frame renders;
   - its textures, as PNG or raw float.
2. `tools/bjs2godot.mjs` rewrites each effect as a Godot `.gdshader` and writes `godot.json`, which names each binding's shader, parameters and textures. It handles:
   - matrices and the left-handed to right-handed flip;
   - camera-position and time uniforms, which become Godot globals;
   - attributes, mapped to `CUSTOM0..3` and `INSTANCE_CUSTOM`;
   - the language differences: mutable globals, shadowing, `uint` shifts, matrix and vector constructors, built-in names, overloads, and `return` in `vertex()`.

   `tools/shader-check.gd` compiles every output shader as a check.
3. The loader (`--bjs=<fx dir>`) gives every mesh whose material has a binding the translated shader. It skips copies whose shader lost per-copy inputs (crowd animation, car paint), which keep their hand-made materials.
4. `tools/dump-tiles.mjs` captures shaders at every export stop and merges them into `<tiles>/fx`, so a large area gets its own bindings.

**Babylon behaviour that had to be emulated**

- **Render groups.** Babylon clears depth between rendering groups 0, 1 and 2, so a later ground layer paints over an earlier one whatever its height. For example, the grass layer lies up to 0.5 m above the road, and pushing depth can't hide that at street-level angles.
  - Ground meshes in those groups use a `BJS_GROUND` shader variant drawn in Godot's transparent pass, ordered by `render_priority`. Godot draws higher priority later.
  - They are depth-tested against buildings. Only group 2 writes depth, so markings and asphalt still sort by depth among themselves.
  - The sky dome goes first in that pass, without depth.
- **Multiply blending.** Babylon's alpha mode 4 (multiply), used by the soft shadows, maps to `blend_mul`. Under plain alpha blending those shadows drew as white patches.

**Streaming**

- Decoding images on the main thread caused hitches of 250–1000 ms when a tile appeared. Tile workers now decode and mipmap textures into a shared cache, so the main thread only uploads them.
- The worst streaming step fell from 87–270 ms to about 25–32 ms, with at most one frame over 33 ms in a 30 s ride at 10 m/s.

**Streaming hitches, second pass**

After the image decoding moved off the main thread, the slow steps left were first-use costs:
- building a shader or material the first time a tile needed it (30–140 ms even for a 4-triangle mesh);
- uploading a 150 k-triangle facade block in one step.

Two changes:
- **Prewarm.** Every translated binding, with its two ground variants, and the 20 hand-made shaders are built at load. This takes about 5 s once.
- **Split.** Meshes over 30 k triangles are cut on the worker into patches on a 30 m grid.

Result: the worst main-thread streaming step is 7.9 ms, and no frame went over 33 ms in a 30 s ride at 10 m/s with 244 cars and 289 walkers. Before these changes the worst step was 118 ms.

**Texture arrays**

`fx-capture` now reads 2D arrays layer by layer through a framebuffer: the 50 facade pages and the two 24-layer shop-interior and window sets. The loader builds a `Texture2DArray` from them.

**Still open**

- About 25–45 ms of per-tile material setup (`resolve_materials`) still runs in one step. It could be spread out one material per step.
- The far crowd and car pools are frozen at export time. Godot's own traffic and crowd replace them when enabled; the car kit and crowd bodies now go to `global.json`.

**A 2 km × 2 km area (10 × 10 tiles round the Opéra, 2026-12-12)**

The export took 15 minutes. It is 2.4 GB of tiles at 24 MB per tile, plus 187 MB of global data, all raw float32 with no compression.

**The ride:** 2.66 km of streets at 12 m/s, with 80 cars, 60 pedestrians and the translated shaders. A 7 × 7 ring of tiles is resident, which is 15–22 M triangles.

| Run | fps | GPU ms | p95 ms | frames over 33 ms | worst streaming step |
|---|---|---|---|---|---|
| First ride | 36 | 15.8 | 69 | 735 of 4384 | 1686 ms |
| Distance cut-offs by family (`--visrange`) | 50 | 15.7 | 31 | 123 of 4603 | 53 ms |

**Problems found, and the fixes**

- **Instance-uniform overflow.** Every translated shader declared `groundLayer` as an instance uniform, which uses one slot per mesh, and Godot's buffer ran out. It is now a material uniform, and the buffer is raised to 65536.
- **GPU overload.** The GPU was overloaded ("timeout waiting for fence"), and uploads waited on it for up to 1.7 s. The cause is that each exported tile holds every detail layer, whereas Babylon builds detail only one to four tiles out. Per-family visibility ranges fix it; the defaults are street furniture 320 m, café diners 220 m, near tree LODs 160 m and 420 m, and signs 200–260 m.
- **Ground pass cost.** The ground pass costs about 3.5 ms of GPU and 300 extra draws at Place de la Concorde, because transparent-pass meshes are not merged.

**Still to do**

The remaining frames over 50 ms happen with no streaming in flight, so they are GPU spikes. The next steps would be LODs for facades beyond 400 m, and merging each tile's ground layers into fewer draws.

**Shipping size:** see the note below. The raw dumps are a test format, not what would ship.

**Shipping size**

As exported, Paris-centre (about 2,500 tiles) would come to 50–70 GB. With standard compression it would be about 3–8 GB:
- quantised positions and normals;
- 16-bit indices;
- meshopt plus zstd;
- shared instanced parts instead of baked copies.

The intended route is still to port the tile builders to C++ and ship only the bake data. That is hundreds of MB, as today. Baked meshes would be shipped at most for landmarks.

**Far variants: Babylon's own distance detail (2026-12-12)**

From ring 3 out, Babylon does not draw full tiles. It draws mid-ring stand-ins: simplified building blocks with roofs ("fringe"), simplified roads ("midroads") and the landmarks. A far tile holds 6–10 meshes and 5–30 k triangles, against about 300 k for a full one.
- **Export:** `dump-tiles --far=3` (the default) also writes `t_x_z_far` for each tile while it sits three rings from a stop.
- **Loading:** the loader (`--far-from=3`) shows the far variant from ring 3 on. It loads it a ring early, then swaps when the full tile leaves or before the full tile is built.

Same 1.4 km ride over a 6 × 6 pilot. Only 17 of its 36 tiles had a far variant, because the area's edge rings get none:

| | fps | GPU ms | p95 ms | frames over 33 ms |
|---|---|---|---|---|
| `--far-from=0` (all tiles full) | 58 | 14.3 | 33 | 3.7% |
| `--far-from=3` | 104 | 7.3 | 16 | 0.9% |

Matched shots at the same route time look identical near the camera.

The full 10 × 10 (`opera10f`: 2 km × 2 km, 100 tiles, 44 far variants, 2.8 GB, 580 s export). The ride follows the same 2.6 km street route at 12 m/s, with traffic 80 and crowd 60, for 90 s:

| | fps | GPU ms | p95 ms | frames over 33 ms | worst main-thread step |
|---|---|---|---|---|---|
| `--far-from=0` (all tiles full) | 40 | 16.3 | 47 | 10.6% | 64 ms |
| `--far-from=3`, run 1 | 67 | 11.6 | 25 | 1.5% | 62 ms |
| `--far-from=3`, run 2 | 58 | 12.5 | 19 | 0.6% | — |

The two far runs differ as much as successive rides always do. The earlier `opera10` ride without far variants ran at 50 fps. Far variants cut the frames over 33 ms from 10.6% to 0.6–1.5%. The GPU numbers are not clean: other sessions' Chrome instances shared the machine, and later rides with identical settings measured 17 ms on the GPU. Treat the GPU column as noisy; the hitch counts held up on every ride. The GPU is still the limit, at 12 ms on an M-series Mac. On an iPhone it would be about 2–3× that, so the next cuts are on the GPU side: facade LOD, fewer ground-pass draws and lower near-ring tree density.

Two fixes from matched shots in the big area:
- **Soft route path:** the game rebuilds `pathsoft` round the rider, and each export stop captured another copy. Up to 8 copies at 16% opacity stacked into an opaque cream strip down the street. The loader now keeps each triangle of those overlays once (`dedupe_` in `city_bench`).
- **Ground height:** Godot's height grid (eye, traffic, crowd, rider) recorded only the corners of ground triangles. A street's triangles run tens of metres between corners, so the 4 m cells between them read 0, about 2 m under the road at the Opéra test view. The loader now also samples inside each ground triangle every 2 m (`GROUND_SAMPLE_M`), leaving out the city-wide sea plane at −33 m. A `--view` camera re-seats itself once its tiles have loaded. `babylon-shot.mjs` also prints the game camera's absolute heights, and city_bench takes them as `--viewy=eyeY,targetY` for exact matches.
- **Known difference:** from high up, the game draws a city-wide distant massing layer (`farmass.bin`) past the loaded rings. The export doesn't hold it, so aerial views in Godot end in flat ground at the export's edge. At street level the game hides that layer too.

**Meshes packed off the main thread.** The remaining 12–60 ms loading steps were Godot's `add_surface_from_arrays` on 30k-triangle building patches. That call converts the arrays to Godot's vertex format on whichever thread calls it, and queues only the buffer upload. The loader now calls it on its worker (`--workermesh=1`, the default). Same 10 × 10 ride, back to back:

| | worst main-thread step | worst main-thread frame cost | steps over 12 ms | frames over 33 ms |
|---|---|---|---|---|
| packed on the main thread | 29 ms | 116 ms | 26 | 72 of 4544 |
| packed on the worker | 14 ms | 26 ms | 6 | 56 of 4651 |

The pictures are identical. The frames still over 33 ms are GPU frames: the GPU averaged 17 ms on this ride.

**Trees replanted by Godot.** The export used to freeze each tree in the detail level it had at its capture stop. So a tile captured from close by carried full-detail trees (about 60k triangles per tile) out to the visibility cut-off, and a tile captured from far away kept 36-triangle stand-ins even when the rider passed it.

The exporter now loads the game's own `vegetation.ts` module through Vite and catches the live `Vegetation` in its `update()`; the game's source is unchanged. It writes:
- every model's three detail levels and the far crown once in `global` (126 meshes; records carry the Babylon `uid`);
- each tile's plantings: model index plus matrix, the game's own `seat()` result.

The loader re-picks each tree's level as `plant()` does, whenever the eye moves 30 m or a tile arrives or leaves. It uses the game's constants: full model within 90 m, LOD1 to 225 m, LOD2 beyond; the nearest 50 and 300 trees close those radii in a grove; a crown past 350 m. The far tier borrowed from a pool's representative is scaled to each tree's height.

Matched shots need care. The game centres its tree tiers on the **rider**, not the camera, so a `babylon-shot` view far from the rider shows every tree as its pool's single far stand-in.

**Shadow blobs under Godot's traffic and crowd.** The game's blob pool is frozen at export, so it was skipped, and Godot's own cars and walkers floated. The loader now lays a blob under each one, as `life.ts` `blob()` does: half the object's height along the game's sun, stretched along the light, 0.185 m above the ground, drawn with the game's own translated `shadowBlob` shader. It is one MultiMesh, rewritten each frame for everything within 120 m.

Tree results. The first tree export (`opera10t`, 18 MB a tile) was missing about 30% of buildings and street furniture: tiles captured before they had finished building. Its apparent GPU win was that, not trees. The re-export (`opera10u`, 2.8 GB) matches `opera10f` exactly for buildings and street furniture.
- **Static Opéra view:** both draw 2.5–2.6M primitives. The GPU difference is inside the noise.
- **Ride, load average about 10, one each:** 89 fps, GPU 9.3 ms, 6.0M primitives with the tree kit, against 95 fps, 8.2 ms and 5.6M with frozen pools. Frames over 33 ms: 61 against 71.
- **What it buys:** correct detail. Trees near the rider now get their full model where a far-captured tile had stand-ins, and distant ones step down where a near-captured tile froze full models. The cost is about 1 ms of GPU.
- **Replanting cost:** the first version blocked the main thread for 20–125 ms, but only 2–3 ms of that was CPU; the rest was waiting on MultiMesh buffer uploads. Now only the detail meshes whose trees changed are queued, at 6 uploads a frame (`TREE_UPLOADS_PER_FRAME`).

**Leaf litter map built in Godot.** The ground shaders read `leafTex`, the game's leaf map: a 128 × 128 texture covering 112 m that wraps, with only the window round the rider written (`leaf-map.ts`). The export captured it once, at whichever stop came first, so elsewhere it put leaf litter anywhere: a courtyard 600 m away came out yellow in one export and green in another. The exporter now also writes each tree's form, height and deck flag, plus each form's crown share from `tree-forms.ts`. The loader builds the map from the plantings as `updateLeafMap()` does (the game's `LM` and `FALL` values, rebuilt every 14 m) and binds it in place of the captured texture.

**Exporter guard.** Under heavy machine load, 4 of the 16 stops of the `opera10t` export gave up waiting for the city to finish building (`WAITMAX`, 150 s), and their tiles were written with about 30% of their buildings missing. A stop that times out now reloads the game and waits once more. One that still fails is listed in `index.json` as `incomplete`, so a short export can no longer pass silently.

**Leaf map, checked.** The courtyard that came out yellow is right: the game draws it the same yellow-green (matched shot). There are no trees within 100 m, so Godot's leaf map is empty there. The old export's captured map wrapped canopy values from its capture stop across the whole city, which turned the grass green.

**Tree models across districts.** The game swaps its tree model list as the rider moves between districts, and the exporter had kept only the first stop's list. Plantings from later stops pointed at the wrong models. (The `LOD0_…` meshes still found in a few tiles are not trees: they are the game's separate plant system, with materials like `page_painted_hydra`, and are meant to stay frozen.) The exporter now keeps one table of every model seen, keyed by its meshes' ids, and renumbers each stop's plantings into it. Meshes of swapped-out models still count as trees, so their last copies are never frozen into a tile. Re-export `opera10v` (2.8 GB): 52 models, every planting index valid, no incomplete stops; a ride at load average 15 gave 80 fps, GPU 8.2 ms, worst main-thread step 18 ms.

**Shipping size, measured (`tools/pack-size.py`).** Across the 100 near tiles of `opera10v`, quantising each stream gets the raw 2.35 GB down to 1.04 GB, and zstd -19 then to 101 MB: about 1.0 MB a tile. The quantisation is 1 cm positions, octahedral normals, half-float UVs and colours, and delta-coded indices; crowd skinning and animation are copied as they are. Add about 0.1 MB a tile for the far variants, and a few hundred MB once for the shared kit and shaders. That is well under the earlier 3–5 MB a tile estimate. At that rate all of paris-centre would be roughly 3 GB of tiles, without porting any builders. (A first run of the script said 3.4 MB a tile; it misread some size fields as offsets and copied unrelated data.)

**The slow `materials` steps happen only at start-up.** The 60–280 ms material steps in ride logs are all on the tiles round the starting point. They come before the rider is built and inside the 3 s warm-up, so they show up as loading time, not as stalls while riding. A per-material timer (`SLOWMAT`, prints over 8 ms) never fires, so no single material is slow; the time is first-use cost while the start-up ring is built. After start-up, the 40 s ride logs no slow steps, and the 90 s ride one: a 17 ms material step on `t_-3_8`.

**Ground draw merging: not worth doing.** Each tile draws its ground in about 8 surfaces: occluder, grass, asphalt, street, corridor, markings, road signs. With about 25 tiles in view that is about 200 of the 520 draws in the Opéra view. Merging them across tiles would save perhaps 150 draws, a fraction of the ~1 ms of render CPU, while the frame is GPU-bound at 8–9 ms. Dropped.
