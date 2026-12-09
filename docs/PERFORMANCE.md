# Cycle Dash performance

## Headful riding audit (2026-12-08)

> **Correction (later the same day).** The sweep in this section ran at **Medium**, not Auto. Killing the test browser
> between rides tripped the crash guard (src/ui/crashguard.ts), which saved `quality=phone`. So "base" here means
> Medium. Read "Auto (= desktop tier)" below as Medium. Auto measured afterwards at about 12.5–13.8 fps (JS 65 ms,
> GPU 30 ms, 1 770 draws). Turning off the rider's skin scattering gained nothing at Auto, but the pre-pass stayed
> enabled anyway (cause not confirmed), so its cost is still unmeasured. The street-performer picks were measured directly: 23.5 s in 180 s near the Louvre, 400–650 ms frames. The
> harness now clears saved settings before each load. Corrected numbers and the phased fix plan are in
> docs/PERF-PLAN.md.

Real Chrome in a window (vsync on, Retina display, window kept frontmost, Mac awake on AC power), M4 MacBook Air, dev
server. The trainer's hands-off ride (`mode=debug`, a steady 180 W) from the Louvre (`48.8606,2.3376`), Auto quality
(= desktop tier, canvas at 1x = 1440x847). Every config is its own 5-minute ride. LOADING = the first ~2.5 min after
the page loads, STEADY = the rest. Riding never really reaches a steady state, because new tiles keep building. Two
baseline rides, one at each end of the sweep, agree within 0.3 fps. Tools at the end.

### Summary

1. **The frame is CPU-bound at 1x.** Steady riding in Paris: **28 fps**, main-thread JS ~30 ms a frame, GPU ~17 ms.
   San Francisco: 25 fps, JS 28 ms, GPU 35 ms, so SF is closer to GPU-bound.
2. **Stutter is the bigger complaint.** About 20 frames a minute take over 100 ms (38/min while loading). Causes in
   the steady-state trace, longest first:
   - the street-entertainer clear-ground rays (`clear()` → `scene.pickWithRay`), **230–306 ms frames**
   - tile building on the main thread (city.ts `buildSteps`, wall-ground `split`, quays `wet`, terrain-tweaks `applyTweaks`)
   - landmark placement (`placeOnce`, `modelShadowHulls`, coplanar)
   - major GC pauses (up to 304 ms; GC took 2.2 s of 40 s)
3. **Garbage: ~175 MB/s (~6 MB a frame)**, so the heap swings between 0.9 and 2.5 GB. Of that:
   - tile builds 65 MB/s (wall-ground `split` 20, building cap `subdivideLastTriangles` 18, city.ts `split` 9)
   - landmark placement 24
   - crowd 15, traffic 11
   - per-frame `passageAt` 7, terrain `profileAt` 8
4. **Resolution.** Desktop already renders at 1x, and that is right. Native Retina would be ruinous; lower than 1x
   buys a little.

   | hardware scaling (riding, steady) | pixels | fps | GPU ms |
   |---|---|---|---|
   | 0.5 (native Retina 2x) | 2880x1694 | 17.5 | 76 |
   | 0.667 (High's dpr 1.5) | 2160x1270 | 18.3 | 35 |
   | **1 (default)** | 1440x847 | **30.1** | 17 |
   | 1.333 (dpr 0.75) | 1080x635 | 33.2 | 16 |
   | 2 (dpr 0.5) | 720x424 | 37.8 | 15 |

   High's 1.5x costs a quarter of the frame rate (28 → 22 fps steady). A 0.75x canvas gives +3–4 fps in Paris and
   +2 in SF, and roughly halves the stutters per minute (fewer GPU-backpressure stalls). That is worth offering as an
   option. As a default it would cost picture sharpness for little gain; the CPU fixes below come first.
5. **The Medium quality setting does nothing for the frame rate on a desktop** (`tier=phone`: 28.0 fps vs 28.1). It
   keeps every subsystem and only lowers textures and the view. A setting that is meant to be faster should drop what
   costs (below). The iPhone tier (`ultra`) rides at 47 fps.

### What each subsystem costs (`?without=`, Paris, medians of 5 s windows)

| config | LOADING fps | JS ms | >100 ms/min | STEADY fps | JS ms | GPU ms | >100 ms/min | draws |
|---|---|---|---|---|---|---|---|---|
| base | 24.3 | 34.1 | 38 | 28.1 | 29.9 | 17.2 | 24 | 763 |
| base, again at the end | 24.8 | 36.8 | 38 | 28.4 | 29.2 | 17.0 | 19 | 773 |
| **life** (traffic + people sim and all their meshes) | 38.1 | 23.0 | 12 | **39.3** | 23.9 | 15.4 | **8** | 563 |
| **crowd** | 27.7 | 30.4 | 17 | **33.3** | 24.6 | 17.6 | **9** | 687 |
| **acts** (entertainers, buskers, diners, market) | 28.1 | 32.3 | 15 | 31.5 | 27.5 | 21.2 | **10** | 732 |
| **landmarks** (and statues, vases) | 29.8 | 29.7 | 29 | **32.7** | 25.5 | 15.8 | 17 | 553 |
| **rider** (the avatar kit) | 28.9 | 25.4 | 39 | 31.6 | **22.6** | 17.3 | 17 | 690 |
| dpr 0.75 | 28.7 | 29.7 | 38 | 32.2 | 26.8 | 15.2 | 17 | 752 |
| trees, plants | 27.4 | 30.9 | 38 | 30.4 | 27.1 | 16.4 | 27 | 631 |
| signs, sign plates, road signs | 25.8 | 33.6 | 38 | 30.5 | 27.6 | 17.4 | 18 | 751 |
| furniture, flags, fountains, mosaics | 26.3 | 31.8 | 42 | 30.4 | 27.8 | 16.3 | 24 | 739 |
| fauna (birds, critters, zoo, dogs) | 26.7 | 32.9 | 32 | 30.0 | 27.9 | 16.4 | 23 | 713 |
| carkit (stand-in cars) | 26.7 | 30.7 | 37 | 30.0 | 28.6 | 17.6 | 20 | 758 |
| sky, aircraft | 26.5 | 34.4 | 41 | 29.7 | 29.2 | 16.8 | 19 | 756 |
| all post effects | 24.5 | 35.1 | 39 | 29.0 | 29.4 | 17.5 | 14 | 797 |
| fringe, far massing | 26.5 | 34.4 | 37 | 28.2 | 30.6 | 16.7 | 20 | 660 |
| dpr 1.5 (High) | 19.4 | 48.1 | 47 | 22.4 | 42.1 | 37.3 | 21 | 772 |
| tier=phone (Medium) | 26.0 | 33.4 | 42 | 28.0 | 30.5 | 17.0 | 23 | 761 |
| tier=ultra (iPhone) | 47.6 | 17.0 | 12 | 46.9 | 17.2 | 11.3 | 8 | 334 |

San Francisco (Union Square), steady: base 25.4 fps (JS 28, GPU 35, 6 hitches/min); without life 37.4 fps (JS 14,
GPU 29, 1.3/min); dpr 0.75 27.3 fps (3/min).

Noise: windows of one ride vary with the view, so differences under ~2 fps do not count. Trees, signs, furniture,
fauna, sky, cars, post and fringe each cost 0–2 fps. Each is cheap on its own; together they are the ~760 draws.

Runtime A/B, frozen view (deterministic): forcing Babylon's **pre-pass renderer** off saves 3.2 ms of JS
(31.3 → 33.9 fps). The rider's subsurface skin turns it on for the whole scene, and every draw then binds an MRT.
`post off` at runtime gives 30 → 33 fps on the ride (the grade + FXAA passes).

### Where the steady frame goes (CPU profile, 30 s riding)

- Babylon `scene.render` ~67% of the main thread: `_evaluateActiveMeshes` 18% self (~770 active meshes),
  `_renderForCamera` 11%, binding/isReady/uniforms the rest. ~6.5 µs per active mesh, as measured in October.
- Game logic ~27%: life.ts `update` 5.6%, street-entertainers `clear` 3.7% (every frame, not only in the hitches),
  street-fleet 3.4%, crowd 2.4%, terrain `heightNow` 2.7%, city.ts `clearBehind`/`passageAt` 2.5%.
- The first minute is different: half the main thread builds avatar bodies (street-entertainers / cafe-diners /
  buskers `variant` → avatar.ts `rebuild`/`makeMesh`, morph-target texture uploads), 27%, and places landmarks, 13%.
  Each new avatar material also re-dirties everything through `PbrGammaFog` (fogEnabled → markAsDirty). That is the
  7–13 fps opening.

### What to do, in order of payoff

1. **Street-entertainer clear-ground check** (biggest single stutter, cheap to fix). Today it is 9 rays a spot,
   2 spots a frame, each ray against every mesh in the scene. Triangle tests on big merged meshes reach 300 ms a
   frame, and the 8 s `CLEAR_TTL_MS` re-rays everything continuously. Options, each one ends it:
   - decide clear ground once per tile from the city data (footprints, landmark plates) instead of the drawn meshes;
   - or keep the verdict until a tile or landmark arrives nearby, instead of 8 s;
   - and pre-filter the predicate to meshes whose bounding box covers the spot. (`pred` alone is ~38 ms in a hitch
     frame: 18 rays × 5 800 meshes.)
2. **Tile building and landmark placement off the main thread, or in smaller slices.** These are the remaining
   100–300 ms frames and ~90 MB/s of the garbage. `BUILD_MS` is a budget per step, but single steps (wall-ground
   `split`, building caps, `applyTweaks`, `placeOnce` with shadow hulls and coplanar) run far past it. Ground and cap
   triangulation is pure math on typed arrays, a good fit for a worker. Short of that: split the long steps, and
   reuse scratch arrays in `split`/`subdivideLastTriangles`/`profileAt`/`passageAt` (most of the 175 MB/s is small
   arrays from these).
3. **Life (traffic + people) is the biggest steady cost: +11 fps without it, JS −6 ms, stutters ÷3.** Of that, the
   crowd is ~5 fps and the acts ~3. Step the sims at 30 Hz with interpolation (or in a worker). Cut
   allocation in crowd.ts `update` (15 MB/s) and traffic (11 MB/s). Give the Medium setting a smaller crowd and
   traffic density, so Medium actually helps.
4. **Pre-bake avatar bodies** (or build them on a time budget, at most one a frame, and only after the first tiles
   are in). The opening minute is avatar builds. Install `PbrGammaFog` once per shared material, not on every new one.
5. **The pre-pass renderer for one subsurface material** costs ~3 ms a frame. Fake the rider's subsurface skin
   (wrap lighting in the PBR plugin) and the pre-pass goes away. Or exclude the city's materials from it.
6. **Fewer active meshes** (unchanged from October): 760 draws at ~6.5 µs. Landmarks are ~210 draws (+4.6 fps without
   them), crowd and cars ~200.
7. **Resolution:** keep 1x as the desktop default. Add a "Resolution: 75%" choice (+3–4 fps, roughly half the
   stutters). Put it into Medium so Medium means something. Reconsider High's 1.5x (−6 fps). Never native Retina.

### Tools

```bash
# one page load, phases toggled at runtime and cycled; --q=freeze=1 for a deterministic view
node tools/perf/ab-headful.mjs --phases=tools/perf/phases/res-ride.mjs --settle=180 --reps=4 --secs=5
node tools/perf/ab-headful.mjs --settle=180 --cpuprof=30          # top self/inclusive functions while riding
node tools/perf/ab-headful.mjs --settle=180 --heapprof=30         # MB/s allocated per function (what GC must clear)
node tools/perf/ab-headful.mjs --settle=2 --timeline=300 --win=5   # a ride as 5 s windows: where, fps, JS, GPU, hitches
tools/perf/ab-sweep.sh out/paris.txt "base|" "life|without=life" ...   # one 5-min ride per config
node tools/perf/ab-summary.mjs out/paris                            # LOADING vs STEADY table
node tools/perf/ride-trace.mjs --headful --settle=180000 --secs=40 --hitch=100   # what each long frame did
```

`ab-headful` launches the Chrome channel headful with its own profile, under /private/tmp/claude-501/perf-chrome-profile.
It raises its own window (by pid, never the everyday Chrome) before every measurement, and logs how many
measurements had it in front and the screen unlocked. Keep the Mac awake (`caffeinate -disu`) and on power: a low
power state skewed the first attempt.


# Earlier audit (2026-10-14)

Measured on the owner's M4 MacBook Air: Playwright Chromium (ANGLE/Metal, vsync off), and WebKit 26.6 in a headed
window. San Francisco, Union Square (`?at=37.788,-122.4075`), production build (`npm run build`, `vite preview`).
The tools are in `tools/perf/` (end of this page). Nothing here was measured on a real phone.

## Summary

1. **The phone tiers were burning ~250 ms per frame on a bug, now fixed (c288eb2).** The skin's subsurface-scattering
   pre-pass (avatarkit) set `imageProcessingConfiguration.applyByPostProcess` back on before every camera pass. The
   rider (render/rider.ts) set it off every frame. Each flip marks every submesh of all ~520 materials dirty. This
   happens wherever AO is off: on the `phone` and `ultra` tiers (all of iOS) and with `?without=ao`.

   | tier, M4 Chromium | before | after |
   |---|---|---|
   | ultra (iPhone/iPad) | 55 ms | **9.4 ms** |
   | phone (Android) | 255 ms | **19.6 ms** |
   | `?without=ao` | 393 ms | 28.5 ms |
   | desktop (default) | 30 ms | 30 ms (unaffected) |

   The iPhone 15's 15 fps "even with plants and NPCs off" is probably mostly this bug. It still needs checking on
   the phone itself. A side effect: the no-AO city is no longer washed out. That was the "third too bright" look
   rider.ts warns about, and it now matches the AO-on colours.

2. **Load time is latency-bound, not bandwidth-bound.** A repeat visit with everything cached (5 MB on the wire)
   still took 10.5 s, because the 106 landmark-manifest files were fetched one after another. They are now
   fetched in parallel (ee674e4):

   | to first frame | before | after |
   |---|---|---|
   | 25 Mbps, 80 ms RTT | 20.2 s | **12.6 s** |
   | 100 Mbps, 40 ms RTT | 11.5 s | **7.1 s** |
   | repeat visit, 100/40 | 10.5 s | **6.1 s** |
   | live site before today (unthrottled, Worker build) | 40.7 s | — |

3. **The desktop frame is CPU-bound, by mesh count.** It costs the same 21–26 ms at 720×450 as at 2880×1800.
   About 13–18 ms is Babylon walking ~1,360 active meshes and issuing ~1,370 draw calls, about 6.5 µs per mesh.
   The rest is game logic. Fewer meshes is the lever, both for weaker machines and for room to add NPCs and statues.

4. **The HTML HUD costs nothing measurable.** HUD hidden 29.7 ms, shown 30.5 ms, within run-to-run noise
   (defaults ranged 29.7–30.7 ms). It is not a reason to go native.

5. **Native would not fix the main costs.** WebKit's render CPU equals Chromium's; its game logic is ~20% slower
   (desktop tier: 37 ms vs 31 ms per frame; ultra: 13 ms vs 9 ms of loop CPU). The big wins are mesh count and
   load structure, which any engine would face.

## Load

### Where the time goes now (cold, 25 Mbps / 80 ms, after the manifest fix)

| s | what |
|---|---|
| 0.1–0.9 | JS: the Babylon bundle is 1.95 MB gzipped |
| 1.0–3.1 | **10 asset-bucket indexes, 6 MB.** `main.ts` awaits `initAssets()` before anything else starts |
| 3.7 | v3 index.json (1.1 MB, 0.24 MB compressed) |
| 3.9–5.9 | **terrain.bin, 6.2 MB uncompressed** (gzip 2.3 MB, zstd 1.9 MB; served without compression) |
| 6.1–7.7 | patches, then the landmark manifests (now in parallel) |
| 7.7–8.5 | ride-bike.json (7.4 MB, 2.3 MB compressed), fetched after the manifests instead of with them |
| 8.6–10.8 | **City construction: one 2.25 s main-thread task**, plus 0.7 s and 0.45 s ones |
| 11–12.6 | first tiles, minimap (0.45 s), landmarks (0.5 s), first frame |

After the first frame, streaming continues to ~30–50 s. It brings about 1,050 requests and 100 MB on the wire: 98
tree/plant GLBs (~30 MB), 157 unique bucket textures (~38 MB), the 4.1 MB facade atlas.png, and 225 tile files
averaging 17 KB. It adds 5–7 s of long tasks, which is the tile-load stutter.

Duplicates: 466 bucket-texture requests for 157 URLs (bark_brown ×27). With the HTTP cache on (a real visit), 375
of them are served from cache, and on the GPU Babylon shares them: 330 texture objects use 142 GPU textures. So
duplicates cost request overhead only, not bytes or video memory.

### Hosting

`dash.dfeldman.org` already works as the owner wants: `/` is a 301 to `index.html`, and every other path comes
straight from the bucket's custom domain. The problem is that **nothing is edge-cached**. Every response is
`cf-cache-status: DYNAMIC` with no `Cache-Control`, and the time to first byte is 0.4–0.55 s per request. Cloudflare
does not cache `.json`, `.bin` or `.glb` by default.

The owner's constraint: **builds and bakes still change often and in big ways**, so a stale file must never be
served. Caching is therefore safe only where the URL changes when the content does:

- **Cache hard only what is content-hashed**: Vite's `assets/*` bundles (already hashed) and the asset bucket's
  `asset-<hash>-*` files (already `immutable` on r2.dev). A Cache Rule on dash.dfeldman.org for `/assets/*`
  (edge and browser, a year) is risk-free.
- **Put a version in the path of everything else** before caching it. Examples:
  `cities/san-francisco/<bake number>/…`, a hash in the manifest-bundle and terrain names, `index.json` naming
  the current bake. Then a new bake is a new URL and nothing can be stale. Until then, leave city data, landmarks
  and `index.html` uncached (as now) or use `no-cache` with ETags. That still costs a round trip per file, which is
  why fewer, bigger files (bundled manifest, packed tiles) matter more than caching.
- **Don't** add a blanket "cache everything" rule or day-long TTLs on unversioned paths. A deploy would show a
  mix of old and new files until a purge, and a half-old city looks like a bake bug.
- Turn on compression for `application/octet-stream`, or store terrain.bin pre-compressed. Cloudflare already
  serves JSON with zstd.
- The `cycle-dash.*.workers.dev` Worker reads R2 on every request (median TTFB 553 ms in the live test). Retire it,
  or have it use `caches.default`.
- Workers Static Assets is not a good fit: the dist is 23,667 files (SF alone 18,418), over the free plan's 20,000.

### Next load fixes, in order

1. **Don't block on the asset indexes** (~2 s). Start the city fetches (index, terrain, patches, manifest,
   ride graph) at the top of `main.ts`, alongside `initAssets()`. Or slim the indexes to a runtime path→URL map at
   build time: they carry license and provenance metadata the game never reads.
2. **Fetch ride-bike.json and terrain.bin alongside the manifests**, not after them (~1 s).
3. **Compress terrain.bin** (−4 MB; 2 s at 25 Mbps). Row-delta encoding before gzip would shrink it further.
4. **Bundle the landmark manifest at build time** into one file: one request instead of 107. On HTTP/1.1 (local
   preview) the parallel fetch is still limited to 6 at a time.
5. **Move City construction (2.25 s) off the main thread**, into a worker or into the bake. Build the ground
   occluder and distant ground from the terrain grid once, at bake time.
6. **Pack tiles**: one file per 3×3 block instead of 9 requests averaging 17 KB.
7. **Defer the trees.** ~70 GLBs (~30 MB) load right after the first frame. Load the nearest species first, with
   impostors meanwhile. KTX2 for the 2 MB PNG leaf/needle atlases.
8. **A loading screen with real progress.** `window.__marks` already names each stage with a time. Most of the
   first 3 s is fetching indexes with nothing to show. A stage list or progress bar is cheap, and so is a map of SF
   with the start point.

## Frame rate

### Desktop tier, Chromium, M4 (ms per frame, median)

| | frame | loop CPU | scene.render CPU | draw calls |
|---|---|---|---|---|
| 2880×1800 | 26–31 | 24–30 | 13–19 | 1,370 |
| 1440×900 | 22–23 | 21–22 | 13 | 1,364 |
| 720×450 | 21 | 20 | 12 | 1,363 |

7,370 meshes, 524 materials, 990 textures, ~30 M active indices. Defaults varied 29.7–30.7 ms between runs, so read
per-subsystem deltas of 1–4 ms below as rough.

### What each subsystem costs (`?without=`, 2880×1800, default 29.7 ms)

| off | frame | Δ | draw calls |
|---|---|---|---|
| life (traffic and people sim) | 22.8 | **−7** | 1,251 |
| crowd | 26.3 | −3.4 | 1,302 |
| trees, plants | 27.0 | −2.7 | 1,210 |
| landmarks | 28.4 | −1.3 (render −2.4) | 1,153 |
| carkit / `cars=0` | 28.2 / 28.4 | −1.5 | 1,330 |
| HUD shown (vs hidden) | 30.5 | +0.8 (noise) | — |

### CPU profile (dev build, ~30 ms per frame)

- Babylon ~18 ms: `_renderForCamera` 5.2 self (per-draw overhead), `_evaluateActiveMeshes` 3.6 (culling 7,370
  meshes), `isReady`/`isReadyForSubMesh`, `thinInstanceRefreshBoundingInfo` 0.3.
- Game ~9 ms: render/life.ts `update` 3.3 inclusive; sim/traffic.ts 1.8; street-fleet/fleet `place` 2.2
  (`wheelDrops` → `terrain.heightAt` → **`grade.nearest` 1.5 self**); **ui/minimap.ts `draw` 1.9**, a full
  canvas-2D redraw every frame; crowd-baked 1.1.

### Fixes, in order of payoff

1. **Fewer meshes and materials.** At ~6.5 µs per mesh, 1,360 → 500 meshes saves ~6 ms on the M4 and more on a
   weak CPU. Ways to get there:
   - Merge harder per tile across materials, using texture arrays or atlases instead of separate materials; the
     524 materials stop meshes from merging.
   - Use thin instances for repeated props.
   - `scene.freezeActiveMeshes()` on the static city, unfrozen when a tile changes.
   - `blockMaterialDirtyMechanism` while building tiles.
   - Drop `alwaysSelectAsActiveMesh` where it isn't needed.
   - Rasterise the ground depth occluder once, not three times (groups 1–3).
2. **Minimap**: draw the street layer once into an offscreen canvas and redraw the markers at ~10 Hz (−1.5 ms).
3. **Traffic and people**: step the sim at 30 Hz with interpolation, or in a worker. Cache `grade.nearest` per
   vehicle (it barely moves between frames). Remove the per-walker allocations in BakedCrowd and life.ts.
4. **city.update**: stop sorting `[...tiles.keys()]` and splitting keys every frame.

### Headroom for more NPCs and statues

NPCs cost mainly through the sim (life −7 ms for everything) and their meshes. The cheap path is thin instances or
baked/vertex-animated crowds, plus the sim fixes above. A GLB statue is a mesh (or a few) and a material: cheap on
its own, but every one counts against the same ~6.5 µs per mesh. Merge statues per tile, or LOD them out early.
On the phone tiers, the budget is now about 9 ms of CPU on an M4, so the ultra tier has room for some of what it
currently leaves out.

### Road shader detail (`?roads=0|1|2`, 2026-11-26)

Road-only GPU time (`--only=road: --gpu`, ultra tier, SF chase view at 37.7905,-122.4085, M4 Metal, two runs each).
The full-scene frame (37 ms at 1440×900, 58 ms at 2880×1800) did not move by more than run-to-run noise.

| level | GPU 1.3 MP | GPU 5.2 MP | added per MP |
|---|---|---|---|
| Off (0) | 4.4 ms | 7.37 ms | — |
| Simple (1, Auto on phones) | 4.6 ms | 8.26 ms | ~0.17 ms |
| Full (2, Auto on desktop) | 4.8 ms | 8.56–9.14 ms | ~0.25–0.34 ms |

An iPhone renders ~0.33 MP on the ultra tier (maxDpr 1). Even if the phone GPU is 4–5× slower than the M4, Simple
should add only about 0.2–0.3 ms, and Full about 0.5 ms. This is a scaled estimate, not a phone measurement.
No textures or memory are added.

### Facade stone detail (`?facades=0|1|2`, 2026-11-26)

Menu → Settings → Graphics → Detailed facades; Auto gives 1 on the ultra (phone) tier, 2 elsewhere. Level 1 is arithmetic only
(bedding mottle, warm/cool drift, a tone per painted course); level 2 adds the uncleaned-front crust, render grain and a
relief probe (two extra texture fetches). The landmarks' ashlar, dressed stone and stucco (cartoon-material.ts `aged`) follow
the same levels. Tunables: `F_` in facade-material.ts, `A_` in cartoon-material.ts.

Facade-only GPU time (`--only=facade: --gpu`, ultra tier, Rue de la Chaussée-d'Antin 48.87245,2.33295, M4, two runs):

| Level | 1.3 MP | 5.2 MP |
|---|---|---|
| Off | 2.33 / 2.38 ms | 12.2 / 13.0 ms |
| Simple | 2.22 / 2.30 ms | 11.9 / 11.9 ms |
| Full | 2.29 / 2.25 ms | 12.3 / 12.2 ms |

No difference above run-to-run noise (±0.5 ms at 5.2 MP): the facade pass is bound by geometry, not fill. No textures or memory added.

### Window dressing and coated glass (part of `?facades=`, 2026-11-26)

Panes get a lit backing (sheer, drapes, blind) by a per-window random, and untinted towers a coating by building seed
(facade-material.ts `G_` constants, `GLASS_LOOKS`). Arithmetic only, no texture reads. Same facade-only GPU test, two runs:

| Level | 1.3 MP | 5.2 MP |
|---|---|---|
| Off | 2.41/2.23 ms | 12.2/12.2 ms |
| Simple | 2.23/2.31 ms | 11.9/12.7 ms |
| Full | 2.24/2.26 ms | 12.3/11.5 ms |

No difference above noise.

### Grass (`?grass=0|1|2`, 2026-11-26)

Ground-shader arithmetic only (render/grass-glsl.ts, shared by `road:grass` and `facade:brutalist:ground`); no texture reads added
beyond one second sample of the road page at level 2. GPU ms, Champ de Mars, `--only=<prefix> --gpu`, medians of 3 runs (the last
facade level 2 run lost; 2 runs), chromium/ANGLE Metal on a busy shared machine:

| Material | Level | 1440x900 | 720x450 |
|---|---|---|---|
| road:grass | 0 / 1 / 2 | 24.2 / 25.7 / 23.9 | 17.0 / 17.5 / 17.4 |
| facade:brutalist:ground | 0 / 1 / 2 | 25.3 / 23.8 / 24.2 | 17.7 / 16.6 / 17.5 |

Single runs ranged 23 to 32 ms, so the noise (about 30 percent) is larger than any difference: no cost is measurable. The absolute
numbers are high because the machine was loaded; compare within the table only.

Whole-frame, near-field grass (render/grass-near.ts), 2026-11-26. `profile-frame.mjs --gpu`, chromium/ANGLE Metal, full city (nothing hidden), 90
frames a run after an 8 s settle, 3 runs a config, the 4 configs interleaved (A,B,C,D,A,B,C,D...) so the machine's noise spreads over all of them.
Medians of the 3 runs: whole-frame GPU ms / frame interval ms. The 2880x1800 column is `--scales=0.5`.

| Place | Config | 1440x900 GPU / frame | 2880x1800 GPU / frame |
|---|---|---|---|
| Champ de Mars | grass=0 | 23.6 / 36.4 | 83.5 / 45.6 |
| | grass=2, near off | 25.0 / 36.3 | 73.1 / 52.2 |
| | grass=2, grassnear=1 (Medium) | 25.7 / 36.7 | 71.6 / 52.0 |
| | grass=2, grassnear=2 (High) | 24.6 / 35.7 | 89.4 / 53.0 |
| Dolores Park | grass=0 | 27.9 / 42.4 | 69.7 / 48.1 |
| | grass=2, near off | 26.9 / 40.7 | 94.2 / 50.1 |
| | grass=2, grassnear=1 (Medium) | 28.2 / 42.0 | 91.6 / 49.7 |
| | grass=2, grassnear=2 (High) | 26.9 / 43.2 | 83.9 / 52.2 |

Noise: at 1440x900 single runs spread 2-5 ms GPU (about 10-20 percent) and 1-4 ms frame; at 2880x1800 the GPU timer swings 64-108 ms
between runs of one config (the frame interval is steadier, 1-6 ms). So: at 1440x900 no config differs from grass=0 by more than the noise,
near-field grass costs under 1 ms. At 2880x1800 the GPU column cannot rank the configs; the frame interval says grass=2 costs 2-7 ms (the
ground shader, present with near off), and Medium or High near-field adds under 1 ms (Champ de Mars) to 2 ms (Dolores) on top. The frame
interval sits under the GPU time at 2880x1800 because the timer sums queries ANGLE reports across a deeper pipeline; trust the frame column.
Draw calls: near-field adds 3 meshes (1 shell, 2 card layers). Not re-measured after the slope-lift edit (grass-mask.ts `groundLift`, 4 more
height taps per shell vertex).

## Not yet measured

- A real iPhone 15. The fix should be checked there first. A `?profile=1` overlay would make phone numbers easy
  to read off.
- WebKit with iPhone emulation (it never completed headless), and WebKit runs longer than ~40 frames: the headed
  window stops drawing once it is covered.
- A CPU-throttled run (`--cpu=4`) for the "older PC" case. The terms that scale are the ~10 s of long tasks during
  load and the ~30 ms frame.

## Tools

```bash
npm run build && npx vite preview --port 5201                    # what is measured
node tools/perf/profile-load.mjs --cache --net=25 --rtt=80        # cold load: requests, marks, long tasks
node tools/perf/profile-load.mjs --cache --warm --net=100 --rtt=40   # a repeat visit
node tools/perf/profile-frame.mjs --scales=0.5,1,2 [--q=without=life] [--hud] [--only=road: --gpu] [--browser=webkit --headed]
node tools/perf/cpu-profile.mjs --url=http://localhost:5200       # dev server: top functions by self/inclusive time
```

Load numbers need `--cache`. Without it the HTTP cache is off, and every duplicate texture counts against the
wire (188 MB instead of 100 MB).

### Ambient occlusion (SSAO2, High tier only, 2026-11-27)

GPU ms per frame, M4 Chromium, settings as they were (16 samples, full-resolution blur), median of two runs:

| | 1.3 MP | 5.2 MP |
|---|---|---|
| Hôtel de Ville, AO on / off | 17.1 / 16.0 | 23.3 / 19.5 |
| Louvre square, AO on / off | 16.3 / 15.2 | 20.0 / 15.0 |

Frame time did not move: the loop is CPU-bound on the M4. Those settings (`base` 0.42) clipped away almost all of the
AO, so it cost 4–5 ms at 5 MP for nothing visible. Retuned in `src/render/depth.ts` `AO` (base 0, strength 1, radius
1.5 m, 8 samples, half-resolution blur), and AO now always reads the geometry buffer, even with shadows off. The
cheaper blur and samples are not measured yet: the runs overlapped another session's tests. Rerun on a quiet machine
with `--q=aoblur=1&aosamples=16` against the default.
