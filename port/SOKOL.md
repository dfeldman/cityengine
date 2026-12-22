# Sokol engine (started 2026-12-21) — the future primary version of the game

One codebase, native (Metal) and web (WASM + WebGL2), no Godot at run time. Owner's goal: the entire port on Sokol, native and WASM.

## Design

- `port/engine/` is our own small retained-mode engine on `sokol_gfx`. Its headers expose the ~40 Godot classes the glue uses, under the
  same names (`port/engine/include/godot_cpp/...`), so `port/godot/src/*.cpp` compiles UNCHANGED against either Godot or this engine.
  Godot stays as the reference picture for A/B shots. Nothing links or ships Godot.
- **Threads:** glue may create meshes/images/materials on any thread; they are CPU data until first drawn. Every `sg_*` call is on the main thread.
  GPU handles freed on any thread go through a deferred queue.
- **Shaders:** `tools/bake_shaders.py` translates gdshader code (generated files and the inline strings alike) to annotated GLSL, runs
  `sokol-shdc`, and packs a bundle keyed by a hash of the shader code. The app writes any code it lacks to `port/build/shaders/missing/`.
- **Frame:** linear HDR target (as Godot Mobile), reverse-Z, stencil; then glow, sRGB encode, the TS grade, HUD.
- **Data:** `geo/datafs.hpp`. Native: packs or loose files. Web: HTTP fetch of the same paths.
- **Web:** pthreads (needs COOP/COEP headers), `port/engine/tools/serve.mjs`.

## Toolchain (official sources, in ~/sokol-tools)

| Tool | Source | Commit / version |
|---|---|---|
| sokol | github.com/floooh/sokol | 4d447ea3f182d35da591df8406d076be733c4da7 |
| sokol-shdc | github.com/floooh/sokol-tools-bin osx_arm64 | sha256 54b98765886f4abd3bb86ffcf8c75c5073073a7fb009e7f693fb2f4d9ce3baa6 |
| stb | github.com/nothings/stb | 21866938dc8288aec83f31bb02e655a0d3847cd7 |
| emsdk | github.com/emscripten-core/emsdk | 8a318c8b9a41a21936328f0fdff3498d46b7b518, `latest` |
| meshoptimizer 1.3, cgltf | already local, BabylonNative's bgfx 3rdparty | copy in port/engine/third_party |

## Status
See the checklist at the end; keep it current.

## Wanted once the core works (owner, 2026-12-21)
Only after native and web both run well:
1. Development overlay: heap use, FPS, time of each stage (sim, streaming, cull, upload, draw, passes).
2. Go to coordinates, copy the current coordinates.
3. Map with search.
4. Pause, then pan and zoom the view.
5. J shows the paths (the TS game's J key).
