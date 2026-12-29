# Babylon Native alpha (spike, 2026-12-10)

Goal: get past Chrome's ~4 GB tab cap and iOS Safari's ~384 MB WebContent kill by running the game
under [Babylon Native](https://github.com/BabylonJS/BabylonNative). Throwaway test versions, not the
final port. Babylon Native lives in `../BabylonNative` (commit aa5cdf0, Babylon.js 9.38.1 UMD; the
game pins 9.26 but bundles against Native's global `BABYLON`, so one core is shared).

## Verdict so far

| question | answer |
|---|---|
| Escapes the 4 GB cap? | **Yes.** macOS process held 12 GB (10 GB JS heap + 1.9 GB GPU), no cap. |
| Escapes iOS 384 MB? | **Very likely.** A native app is limited by jetsam, not by Safari's WebContent cap; the `com.apple.developer.kernel.increased-memory-limit` entitlement raises it further. Per-device limits ("GBs on current iPhones") are unverified recall — depends on the phone. **Not measured on a device** — no signing identity or phone on this Mac. |
| Game code runs unmodified? | **Mostly.** Terrain, roads, textured facades, lamps, sea, sky stream in for sausalito-mini and San Francisco with zero src/ changes; ~5 small shims in native/. |
| HUD? | Yes, Babylon GUI (speed, distance, fps, toast) on iOS once fonts are registered. Touch/key steering is written but **untested** (no way to tap the simulator from here). |
| iOS speed | The catch: **no JIT on iOS** for third-party apps. iOS-like (JIT off) SF runs ~3x slower per frame and ~8x slower at startup. Needs work before it's pleasant. |

## Measured (MacBook, shared with other sessions — CPU ms/frame is the reliable number)

San Francisco, `ultra` (phone) tier, riding 8 m/s, frames 75–150 s in:

| | JIT (macOS, re-signed) | JIT off (≈ iOS) |
|---|---|---|
| CPU per frame (all threads) | **16.7 ms** | **49 ms** |
| wall fps (machine load ~20) | 39.6 | 12.9 (p50 47–62 ms) |
| first 20 tiles | 2.8 s | 22 s |
| bundle load+eval (11.6 MB minified) | 1.2 s | 1.2 s |
| footprint | 1.1 GB (JSC heap 683 MB, GPU 253 MB) | 690 MB (JSC heap 322 MB, GPU 258 MB) |

- JIT-off with a stationary camera: 22–29 fps (2,400 meshes).
- **Native uses more memory than the web build, not less**, and it is not like-for-like: the alpha omits
  trees, crowd, landmarks and signs, yet its footprint (690 MB no-JIT – 1.1 GB JIT) exceeds the web's
  470–550 MB on the same tier (docs/IOS_MEMORY.md, retained heap 138–185 MB). `JSC_logGC=1` works:
  after a **full collection the live JS heap is ~230 MB** (SF ultra, JIT, 60 s), while JSC grows heap
  capacity to ~1 GB because this Mac has RAM to spare — most of the footprint is lazy collection, which
  JSC sizes from device RAM on a phone. With `JSC_forceRAMSize=512MB`
  the JS thread sat in GC/allocation slow paths at ~450 MB and stopped making progress (sampled; no
  callstack dump involved) — so SF needs more than ~512 MB of JSC budget. The win is the ceiling, not
  the size.
- **No leak over a long ride**: 14 min at 20 m/s, 14.7 km, 30k frames through SF (ultra, JIT) — footprint
  peaks 1.2 GB early, settles at ~1.0 GB; GPU flat at 260 MB; tiles evicted and rebuilt throughout.
- iOS simulator (sim JSC, bundled data): SF rides at 28–41 fps, 858 MB footprint. The simulator
  enforces neither jetsam nor the device's JIT ban — it proves the app works, not the phone numbers.
- Synthetic CPU bench (math/objects/JSON/typed loops): node 404 ms · JSC JIT 290 ms · JSC no-JIT 4,068 ms.
  Game frames are only ~3x slower without JIT because much per-frame CPU is native (bgfx/Metal).

Where JIT-off frame time goes (profiled in native/ride.ts): Babylon's JS render loop — material
`bindForSubMesh` ~40 ms/frame at peak (occluder StandardMaterial, road, facade), active-mesh
evaluation; native draw submission only 1–3 ms. City mesh building is a one-time 17–30 s burst.

## Cutting the no-JIT frame cost (2026-12-10)

In-run A/B, SF, phone tier, JIT off (`__ab`, `__abPlan` in alpha.ts; `native/ab-phases.py` reads the log).
The city already batches its meshes (2,580 meshes, ~190 drawn), so merging gave nothing. The per-frame cost is
Babylon walking all 2,580 meshes to pick the visible ones, plus material readiness checks.

| standing still | CPU ms/frame |
|---|---|
| normal | 66 |
| materials frozen | 56 |
| visible list frozen | 25 |
| both | 21.6 |
| Babylon `freezeActiveMeshes()` redone every 1 s | 47 (its `executeWhenReady` walks every mesh) |

| riding 6 m/s, alternating | CPU ms/frame |
|---|---|
| normal | 60, 62 |
| refreeze: materials frozen, visible list rebuilt every 1 s under a 1.4× fov, frustum clipping kept | 42 (tiles streaming in), 24 |

The refreeze sets Babylon internals (`_evaluateActiveMeshes`, `_activeMeshesFrozen`, `_activeMeshesFrozenButKeepClipping`).
Pop-in probe (`__missCheck`: meshes in the real frustum missing from the frozen list, checked 4×/s, JIT, riding):
first version 1–7 of ~160 missing on average with spikes of 45–66. Fixes, each a tunable global:
refreeze 150 ms after new meshes arrive or a mesh is switched on (`__newRefreeze`), and evaluate from 20 m behind the
camera (`__reback`) with the far plane pushed out to match. After that most 10 s windows miss nothing; what is left
is mostly `ground:occluder` (invisible, depth only) and short spikes of ~20 meshes. 8 simulator shots in frozen mode
show no holes. Turn it on with `globalThis.__refreeze=1` in a prelude.

**Load confound (important).** CPU-ms/frame is *not* load-invariant on this Mac: the same no-JIT riding A/B gave
normal 7.6 / frozen 7.0 ms at load avg 2–5, 28–44 / 21 at load 8, and 60 / 24 at load 20+ — probably the process
landing on efficiency cores. JIT at load 2–5: 5.1 / 2.4–4.6. So every absolute no-JIT number above is an upper
bound; on fast cores JIT-off looks ~1.5× slower, not 3×. Only ratios inside one run are reliable. A real
iPhone measurement is the only way to settle it.

## Traps found (each cost real time)

1. **JIT is off in the stock macOS build**: an Apple-Silicon app needs `com.apple.security.cs.allow-jit`
   or JSC silently runs `useJIT=false` (12x slower). Re-sign after every build (below).
   `JSC_dumpOptions=2` shows it; `JSC_useJIT=false` reproduces iOS speed on the Mac.
2. **Playground host turns `console.error` into a symbolicated callstack dump** (spawns a process per
   frame, blocks rendering for seconds or minutes). Looked like hitches and "hangs". alpha.ts routes
   console.error and `BABYLON.Logger.Error` (which bypasses console patches) to the log as `[err]` /
   `[bjs-err]`. The one dump caught was Babylon's **"Unable to compile effect"** — some shader failed
   to compile once on Native (no-JIT SF run, ~70 s in); not reproduced in two later runs, effect unknown.
   A real host app must not dump on errors.
3. Native `fetch` Response has no `headers.get('content-type')` → map/store.ts + tilestore.ts think
   there is no bake. `native/fetch-poly.ts`.
4. Zero-length index buffers throw in `recordIndexBuffer` (alpha substitutes a dummy; fix in src).
5. **No polygon offset**: `zOffset is not supported in Native engine` (decals/markings may z-fight;
   not seen on the SF street shot). Logged once by alpha.
6. **No system fonts**: canvas text is invisible until TTFs are registered (`hud.ts loadFonts`); also
   matters for the game's DynamicTexture signs (off in the alpha).
7. No KTX2 (needs workers + wasm): facades fall back to PNG — `?facadektx=0` via the location shim.
   No wasm on iOS without JIT either.
8. `pkill -f` with a pattern also in your own command line kills your shell (exit 144) — use `pkill -x`.

Not ported in the alpha: sign plates, ground layers (stencil), grade/ivy/shadows/fineocc/courts,
trees, landmarks, life/crowd, sky dome, minimap, menus, audio, storage.

## Files (native/)

- `bundle.mjs` — esbuild: game TS → one classic script; `@babylonjs/*` → global `BABYLON`, Vite `?url`
  and `node:*` stubbed. `MINIFY=1` to minify.
- `shim.ts` (window/location/document/navigator), `fetch-poly.ts` — must be the first imports.
- `alpha.ts` — the alpha: tier presets from src/tier.ts (`__tier`), endless ride (at each node takes
  the exit nearest the steer input, straightest with none, u-turns at dead ends → runs forever
  hands-off), HUD, stats every 5 s, `hitch` log for frames >300 ms, `__freeze` option (the one A/B
  was worse, 130 vs 49 CPU-ms/frame, under heavy load — inconclusive, not a remedy).
- `hud.ts` — Babylon GUI HUD + `loadFonts()`; tunables in `HUD`.
- `ride.ts` — older slice with the profiling hooks (`__prof`, `__mit`, `__stopAt`, `__snapAt`).
- `shader-test.ts` — cartoon/road/facade materials compile check (all pass).
- `measure-mac.sh <city> <secs> [log] [prelude]` — headless run + footprint/CPU samples every 15 s;
  env `TIER`, `SPEED`, `NOJIT=1`. `cpu-per-frame.py out.txt [from_s]` turns that into CPU ms/frame.
- `run-mac.sh [city] [tier]` — play it in a window on macOS.
- `pack-ios.sh <sim|device> <city> [out.app]` — copy of the iOS Playground app with the alpha as its
  `experience.js`. `sim` reads this Mac's public/ over file://; `device` copies the city + shared
  assets into the app (app:///public/) — `PLAT=iphonesimulator` tests that layout in the simulator
  (verified with SF, 267 MB app).

## Building

```
brew install cmake
cd ../BabylonNative && export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
cmake -B build/macOS -G Xcode && cmake --build build/macOS --config RelWithDebInfo --target Playground -- -jobs 6
codesign --force --sign - --options runtime --entitlements ../cityengine/native/jit.entitlements build/macOS/Apps/Playground/RelWithDebInfo/Playground.app
cmake -B build/iOS -G Xcode -D IOS=ON -D CMAKE_CXX_FLAGS=-DCITY_RIDE_LEAN
xcodebuild -project build/iOS/BabylonNative.xcodeproj -target Playground -configuration RelWithDebInfo -sdk iphonesimulator -arch arm64 CODE_SIGNING_ALLOWED=NO
```

`native/jit.entitlements` = plist with `com.apple.security.cs.allow-jit` true. First macOS build ~10 min.
Xcode is installed but not selected (CLT is) — hence DEVELOPER_DIR; `sudo xcode-select -s
/Applications/Xcode.app/Contents/Developer` would let the iOS Simulator tool attach too.
Local patch in ../BabylonNative: `Apps/Playground/Shared/PlaygroundScripts.cpp` skips ammo,
materials, procedural textures, meshwriter, serializers under `CITY_RIDE_LEAN`.

Simulator: `native/pack-ios.sh sim san-francisco`, `xcrun simctl install booted native/build/CityRide-sim.app`,
`xcrun simctl launch booted com.BabylonNative.Playground.iOS`; logs via
`xcrun simctl spawn booted log show --last 1m --predicate 'process == "Playground"'`.
**`simctl terminate` it afterwards** — it keeps rendering and skews every other measurement.

## Device test (owner)

1. Xcode → Settings → Accounts: add an Apple ID (free team works for 7-day installs).
2. Build for device: `cmake -B build/iOS …` as above, then open `build/iOS/BabylonNative.xcodeproj`,
   Playground target → Signing: your team, add capability *Increased Memory Limit*; build to the phone.
   Or `xcodebuild … -sdk iphoneos -allowProvisioningUpdates DEVELOPMENT_TEAM=<id>`.
3. `PLAT=iphoneos native/pack-ios.sh device san-francisco`, re-sign the packed app with the same
   identity + entitlements, `xcrun devicectl device install app --device <udid> native/build/CityRide-device.app`.
4. Watch `[alpha]` lines in Console.app; memory via Xcode's debug gauge. The questions only a phone
   answers: real jetsam headroom, real no-JIT fps on an A-series chip, thermal behaviour.

## What a real port would need

- A host app instead of the Playground (no test harness, no console.error dumps, lean script list,
  proper safe-area/touch/keyboard, os_proc_available_memory to drive the game's memory governor).
- iOS speed: cut per-frame JS. Hypothesis, not yet validated: fewer, merged meshes per tile and
  material (each mesh costs JS every frame without JIT); cheaper occluder material binds; split
  the 11.6 MB bundle per city (paris-looks.json 4.9 MB and all landmark builders load for SF).
- Startup without JIT (22 s to first tiles): build fewer meshes up front, or pre-bake tile meshes.
- Replace the DOM HUD/menus with GUI; DynamicTexture signs need fonts; KTX2 → PNG or a native
  transcoder; polygon offset for decals.
