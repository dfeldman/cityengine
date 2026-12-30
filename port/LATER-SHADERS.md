# Later: shaders and startup time

Investigated 30 December 2026. **Postponed by the owner: not needed for v1.** Nothing in the game was changed.

Shaders that a machine has never seen make the first start slower. One big ubershader is not the cure. The plan for later is light stand-ins, drawn until the full shaders are ready.

All times are from an M4 Mac that was busy with other work (load 5 to 70). Trust ratios and back-to-back pairs, not single seconds.

## What there is
- 1,085 variants, 547 different programs. A Paris ride uses about 119 programs and 143 pipelines.
- The source is `.gdshader` for both platforms: `engine/tools/bake_shaders.py` makes GLSL (browser) and Metal (Mac, iPhone). A change to the source reaches both.
- Metal: all 538 texts are in `metal_macos.libs`. That skips only the first stage (text to library). The pipeline (machine code for the card) is still built on the player's machine.
- Metal builds pipelines aside. What has none yet is missing from the picture; the loading screen waits at most 8 s for it (`SHADERS_MOST_S`, `engine/app/loading.cpp`).
- The browser starts with light texts (`engine/tools/lite_shaders.py`) and takes the full ones in while riding. Each swap holds the page for a moment; the dearest full ones never come.

## How to measure a first start on Metal
macOS keeps finished pipelines by their **content**. A copy under a new name, or signed with a new identifier, is NOT cold: its 143 pipelines took 0.13 s. So the "now" column in `engine/shaders/README.md` (pipelines 0.002 s, ready after 5.6 s) is probably not a true first start.

To get one: change a few float constants in each fragment text, compile those to a new `.libs`, and ride with that bundle. Keep the entry name `main0`: the engine looks it up, and crashes without it. Each altered set is cold only once.

## Measured

**Metal, 119 programs of a Paris ride, never seen before, built one after another: 137 s.** Again, cached: 0.09 s. A subset of 14 took 35 s one by one, 11 s all at once.

| Group | Programs | Build time |
|---|---|---|
| landmarks (`cartoon-material-static`) | 2 | 53 s |
| facades | 5 | 21 s |
| roads | 12 | 20 s |
| goods | 1 | 6 s |
| all others | 99 | 37 s |

**Paris start until the street is on the screen (Mac)**

| | Pair 1 | Pair 2 |
|---|---|---|
| shaders never seen | 127 s | 121 s |
| the same, cached | 96 s | 81 s |
| first city tile, never seen / cached | 48 / 10 s | 41 / 14 s |

New shaders cost about 30 to 40 s here and also hold up the city's loading. The rest is mostly loading on a busy Mac.

**Browser, start set of 146 programs with light texts, Chromium:** 33 s of compiling aside, 17 s of first draws that hold the page.

## Ideas, and what became of them

| Idea | Result |
|---|---|
| Functions not forced inline (Metal) | **Rejected.** Builds about 7 times faster, but the scene pass went from 7.5 to 345 ms. Only functions over 2,000 letters kept apart: 278 ms. |
| The compiler chooses what to inline (Metal) | **Rejected.** Builds no faster overall. |
| One ubershader for facades, landmarks and roads | **Not advised, not tried.** The biggest texts are already the dearest to build. |
| Merge the road's options and kinds | **Small gain, estimated.** On top of the next row: Metal about 5 % less, browser 121 to 104 programs and page holds 12 to 9 s. Best case: a merged shader costs more than its dearest part, and road pixels may get slower. |
| Build only the plain or the `ENGINE_WHOLE` form at the start | **Promising, estimated.** Metal 27 % less; browser 24 % less compiling, 31 % less page holds. |
| Light stand-ins on Metal | **Promising.** Four heavy shaders with every function over 1,200 letters emptied: 0.2 s instead of 12 s. A lower bound: with the whole set emptied that way the scene was black. |

## Plan, when it is taken up
1. **Baseline.** One true first start on a quiet Mac in each city, and one on the iPhone (never measured). If that is short enough, stop here.
2. **Light stand-ins on Metal**, behind a switch: landmarks, facades, roads, goods first (73 % of the build time). Keep base colour, texture and sunlight; drop reflections, rooms and fine detail. Take the rules for what to keep from `lite_shaders.py`. Seams: `pipelineAside` and `pipelineOf` in `engine/src/pipelines.inl`, the calls in `walk.inl`.
3. **The plain form stands in for the `ENGINE_WHOLE` one**, both platforms. Plain is the complete shader, with its discards; WHOLE is there because it draws faster. Check first that both take the same uniforms and textures. Seam: `materialOf` in `engine/src/upload.inl`.
4. **Fewer full pipelines at once** while the city loads, so that they do not take its processor time.

Done means: a shorter true first start, no lasting loss of frame rate, and pictures of both cities by day and night, before and after the swap.

## Not known
- First start on a quiet Mac, on an iPhone, and in San Francisco.
- How long a usable light shader takes to build, and how visible the swap is.
- GPU cost of any merged shader.

## Tools
`ENGINE_SHADERLOG=FILE` with `engine/tools/shader_report.py`; `engine/tools/web-shaders.mjs` for the browser. To compare the GPU cost of two bundles in one running game: `ENGINE_DO` with `bench` and `shaders` (`engine/app/window_script.cpp`), in ABBA order. Give the city time to load first, and give no later step a larger time than `clock`: it stops the script's timer. The scratch scripts of this study were not kept.
