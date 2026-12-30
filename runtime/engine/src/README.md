# engine/src: what each file does
The engine draws, reads the machine and opens a window. It knows nothing of cities or of the game: it may include `runtime/base`, `engine/include` and itself (`runtime/tools/city-names.py check` watches that). What it needs from above comes in through three doors:

- `platform.hpp`: `WindowCalls` (the game's frame, events, end) and `eng::Host` (save now, the cap on pictures a second)
- `include/engine/trace.hpp`: light, lamps, options of the traced light
- `include/engine/height_windows.hpp`: the height grid as arrays; `godot/src/trace_grid_feed.h` fills it from `geo/trace_grid.hpp`

An `.inl` is a part of the one file that includes it, in that order; they share its statics.

| File | Does |
|---|---|
| `render.hpp` | the renderer's face to the scene and the app |
| `render.cpp` | shared state, `renderFrame` (the order of the passes), start and end. Its parts: |
| `shader_bundle.inl` | the shaders' texts of this backend: the file, its light first part, the rest |
| `shaders.inl` | a shader from its text, at once or aside; reload in development |
| `pipelines.inl` | pipelines for a vertex layout and a target |
| `programs.inl` | one program for all shaders whose texts are the same, made when first drawn; which pipelines it has |
| `shader_libs.inl` | programs compiled ahead (`tools/metal_libs.py`), found by the hash of their text |
| `shader_log.inl` | `ENGINE_SHADERLOG=FILE`: what each program and pipeline took |
| `upload.inl` | pictures, meshes and materials onto the card |
| `idle.inl` | meshes nobody draws are packed off the card (phones) |
| `walk.inl` | the tree walked and culled into a list of draws |
| `draw.inl` | that list sorted and drawn |
| `targets.inl` | the pictures drawn into, the 2D over the frame, the full-target pass |
| `trace.inl` | the traced light: sky, sun's shadows, bounced light, `b_tr[]` |
| `grid_upload.inl` | the height grid into its textures (part of `trace.inl`) |
| `materials.inl`, `surf_pack.hpp` | the scanned ground surfaces (part of `trace.inl`) |
| `drain.inl` | buffers and pictures let go, a few a frame |
| `collect.inl` | `ENGINE_COLLECT=1`: writes the shaders a scene holds |
| `render_null.cpp` | no GPU: the headless build |
| `scene.cpp` | objects, nodes, materials, singletons, skeletons. Its parts: |
| `mesh.inl` | meshes, their simpler forms, multimeshes |
| `workers.inl` | worker threads and their tasks |
| `image.cpp`, `gltf.cpp`, `text.cpp` | pictures, models and lettering from files |
| `platform.hpp` | what differs between systems |
| `platform_apple.mm`, `platform_web.cpp`, `platform_linux.cpp` | Metal; WebGL2 in a browser; OpenGL without a window. Each holds sokol's code and these parts: |
| `window.inl`, `gamepad.inl` | sokol_app's window; reading a game pad |

The game's side of the window is in `engine/app`: `window.cpp` (frame), `window_events.cpp` (keys, mouse, fingers), `window_script.cpp` (`ENGINE_DO`), `gamepad.cpp` (what the buttons do), `mac.mm` (menu bar), `kits_linux.cpp`.
