# Sokol engine (started 2026-12-21) — the future primary version of the game

One codebase, native (Metal) and web (WASM + WebGL2), no Godot at run time. Owner's goal: the entire port on Sokol, native and WASM.

## Design

- `runtime/engine/` is our own small retained-mode engine on `sokol_gfx`. Its headers expose the ~40 Godot classes the glue uses, under the
  same names (`runtime/engine/include/godot_cpp/...`), so `runtime/godot/src/*.cpp` compiles UNCHANGED against either Godot or this engine.
  Godot stays as the reference picture for A/B shots. Nothing links or ships Godot.
- **Threads:** glue may create meshes/images/materials on any thread; they are CPU data until first drawn. Every `sg_*` call is on the main thread.
  GPU handles freed on any thread go through a deferred queue.
- **Shaders:** `tools/bake_shaders.py` translates gdshader code (generated files and the inline strings alike) to annotated GLSL, runs
  `sokol-shdc`, and packs a bundle keyed by a hash of the shader code. A native development run writes any code it lacks to `runtime/engine/shaders/variants/` and bakes it; the web cannot, so ride natively (both cities, day and night) before a web build.
- **Frame:** linear HDR target (as Godot Mobile), reverse-Z, stencil; then glow, sRGB encode, the TS grade, HUD.
- **Which file does what** in `engine/src`: `runtime/engine/src/README.md`.
- **Data:** `base/datafs.hpp`. Native: packs or loose files. Web: HTTP fetch by the names that `g/manifest.json` and its lists give (ASSETS.md, "The web version's files"); from the development server by path, with `runtime/build/web/index.txt`.
- **Web:** pthreads (needs COOP/COEP headers), `runtime/engine/tools/serve.mjs`.

## Toolchain (official sources, in ~/sokol-tools)

| Tool | Source | Commit / version |
|---|---|---|
| sokol | github.com/floooh/sokol | 4d447ea3f182d35da591df8406d076be733c4da7 |
| sokol-shdc | github.com/floooh/sokol-tools-bin osx_arm64 | sha256 54b98765886f4abd3bb86ffcf8c75c5073073a7fb009e7f693fb2f4d9ce3baa6 |
| stb | github.com/nothings/stb | 21866938dc8288aec83f31bb02e655a0d3847cd7 |
| emsdk | github.com/emscripten-core/emsdk | 8a318c8b9a41a21936328f0fdff3498d46b7b518, `latest` |
| libwebp, astc-encoder, Open Sans | copies in runtime/engine/third_party | see each folder |
| meshoptimizer 1.3, cgltf | already local, BabylonNative's bgfx 3rdparty | copy in runtime/engine/third_party |

## Build and run

```bash
cmake -S runtime/engine -B runtime/build/engine && cmake --build runtime/build/engine -j 8
runtime/build/engine/cityride                       # the ride; --static is the fixed view (Paris: --city=paris-centre, SF: --city=san-francisco)
bash runtime/engine/tools/build-web.sh && node runtime/engine/tools/serve.mjs   # then http://localhost:5230/?ride&city=paris-centre
RUN=engine bash runtime/tools/smoke.sh              # RUN=headless | engine | web | godot
node runtime/engine/tools/web-run.mjs 'ride&city=paris-centre' --do='20:press KeyM;24:shot /tmp/a.png;25:end'
```
Options on the command line are `--name=value`; in the page's address `name=value`. `GP_TIME=night`, `GP_WEATHER=rain` in the environment (or the address).
A smoke fails on a GPU validation error or a shader missing from the bundle. `ENGINE_PUT_TEX=1` in the address makes a web run store the textures it encodes
in `runtime/build/texweb` (the server writes them), so later loads skip the encoding; a published site carries that folder.

## Keys

| Key | Does |
|---|---|
| Left, right (A, D) | turn at the next junction, or a step across the lane when it is far |
| S / U | straight on / turn round |
| 1-9 | an exit of the junction by its number, when the exits are listed |
| Up, down, + - | power |
| Y / X / E | take / refuse or give up / eat an order |
| Esc | the menu: ride, city, map, settings, keys, end of the ride. Arrows, Enter and Esc work all of it; R restarts the ride when a setting waits for that |
| Space, P | pause and look round: drag turns, right-drag (or shift) moves, wheel zooms, WASD and QE move |
| M, / or G | map; map with the search open. Paste coordinates anywhere to go there |
| C | copy the rider's coordinates |
| B | board the streetcar, cable car, gondola, funicular, wheel or balloon beside you; off again. Esc: off at once |
| T | near a ferry or Metro station: the destinations, 1-9 to pick one |
| O | up the tower beside you (or into the Camera Obscura, Three Gems) to look round; O, P or Esc comes down |
| J | paths: blue ride, green foot, red no bikes, orange the route |
| ` or F3 | developer panel: frame times, stages, tiles, memory, draws, place |
| H | through the rider's eyes |
| K | hide everything over the picture but the loading screen, the map and the menu (F3 stays its own switch); K again, or on a touch screen a tap and then the button, brings it back |
| F | full screen |

The pills over the job line do the same with a click or a tap. `--without=transit,travel,observe` (settings of the same names, 0 or 1) turns these off.
Nobody is held for ever: a rider left alone is put off a streetcar or cable car after 5 minutes, and comes down from a viewpoint after 5.

## The interface

`app/ui/`: `ui.*` draws and presses (words at any size from one atlas, one draw call, two or more with food pictures), `options.*` is the table of all settings and what each does, `menu.*` the menu, its pages and the summary, `jobs.*` the order cards, pay and tally; `app/hud.cpp` lays out the display. A new setting is one row in `options.cpp`: with `now` it takes effect at once, with `ride` the menu offers "Restart ride", which builds a new ride inside the running program (`restartRide`, also how a city is changed). `menu::setTours(f)` lights the Tours entry.
`--safe=top,left,bottom,right` stands in for a phone's notch. A scripted run with `--offscreen` keeps settings only when both `ENGINE_DO` and `ENGINE_USER_DIR` are set. `9:until job=3` in `ENGINE_DO` waits for the state line to contain that. `GP_EXITS=2` lists the exits of small junctions too. `ENGINE_DO`'s `shot` is black in a browser: use `web-run.mjs --do='..:shot'` there.

## Tours

Menu, Tours (or `--tour=<id>`, which starts one): `app/tours.*` over `geo/game/tour.hpp`. The tours, sights and notes are baked from the TS by `node runtime/tools/tours-bake.mjs`; test: `tour_test`, golden `tour.ts`. There are no orders while a tour runs; they come back after it. The picker also has "Skip this stop" and "End the tour".
Nothing waits for ever: the picker closes after 2 minutes, a card after 16 s, "Tour complete" after 45 s, and a stop with no way to it (20 s) or none nearer (15 minutes) is passed over. A headless check of one: `cityride --headless --uncap --city=san-francisco --tour=waterfront --power=260 --ride-smoke=2400` (`RIDE-TOUR` lines).

## Trailers

```bash
node runtime/tools/trailer.mjs --list                                   # the places (tools/tour-movie/clips.json)
node runtime/tools/trailer.mjs --clips=louvre3,eiffel4,hyde --small=360 # 1080p with title, captions, cross-fades and end card, and a small copy
node runtime/tools/trailer.mjs --tour=paris-seine --speed=4 --hud       # a whole tour as one film, with its cards
```
`cityride --film=<pipe>` (`app/film.*`) makes every picture exactly 1/30 s of the game after the last, waits for the streets ahead to be built, and writes raw pictures to ffmpeg; `tools/tour-movie/reel.ts` does the captions and cuts, unchanged. Works with the screen locked. More options (`--vertical`, `--cut`, `--set=time=dusk`, own spec) are at the top of `trailer.mjs`. Clips are kept in `runtime/build/film/`; `--again` records them anew, which is needed after the game changed.

## Lessons

- Simplify meshes with every attribute in the error and window edges protected, or flat walls lose their windows close up (`ImporterMesh::generate_lods`).
- sokol's GL backend kept the instance step rate in an int8: `tools/patch_sokol.py`, run again after updating sokol.
- On the web a thread made while the page's thread waits never starts, so the pool holds them all at once (`PTHREAD_POOL_SIZE`).
- Emscripten's strtod is 40 times slower than native: `base/fast_num.hpp`.
- A browser may tick at 30 a second when the display sleeps: check a blank page before blaming the game.

- Ground shadows are lighter here than in Godot Mobile (measured on one street: about 0.51 of the lit ground's linear light against 0.18; `shadows.ts` asks for 0.62 to 0.72 before fog). This engine blends what the shader returns, so it is nearer the source; no side by side with the TypeScript game has been made.
- `ENGINE_COLLECT=1 cityride --headless --pack-sweep --city=...` writes the shaders the visited tiles ask for. Run it for both cities after changing shaders or materials, before a web build. San Francisco takes about 10 minutes, Paris about 40; stop it at `SWEEP retry` when it was resumed with `--sweep-from=N` (a resumed sweep counts the skipped tiles as missing, so it never says PASS).

## The web build of the traced renderer (2026-12-23)
- Route: **WebGL2** (glsl300es). Every shader also translates to wgsl, but Playwright's Firefox and WebKit have no WebGPU, and WebGL2 needed nothing switched off. WebGPU would take: entry `main` and wgsl slots in `makeShader`,
  `arrayStride` 0 where `step_rate` is 1<<24, `copy_buffer_to_image` in sokol's WebGPU backend (`gridUpload`), `platformRead` and `web_clip` without GL, ASTC 6x6 and 8x8 in `patch_sokol.py`.
- Ladder: the phone's own, `tune/phone/low|middle|high.conf` (`phone=low` in the address, or Options), then `tune/web.conf` (LOW keeps the scans and the relief of the walls). A browser starts at middle, a phone's at low.
- WebGL2 forbids reading a texture that is being drawn into, levels and layers included, and drops the draw without a crash ("Feedback loop" in the console): the smaller skies are drawn aside and copied in (`SKY_ASIDE`), shadow throwers get an empty shadow picture (`tNoShadow`).
- Missing shaders: a surface whose shader is not in the bundle is not drawn (a road becomes flat green). `ENGINE_COLLECT=1` in the address sends what the ride lacks to `serve.mjs`, which writes it into `shaders/variants` of its own tree; bake again after. The headless sweep did not find those of the lower presets.
- `curl localhost:PORT/served`: megabytes sent since the last look, and files asked for that are not there. `web-run.mjs 'ride&phone=low&measure=50&label=x'` prints one PHONE-SUM line.
- Compile on builder.internal (`source ~/tools/emsdk/emsdk_env.sh`, cmake in /scratch/ce/tools/cmake/bin): 4 minutes from nothing; on a busy Mac 15.

Measured in Chromium (Playwright, headless, 1280x800, M4, ride of 50 s with seed 1; the Mac was crowded, load 15 to 90, so these are upper limits):

| Preset (scale) | Paris: mean / p95 ms | load s | WASM MB | sent MB | San Francisco: mean / p95 ms | load s | WASM MB | sent MB |
|---|---|---|---|---|---|---|---|---|
| low (0.5) | 16.7 / 16.7 | 40 | 1679 | 217 | 17.0 / 16.7 | 23 | 1571 | 202 |
| middle (0.65) | 20.2 / 33.3 | 41 | 1807 | 223 | 18.0 / 33.3 | 26 | 1699 | 206 |
| high (0.8) | 28.0 / 50.0 | 72 | 1936 | 238 | 25.7 / 50.0 | 36 | 1827 | 222 |

The worst frame reads 100 ms everywhere: the step is cut there, the true one may be longer. Pictures already encoded in `texweb`; without them the first load is longer.
**Since 24 December** (same Mac; what was slow and how it was cured: local/helper-notes-2026-12.md, web): seconds to the first street, then to the sharp surfaces.
| | Paris low | Paris middle | San Francisco low | San Francisco middle |
|---|---|---|---|---|
| before (Mac load 21 to 41) | 40 / - | 69 / - | 38 / - | 57 / - |
| now (load 4 to 8) | 7 to 8 / 10 | 15 / 17 | 6 / 7 | 7 / 10 |
| now, the very first time (shaders new to the Mac) | 31 to 45 | ? | ? | 18 |

Firefox 155, low: starts, 10 fps, 201 s to the street (one frame of 12 s: shaders compiling). WebKit 26.6, low: **context lost** after 190 s, before the ride began.
Open: the first visit (compiling pipelines, one after the other in the browser); memory. `tools/surf-pack.sh` after a change of the scans, `engine/shaders/warm.txt` after a change of shaders.

## Measured with the old drawing (M4, 1280x800, Paris, 2026-12-22)

| Where | Mobile quality | Desktop quality |
|---|---|---|
| Chromium | 60 fps | 60 fps for a 3,600 s ride; WASM memory level at 1.68 GB from 480 s |
| WebKit (Playwright) | 60 fps | 60 fps |
| Firefox 155 | 55 fps | 25 fps |

Native: 1,500 s rides in both cities, heap level (0.6 GB SF, 0.9 to 1.0 GB Paris), footprint 1.2 to 2.3 GB. The window: 60 fps at 2560x1600, driven by `ENGINE_DO`.
Not tried: Windows, Linux, phones, a real touch screen. `runtime/build/texweb/bc` is empty, so a machine without ASTC encodes its textures on the first visit.

## Not at parity yet

- The rider has no face: `crowd_bake.cpp` bakes the rider like the crowd (merged mesh, flat dark eyes, no brows, no skin texture), where `rider.ts` keeps the kit's full face when the camera can see it. It shows when paused and looking from the front. The crowd's plain faces are the TypeScript game's own choice (`MERGE_PARTS` in `crowd-baked.ts`).
- No pack downloader (`packs.gd`) and no iOS build. Saves on the web are lost with the page.
- Web and native geometry differ in the last bit (no fused multiply-add in WASM); pictures agree.
