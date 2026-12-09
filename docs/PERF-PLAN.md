# Performance plan (2026-12-08)

A phased plan for agents. It comes from a headful audit on the owner's M4 MacBook Air (2880×1864 Retina), riding Paris
near the Louvre hands-off for 5 minutes per configuration. The detail is in docs/PERFORMANCE.md (top section) and in
the auto-memory note `perf-audit-tools.md`.

**The owner's premise.** An M4 Air is about as fast as any player's machine will be. So the default has to run well on it.
There is no point in a heavier "desktop" tier that only faster hardware could carry.

## Where things stand

All figures are steady state (after 170 s), Paris, at 1× pixel ratio.

| Config | fps | JS ms/frame | GPU ms | frames >100 ms per min | draws |
|---|---|---|---|---|---|
| Auto (desktop tier), what a Mac gets today | 12.5–13.8 | 65 | 30 | 60–100 | 1 770 |
| Auto, `rings=1,5` + no AO/shadows/bloom | 24.5 | 34 | 18 | 29 | 985 |
| …plus `litter=0&grass=1` | 26.3 | 32 | 18 | 31 | 1 000 |
| Medium (`tier=phone`) | 28.8 | 29 | 17 | 22 | 755 |
| High (desktop tier at dpr 1.5) | 9 | 90 | 60 | 197 | 1 700 |

The table shows four things:

- **The game is CPU-bound.** JavaScript time (draw submission, active-mesh evaluation, simulation) is larger than GPU time in every row.
- **No single `?without=` switch takes Auto past 18 fps.**
  - Turning off traffic and pedestrians (life) gives 18.
  - Turning off AO, shadows and bloom gives 17.5.
  - Crowd, landmarks, rider, performers, trees, signs and far massing each give +0 to +3.
- **The tile ring and the finishing effects multiply.** The shadow and AO passes redraw the scene's geometry, so their cost grows with the number of tiles built. Removing both gives 24.5 fps; removing either alone gives ≤17.5.
- **Resolution barely matters at 1×.** Half the pixels only gives 17 fps at Auto. Native Retina is ruinous: GPU 76 ms. Keep 1×.

**Stutter.**

- **Street performers.** Their ground check (`clear()` in src/render/street-entertainers.ts) fired 891 `scene.pickWithRay` calls in 180 s near the Louvre.
  - That is 23.5 s in all, about 240 ms per spot check, in 400–650 ms frames.
  - Picking against the Louvre palace mesh alone was 6.6 s (103k triangles), and `pathsoft` was 2.2 s.
  - The rest was not attributed: the long tail of meshes, the walk over 8 500 meshes on every ray, or the probe's own overhead.
- **Main thread.** Tile builds, landmark placement and garbage collection make the rest. The game allocates about 175 MB/s of short-lived data.

**Rider.**

- Hiding the whole rider gains about 2 fps at Auto and about 3.5 at Medium.
- Forcing the skin's subsurface scattering off gained nothing at Auto. The pre-pass renderer stayed enabled anyway, cause not confirmed: the AO here uses a GeometryBufferRenderer, not the pre-pass (src/render/post.ts header). So the pre-pass's own cost is still unmeasured.
- The rider is 43 meshes: 11 skinned PBR parts (body with 22 morphs, face, hair, clothes) and about 30 bike parts with StandardMaterial. Each is drawn in several passes.

## Progress (2026-12-09)

STEADY fps, 5-minute headful rides, M4 Air, Auto. Paris at the Louvre start, SF at 37.7946,-122.3999.

| Step | Commit | Result |
|---|---|---|
| Phase 1: default tier | b05a8e98 | Paris 13.8 → ~24 fps, frames >100 ms 64 → 27 a minute; SF 18.7 |
| Phase 2: performers' ground check | a4f4a5f0 | freezes gone |
| Phase 3a: one merged mesh per crowd variant | ac2d78be | −70 draws, fps within noise |
| Phase 5: rider bike merged, face hidden | d388fcd9 | rider meshes 43 → 18 |
| Phase 3b: far traffic stand-ins | fa6047df | neutral to +0.6 fps (both orders), −30 draws |
| Phase 4: landmarks and tile passes in steps | 69afa6e4 | worst frame 455 → 281 ms, p99 124 → 108 ms; landmark load time kept (~25 s) |
| Phase 5b: static meshes out of view skip Babylon's walk | 8a6a7c9f | Paris 27.3 → 28.9 fps, frames >100 ms 6.4 → ~2 a minute |
| Fringe massing: one wall + one roof mesh per tile | a026bd3a | SF 25.3 → 26.9 fps (both orders), draws 1,230 → 810, JS −9 ms |
| Phase 4b: quays, water caps, bridge structures in steps | 84d0ca22 | worst frame 281 → 156 ms, frames >100 ms 20 → 11 in 40 s, none >250 ms |
| streetPoint segment grid (delivery game's building search) | f1a214f7 | worst frame 156 → 128 ms, frames >100 ms 11 → 7 in 40 s |
| Render scale 0.87× by default (owner, 2026-12-09; `?dpr=1` for 1×) | (this commit) | SF steady 26.9 → 27.5 fps (both orders): GPU 41 → 34 ms, but the frame is now held by loop JS (26–34 ms), so most of the GPU saving does not show |
| Traffic junction rules read per-frame indexes (boxed cars, cars by end node) instead of every car | (this commit) | SF steady 27.9 → 28.4 fps, loop JS 25.8 → 23.9 ms (both orders); same car motion to 6 decimals over 12k grid frames. SF is GPU-bound again (~35 ms) |
| Loading screen holds until start-up's work is done (owner, 2026-12-09; `?starthold=0` for the old 4 s) | (this commit) | screen ~22–24 s longer; the minute after it: SF 15.1 → 25.0 fps, frames >100 ms ~100 → ~6; Paris 20.5 → 24.5 fps, ~57 → ~13 (probes/after-load.js, hold/old/old/hold) |
| Now (both orders, 5-min rides) | — | Paris 29.1 / 29.8 fps, SF 27.0 / 26.8 fps; SF is GPU-bound (~42 ms; half resolution → ~27 ms) |

Tried and rejected:
- Rider skin without subsurface scattering and without the pre-pass (SF, both orders): −2 to −5 fps although JS fell ~7 ms. Kept on.

Checks: production build (vite build, preview) Paris STEADY 29.7 fps, same as the dev server. Fringe merge seen at night (Paris, elevated) and on the phone tier at street level: no compile errors, differences only window flicker and moving people. Phase 3b's gain is within noise (far poses every 4th frame were checked only in a still): the first rollback candidate if traffic looks juddery.

Looked at and not pursued:
- Prebuilt pedestrian meshes (owner's loading idea): building the avatars and crowd variants is ~5% of the main thread in the first minute after load (quietBuild 3.6%, Avatar 2.7%, variant 1.7% inclusive, overlapping), ~3 s; city tiles are 18% and landmarks 8%. A generated asset would save at most that slice; not worth its weight yet.
- SF's GPU: the context has MSAA on, but the scene renders into the post chain's 1-sample targets, so it only touches the final blit; grade and fxaa each measure as nothing. What remains is shading the geometry (hiding any one family drops 6–11 ms because what was behind it is then shaded instead). The levers left are visual: resolution (half: −15–18 ms) or cheaper far shading; or a Metal frame capture to find a specific shader.

Measured for the owner's call (defaults unchanged; 2026-12-09):

| Option | How | Cost / gain |
|---|---|---|
| Mid ring 7 instead of 5 (farther water and buildings) | `?rings=1,7` / TIERS | Paris 29.5 → 26.9, SF 26.9 → 25.3 fps (both orders); draws +85 / +125 |
| Render scale 0.87× | hardware scaling 1.15 | SF 25.4 → 28.7 fps (runtime phase, phases/scale.mjs) |
| Render scale 0.8× | hardware scaling 1.25 | SF 25.4 → 30.4 fps |
| Render scale 0.67× | hardware scaling 1.5 | SF 25.4 → 31.6 fps |
| All three effects back (High) | `?tier=desktop` | Paris 30.6 → 21.4 fps (5-min rides, base first and last 30.7 / 30.5) |
| Bloom only | `?tier=desktop&without=ao,shadows` | 30.6 → 26.4 fps |
| Shadows only | `?tier=desktop&without=ao,bloom` | 30.6 → 20.9 fps, +350 draws (the geometry buffer re-renders the scene) |
| AO only | `?tier=desktop&without=shadows,bloom` | 30.6 → 19.3 fps, +350 draws |

| Shadows, 110 m instead of 220 | `…&shadowz=110` | base 30.0 → 22.9 fps (draws barely fall: the extra ~345 are NEAR meshes) |
| Shadows 110 m, geometry buffer at half resolution | `…&shadowz=110&gbufratio=0.5` | 30.0 → 24.5 fps |
| AO, geometry buffer at half resolution | `?tier=desktop&without=shadows,bloom&gbufratio=0.5` | 30.0 → 23.6 fps |

Every effect, even the cheapest variants, is over the 2 fps line, so Phase 6 stays off by default. The cost is the near scene drawn a second time into the geometry buffer (JS +~10 ms); a shadow under 2 fps would need a different technique (e.g. a shadow map read by the city's own shaders, no second scene pass).

Next: SF's GPU (pixel-bound: half resolution takes ~15–18 ms off); the remaining ~100–130 ms frames are mesh upload (toVertexData/bufferData), tile build steps and pathmap buildSoft. static-cull.ts's own loop is ~2.5–3 ms a frame (memory hops over ~7k meshes; reading Babylon's fields directly or keeping the array's capacity did not help) — a side cache would need Babylon prototype hooks.

## Measuring: read this before any phase

- **Harness.**
  - Run `node tools/perf/ab-headful.mjs`: real Chrome, headful, a hands-off ride (`mode=debug`) that raises its own window.
  - Run `tools/perf/ab-sweep.sh OUT "label|query" …` for 5-minute rides, one per configuration.
  - Run `node tools/perf/ab-summary.mjs OUT-stem` for the LOADING/STEADY table.
  - Defaults: `CITY=paris-centre`, `AT=48.8606,2.3376`.
  - Pass extra harness flags to every ride with `EXTRA="--evalfile=… --evalendfile=…"`.
- **Probes** are in tools/perf/probes:
  - `picks-on.js` / `picks-end.js` time every `pickWithRay` and split the time by caller and by mesh.
  - `sss-off.js` / `sss-end.js` force the skin's scattering off and report whether the pre-pass is still on.
  - `rider-info.js` sets `window.__rm` (the rider's meshes), which `tools/perf/phases/rider.mjs` needs.
- **The crash guard.**
  - src/ui/crashguard.ts saves `quality=phone` whenever a run didn't close cleanly, and killing a test browser counts as not closing cleanly.
  - The harness clears `cycledash.*` in localStorage before each load. Pass `--keepsettings` only on purpose.
  - Every log's `load` line must say `"quality":"auto","reducedBy":null`.
  - The owner's own Chrome is on Medium, possibly because of the guard.
- **Conditions.**
  - The owner runs `caffeinate -disu`; a CPU low-power state spoiled one sweep.
  - Keep the test window frontmost: each log ends with `foreground: N/N`, and N/N must match.
  - Steady state takes 2–3 minutes, so judge by the STEADY columns.
- **Ride order matters (2026-12-09).** In a sweep, whichever configuration rides SECOND ran ~4 fps faster, either way round. Always ride A,B then B,A and average; a single A-then-B comparison is not evidence.
- **Runtime phases that recompile materials lie.** Toggling the pre-pass or a material define recompiles every shader, and a 1.5 s warm-up does not cover it; compare such changes with a load-time flag over 5-minute rides.
- **Agents' typechecks load the machine.** Measure only while no subagent is compiling (check `uptime`).
- **Noise.** fps repeats within about ±0.7 across runs. Stutter counts do not: 62–98 a minute on identical baselines. Claim a stutter win only if it is large, or if it holds across repeated runs.
- **Don't edit `src/` during a run.** The Vite dev server reloads the page. Other sessions also edit this checkout.
- **Dev server.** All numbers are from the Vite dev server (:5200), not a production build. Check one key result against `vite preview` before closing a phase.
- **Shared checkout.** See the memory note `shared-checkout-commits`: stage your own files only, never reset HEAD, and commit only when the owner asks.

## Phase 1: one default that fits an M4 Air (biggest win, about 2× fps)

**Goal.** Auto on a Mac gives at least 24 fps steady in Paris, with stutter close to Medium's.

**Files.** src/tier.ts (`TIERS.desktop`), src/ui/settings.ts (quality choices and labels), src/game.ts 292–320 (where the tier is applied), src/render/post.ts (`postStack`, `sunShadows`).

**Owner decision before starting.** Choose one:

- **(a)** AO, shadows and bloom off by default. This is what was measured: 24.5 fps.
- **(b)** Keep them, but over the nearest tiles only. That is Phase 6's work, done first, and it is unmeasured.

Litter and detailed grass (about 2 fps together) are visual features too, so ask about them as well.

**Steps.**

1. Change `TIERS.desktop` toward what was measured:
   - `view: 1`, `mid: 5`, and `minMid` at most 5. Today `minMid: 6`. The memory step-down at game.ts ~3082 only shrinks `MID` while it is above `minMid`, and the regrow at ~3089 aims back at `mid`. Read both before changing them.
   - If the owner chose (a): AO, shadows and bloom off by default (`ao: false`, which gates all three at game.ts:306).
   - Leave the desktop texture sizes, bodies and expressions as they are, and measure each.
   - Litter and detailed grass together cost about 2 fps. Ask the owner before dropping them: they are visual features.
2. **Remove or rename the High option.** It is the desktop tier at dpr 1.5 and ran at 9 fps. Step 1 changes it too, so re-measure it. Nobody should be able to pick something that can't run. If it stays, call it something like "Ultra (future hardware)" and keep dpr at 1.
3. **Don't simply alias Auto to `phone`.** The phone tier also caps textures (512 px vegetation and skins, 2048 facades), drops `keepGeometry` and sets memory budgets. A Mac doesn't need those.
4. Check that the menu still offers the effects (Settings → Graphics) for anyone who wants them, and that the crash guard's step-down still has somewhere lower to go.
5. Check that `?rings=` really does what its comment says. `rings=1,6` alone barely moved the draw count (1 770 → 1 600), so the second number (`mid`, the massing ring) may matter more than expected.

**Acceptance.**

- In one session, before the change: `ab-sweep.sh OUT "target|rings=1,5&without=ao,shadows,bloom"`. After: `"base|" "base2|"` at the new default.
  - The new default's STEADY fps and draws should match the target ride within noise (about ±1 fps).
  - The earlier target ride gave 24.5 fps and 985 draws. One run, so not a hard threshold.
  - Logs say `quality auto`.
- SF: Auto was never measured there. Look up the SF city id in src/city/regions.json (or tools/cities.ts) and a downtown `AT`. Take a before ride and an after ride. At Medium, SF was GPU-heavier (35 ms).
- Owner sign-off on screenshots: the city still looks right without AO and shadows at the new ring size.

## Phase 2: street-performer ground check (removes the worst freezes)

**Goal.** No frame spends more than 5 ms in performer picks, and the acts still never stand inside a building, statue or bench.

**File.** src/render/street-entertainers.ts:

| Line | What |
|---|---|
| 73–74 | `CLEAR_TTL_MS = 8000`, `CLEARS_PER_FRAME = 2` |
| 650 | `clear()`: 9 downward rays per spot, each a full `scene.pickWithRay` over every mesh |
| 695 | `update()`: the cache, re-checked whenever `dirty` is set |

**Steps. Both halves are needed.** The first means fewer checks; the second means a newly seen spot doesn't freeze once each.

1. **Hold verdicts until something near the spot changes,** instead of expiring them every 8 s.
   - Invalidate a spot when its tile or a neighbouring tile builds or releases. The tile layer's `build`/`release` already know the key.
   - Also invalidate when a landmark or other mesh appears whose bounding box covers the spot: `scene.onNewMeshAddedObservable`, checked a frame later when the bounds are valid.
2. **Make one check cheap.**
   - Build the candidate list once per spot, not once per ray: the meshes whose world bounding box overlaps the act's disc and reaches above its floor.
   - Run the 9 rays with `ray.intersectsMesh` against those candidates only.
   - **Constraint: the centre ray finds the act's floor.** `clear()` uses the centre ray's top hit as the floor (a monument's parvis, a bridge deck) and refuses a floor more than 12 m above the placed height. Any exclusion must keep that floor right.
   - Hypothesis to verify: flat ground meshes (`pathsoft`, `ground:*`, occluders) can be skipped for the 8 outer rays, which only look for things sticking up, but not for the centre ray.
   - Huge landmark meshes are the expensive candidates; the Louvre's is 103k triangles. Near the Louvre that mesh may itself be the floor. Options:
     - Use a landmark's footprint data (the landmark JSON, or the ring the builder used) to decide "something stands here".
     - Or build a Babylon submesh octree for those few meshes only.
   - Alternatively, decide "clear" from map data alone: building footprints, landmark rings and street furniture positions. Then the rays only find the floor height.
3. Keep `CLEARS_PER_FRAME` as a tunable, and add a time budget, for example stop once 2 ms have been spent this frame.

**Acceptance.**

- Run the same command as the before measurement: `node tools/perf/ab-headful.mjs --settle=180 --evalfile=tools/perf/probes/picks-on.js --timeline=180 --evalendfile=tools/perf/probes/picks-end.js`.
  - Picks total under 1 s over the 180 s; no frame with more than 5 ms of picks.
  - Before: 23.5 s and 60 frames of 400–650 ms.
  - Run it before your change too, in the same session.
- `window.__entertainers().why` and `tools/.entertainer-shots.mjs`: the acts are still placed and still refused where something stands. Compare counts before and after.
- Heights: dump `s.y` and `s.tops` (set by `clear()`) for the drawn spots before and after, for example via `__entertainers().shown`. No act's floor may change by more than about 0.1 m, especially on the Louvre's parvis and on bridges.
- Note: Phase 1 lowers the baseline cost, so compare the performers' share, not absolute fps.

## Phase 3: traffic and pedestrians (the biggest cost left after Phase 1)

**Goal.** Halve what `without=life` gains. At Medium that is +11 fps today, with stutter down to a third.

**Files.** In the profile's inclusive time:

| File | Function | Share |
|---|---|---|
| src/render/life.ts:463 | `update` | about 5% |
| src/render/street-fleet.ts:168 | `update` | about 4% |
| src/sim/traffic.ts:454 | `update` | about 2% |
| src/sim/crowd.ts:544 | `update` | about 1% |

Line numbers are as of 2026-12-08: grep `update(` if they have moved.

**Most of life's cost is drawing, not simulating.** These four `update` functions are only about 11% of the frame. `without=life` removed far more at Auto: JS 66 → 48 ms, and draws 1 760 → 1 320. So the cars and people cost about 440 draws, plus their share of active-mesh evaluation.

**Steps.**

1. **Attribute first.** Run `tools/perf/draw-kinds.mjs` (groups main-pass draws by mesh kind; `ROWS=1 FILTER=x`) to see which car, walker and prop meshes make up those draws, and in how many passes.
2. **Cut the draws.**
   - Thin-instance or merge what is still drawn one mesh at a time.
   - Shorten the draw range for small things.
   - Keep cars and props out of passes they don't need.
3. **Then the simulation.**
   - Step at a fixed 30 Hz, or 20 Hz beyond 60 m, and interpolate the drawn positions.
   - Find per-frame allocation with `--heapprof=S` on ab-headful, and reuse scratch vectors, matrices and arrays.
   - Thin or freeze what is simulated beyond the drawn range.

**Acceptance.** Life's draws and JS cost (the base minus `without=life` gap in draws and in JS ms) are halved in a same-session pair of rides, and stutter counts don't rise.

## Phase 4: main-thread tile building and landmark placement (background stutter)

**Goal.** Halve STEADY frames >100 ms per minute, after Phases 1–2.

**Files.** In the profile's inclusive time:

| File | Function | Share |
|---|---|---|
| src/render/city.ts (tile `update`, around 1496–1923) | `update` | about 14% |
| src/city/wall-ground.ts, src/city/terrain.ts, src/city/grade.ts (or src/render/grade.ts) | (self time) | 3–3.5% each |
| src/render/landmarks.ts | placement | not measured |

The build budget is `setBuildBudget`, taken from `tier.buildMs` or `?buildms=`.

**Steps.**

1. Attribute the hitches: `node tools/perf/ride-trace.mjs --headful --settle=180000 --secs=40 --hitch=100 --top=6 --n=5`.
2. Move the pure geometry work (terrain grade, wall-ground, building extrusion) into a worker and send back transferable typed arrays. Otherwise, slice it so no single step exceeds the build budget.
3. Cut the roughly 175 MB/s allocation: reuse buffers across tile builds, and avoid temporary arrays in hot loops.

**Acceptance.** ride-trace shows no hitch above 100 ms attributed to tile or landmark work in a 40 s steady window, and STEADY stutter is clearly down across two runs.

## Phase 5: rider (small: about 2 fps at most)

1. **Merge the bike.**
   - It is about 30 StandardMaterial meshes, each drawn in several passes. The Bike class is in ../avatarkit/src/render/bike.ts, a separate repository; it sits under `riderBike.*` nodes.
   - Merge by moving group: the static frame and saddle, the steering assembly (fork, front wheel, stem, bar), each wheel, and the crank and chain. That brings 30 meshes down to about 5.
   - Do it in rider.ts after the build, or upstream in avatarkit if the owner prefers.
2. **Measure the pre-pass properly.**
   - The `sss-off.js` probe turned scattering off, but `scene.prePassRenderer.enabled` stayed true. So the pre-pass was never removed, and its cost is unknown.
   - Find out what keeps it on, for example `scene.subSurfaceConfiguration`, or Babylon keeping it once created. Then measure a ride with it really off, under the Phase 1 defaults.
   - If it costs a pass over the whole scene, drop the skin's scattering.
   - From behind, the scattering is barely visible.
3. **Optional: the owner's idea of a baked rider.**
   - Bake the rider like the crowd (src/render/crowd-baked.ts already bakes cyclists pedalling on kit bikes). The frame would follow the crank angle, not time.
   - The camera is almost always behind the rider, so the face could also go in the chase view: eyes, cornea, brows, lashes, teeth and tongue (6 meshes, 19 morphs each).
   - Losses: breathing, facial expressions, the steering hands, the tumble pose and first-person view handling. All of these need a fallback.
   - Do this only if steps 1–2 leave a measurable gap.

**Acceptance.** The rider adds no more than about 20 draws across all passes. Today hiding it removes about 140; count with `tools/perf/phases/rider.mjs`. Its JS cost should also fall in a same-session `without=rider` pair.

## Phase 5b: draw submission and active meshes (the largest remaining cost)

This is not covered by Phases 1–5. Rendering is about 57% of the frame (inclusive) and `_evaluateActiveMeshes` about 16% at Auto. Even Medium is CPU-bound at 29 ms of JS for 755 draws. After Phases 1–5, expect roughly 30 fps, not 60. Going further means fewer, bigger draws:

- **Merge or instance more per tile.** Earlier work: the landmark shadow merge (f910f2ba). See the `perf-audit-tools` memory note for the families still drawn separately: fringe chunks, plant LOD, ground occluders.
- **Cut active meshes.** Freeze world matrices, and set `alwaysSelectAsActiveMesh` and `doNotSyncBoundingInfo` on static tile meshes. Cheaper culling too: the per-active-mesh cost is about 6.5 µs.
- **Check what each extra pass draws.** Each pass draws the meshes again, so that matters only if Phase 6 brings the effects back.

**Acceptance.** Fewer draws and lower JS ms in same-session A/B rides. Set a concrete target once Phases 1–3 have landed.

## Phase 6 (owner's call): bringing effects back cheaply

Do this only if the owner misses shadows or AO after Phase 1. The goal is to make them scale with what is near, not with the ring:

- shadow casters from the nearest tiles only, with a smaller shadow map
- AO at half resolution
- bloom only (it was the cheapest of the three)

Measure each against the Phase 1 baseline, and keep any effect that costs more than about 2 fps off by default.

## Order and parallelism

- **Phase 1 goes first.** It changes the baseline everything else is measured against.
- **Phases 2, 3 and 5 can then run in parallel.** They touch separate files.
- **Phase 5b comes after Phase 3,** since both cut draws and would muddy each other's measurements.
- **Phase 4 goes after Phase 2,** so the performers' freezes don't hide its effect.
- **Only one browser measurement at a time on this machine.** Two runs at once spoil each other.
