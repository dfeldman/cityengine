# runtime/shaders -- Godot 4 (Mobile renderer) ports of the game's Babylon GLSL

**READ FIRST -- vertex colour channel.** Babylon's `color` attribute is read through the macro `BJS_COLOR` (bjs-common.gdshaderinc).
Default `BJS_COLOR` = **`CUSTOM0`** (RGBA32F custom channel), not `COLOR`, because Godot's `COLOR` is 8-bit unorm (0..1) and these
shaders carry values outside it: facade `color.a` = surface KIND integer (0 wall, 1 atlas, 2 rail, 3-6 roof) + glass/grass/plaza
fraction codes (and `PAGE_STRIDE` layers); road `color.a` = half carriageway width in metres. Shaders that read `CUSTOM0`: **facade-material
(all variants), road-material (all variants), shadows-leaf**. Shaders that read plain `COLOR` (values stay in 0..1; `cartoon` alpha is
id/64 so 8 bits are enough): cartoon-material, cartoon-material-static, shadows, shadows-soft. Define `BJS_COLOR_IS_COLOR` before the
include to switch the first group to `COLOR` (only valid if the mesh importer keeps floats there). `uv2` (facade: foot height, seed +
room-depth integer) also needs 32-bit float UV2.

Everything here is generated: `sh runtime/shaders/tools/build.sh` (repo root) re-extracts the evaluated GLSL strings from `src/render/*.ts`
(vite-node, tools/extract.ts) and re-translates them (tools/glsl2gd.mjs, settings in tools/config.mjs). Fix the translator or the config,
not the outputs. `sh tools/check.sh [substr]` compiles every `.gdshader` on the Mobile renderer (any engine error/warning line = ERR);
`sh tools/sweep.sh` compiles 15 more tier/feature combinations through temporary wrappers. **Compile-verified only: nothing here has been
seen rendering.**

## Layout

Godot cannot `#include` a `.gdshader`, so each module is `<module>.gdshaderinc` (the whole translated shader: tier defaults `#ifndef`-guarded,
`vertex()`, `fragment()`) plus thin `<module>[-variant].gdshader` wrappers that set `render_mode`, the variant's `#define`s and include it.
Shared GLSL chunks the TS pastes into several shaders are includes: `grass-glsl`, `grass-glsl-field` (= GRASS_FIELD_GLSL), `grass-mask`
(= GRASS_HEIGHT_GLSL), `plaza-glsl`, `litter-glsl`, `shop-interiors`. `bjs-common.gdshaderinc` holds the shared helpers.
Wrappers named `*-high*` exist for compile coverage of the High tier (all `#if` branches on); use them or copy them as the desktop tier.
Every block carries `// <file>.ts:<line>` (a `~` means the line was approximated); names of uniforms, varyings, functions and defines are the TS's
(locals that hid a global are suffixed `_l`; `E`, `PI`, `TAU`, `filter`, `repeat`, `instance`, `global`, `sampler` get a trailing `_`).

| TS module | Godot files | default variant uses |
|---|---|---|
| facade-material.ts | facade-material.gdshaderinc; wrappers `facade-material` (walls/roofs, FACADE_DETAIL 1), `-ground`, `-pavement`, `-pages` (PAGE_ARRAY 1), `-high`, `-ground-high` | buildings |
| road-material.ts | road-material.gdshaderinc; `road-material`, `-grass`, `-corridor`, `-carriage`, `-cobblestone`, `-corridor-paris`, `-carriage-paris`, `-trail-{asphalt,dirt,gravel,sand}`, `-high`, `-high-trail` | roads, kerbs, pavements, trails, ground |
| cartoon-material.ts | cartoon-material (instanced: world0-3 + instColor), cartoon-material-static (own world + uv) (+ `-high`) | landmarks, cars, boats |
| grass-glsl.ts, grass-mask.ts (GRASS_HEIGHT_GLSL), plaza-glsl.ts, litter-glsl.ts, shop-interiors.ts (SHOP_IM_GLSL) | the `.gdshaderinc` chunks above (compiled through facade/road/grass-near) | -- |
| grass-near.ts | grass-near-shell, grass-near-card | near grass (the game's options: city fog, mask height ground, city field) |
| water-material.ts | water-material | water |
| shadows.ts | shadows (hard), shadows-soft, shadows-leaf, shadows-blob | multiply-blended shadows |
| sky.ts | sky (the dome shader only) | sky |
| water.ts | water-flow, water-pool, water-splash (one vertex shader, three fragments) | fountain jets/sheets, basin, splash rings |
| rock-material.ts | rock-material | sea cliffs and rock faces |
| far-massing.ts | far-massing (+ stencil write) | distant block massing |
| fountains.ts | fountains | fountain water, boat wakes |
| signs.ts, sign-plates.ts, road-signs.ts | signs (+`-twosided`), sign-plates (+`-twosided`), road-signs | shop boards, name plates, road signs |
| street-mosaics.ts | street-mosaics | pavement mosaics |
| beach-surf.ts | beach-surf, rock-spray | surf strips, rock spray |
| rain.ts | rain | rain box |
| paris/eiffel-night.ts | eiffel-beam, eiffel-dot | tower beams, sparkle |
| pathmap.ts | pathmap, pathsoft | route-map overlay |
| lamp-glow.ts | lamp-glow (was hand-translated; now generated, see doubts) | night lamp light |

## Conventions that matter to the runtime

* **Frame / handedness.** Meshes carry TS world coordinates; one flip `F = diag(1,1,-1)` at the root node. In shaders `world = F * MODEL_MATRIX`
  (= the TS world matrix), so `vWorld`, normals, `sunDir`, `camPos`, `eye`, `uCam` are all TS-frame values and the runtime sets them in that
  frame. No shader builds a tangent from a cross product that needed a sign change. Face culling: the root flip has determinant -1; I rely on
  Godot reversing winding for a mirrored transform, so `cull_back` shaders (facade, cartoon) show the right faces only if the importer keeps
  Babylon's winding -- verify on a wall first, and swap to `cull_front` in the wrapper if they vanish.
* **Camera-relative clip** (render/camera-relative.ts `vpRel`): `bjs_vp_rel()` = P * view-rotation * F; shaders still subtract `camPos`
  (a plain uniform here, the camera in TS frame; set per frame). Godot's single-precision limits are the same, so keep it.
* **Colour space.** All arithmetic stays in display (sRGB) space, as the TS wrote it; `bjs_lin()` converts once into ALBEDO (cheap polynomial,
  `#define BJS_SRGB_EXACT` for the true curve). Textures are sampled WITHOUT `source_color` (raw texels, as Babylon read them). Environment:
  no tonemap (linear), no Godot fog (`fog_disabled`; the TS fogs itself), no ambient/shadows (all `unshaded`).
* **Multiply shadows** (`blend_mul`): the TS writes the factor the ground is multiplied by, in display space; `bjs_lin(k)` (~k^2.2) is the linear
  equivalent. Stencil: shadows/shadows-leaf `stencil_mode read, write, compare_not_equal, 2` and shadows-soft `read, compare_not_equal, 2` carry
  shadows.ts SHADOW_STENCIL (a union, so overlapping shadows do not multiply twice; TS also uses `depthFunction = LESS` with depth write on
  for hard/leaf, which Godot has no switch for). Bit 1 of the stencil is city.ts GROUND_STENCIL: the runtime must not reuse it.
* **Ground layers.** Babylon clears depth between rendering groups (ground groups 0..2); not reproduced here (road/facade-ground shaders are
  plain depth-tested). The spike used a `groundLayer` clip-space push + render_priority; the runtime owns this.
* **Sky.** sky.gdshader sets `POSITION.z = 0` (far plane, reverse-Z) with `depth_draw_never`; the runtime must keep the box mesh centred on the
  camera (TS: `infiniteDistance`, scale SKY_RADIUS 520). Cloud/bird/plane furniture is `cartoon-material` with `fogDensity` 0.00006.
* **grass-near** ignores MODEL_MATRIX and builds world positions from `uCam`: give the shell/card MultiMeshes a huge custom AABB. `world0` is
  per-instance DATA here (shell layer / card cell + seed), fed through `INSTANCE_CUSTOM` (MultiMesh custom data), not a matrix. Likewise
  cartoon-material's `instColor` is `INSTANCE_CUSTOM`; its `world0..3` are the instance transform (`MODEL_MATRIX`). Instance attributes with
  `position`-only meshes (shadows-blob) take the instance transform the same way.
* **Derivatives** are used exactly where the TS uses them (`underside()` in facade ground, `fwidth` in grass-near shells and litter/plaza AA).
* **Tiers.** `FACADE_DETAIL`, `ROAD_DETAIL`, `GRASS_DETAIL` 0/1/2: game.ts sets 2 on Auto for every tier except iOS "ultra" (the phone tier),
  which gets 1; the defaults in these files are 1 (mobile). LITTER is High-only in the game and 0 here; SHOP_IM needs WebGL2 + FACADE_DETAIL 2 + a
  texture array (0 here). `PAGE_LAYERS` (+`PAGE_STRIDE`) in the `-pages` wrapper must be set to the page set's length per material (default 8).
  Precision is left at Godot's default (highp varyings); no `mediump` was introduced because world-space positions in varyings need it.

## Textures the runtime must bind

| sampler | shader(s) | hint in the .gdshaderinc | TS source / notes |
|---|---|---|---|
| wallTex | facade | linear mip aniso, repeat | `walls/<page>` via facadeTexUrl (KTX2 in the web build); invertY=false. Compress ETC2/ASTC with mips |
| atlasTex | facade | linear mip aniso, **clamp** | facade atlas 8x21 cells (G_ATLAS); invertY=false; ASTC 4x4/6x6 (painted, alpha = tint mask: needs 8-bit alpha, not BC1/ETC1) |
| pageTex (2D array) | facade-pages | linear mip aniso, repeat | RawTexture2DArray, one layer per wall page |
| surfaceTex | road | linear mip aniso, repeat | `roads/<surface>.png`, invertY=false; tiny placeholder first (PAGE_THUMB) |
| rockTex | cartoon | linear mip aniso, repeat | rocks/textures/rock_grey_diff.jpg; Babylon default **invertY=true**: flip V on import (or here) |
| tagTex, leafTex | litter (High) | clamp / repeat | tag atlas (TAG_ATLAS cols x rows); leaf-map.ts wrapping fall map |
| shopTex (2D array) | shop interiors (High) | nearest, clamp | shop-interiors/<REGION>.webp, NEAREST |
| uMask | grass-near | nearest, clamp | grass-mask.ts type map (R = type*50, read as floor(r*255/50+.5)); must not be filtered |
| uHeight | grass-near | linear, clamp | mask.heightTexture (float terrain window); use nearest + R32F/RF if the platform cannot filter floats |
| uTex | grass-near card | linear mip, clamp | blade canvas (drawBladeTexture, 256 px), Babylon default invertY=true |
| greyTex, crackedTex, darkTex | rock-material | linear mip aniso, repeat | rocks/textures/rock_{grey,cracked,dark}_diff.jpg; Babylon default **invertY=true**: flip V on import |
| signs | signs | linear mip, repeat | per-page DynamicTexture (canvas, alpha = lettering), invertY=true: flip V; rewritten as texts are added |
| plate, glow | sign-plates | linear mip, clamp | one DynamicTexture per plate, invertY=true: flip V; `glow` only read when `hasGlow` > 0.5 |
| faces | road-signs | linear mip, repeat | one atlas per catalogue (DynamicTexture, up to 4096 px), invertY=true: flip V |
| tiles | street-mosaics | linear mip, repeat | mosaic atlas (DynamicTexture), invertY=true: flip V |

Uniforms below come straight from the translated shaders; "TS sets it to" is the first matching `setXxx('name', ...)` call (a `look.*` value is
DAYLIGHT / applyFacadeLook etc.). Per-frame: `eye` (facade/road/cartoon updateEye), `camPos`, `night`, `time`/`grassTime`/`uTime`, `uCam`.
Values read as 0 by Godot default are wrong for most of these: every one must be set.
