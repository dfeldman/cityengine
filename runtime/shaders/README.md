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
| shopTex (2D array) | shop interiors | linear mipmap, clamp | shop-interiors/<region>.webp: three layers a room (godot/src/shop_interiors_port.h) |
| shopAux (2D array) | shop interiors | linear mipmap, clamp | shop-interiors/<region>-depth.webp: a room's three depths and the daylight's share of its middle layer |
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

### facade-material  (src/render/facade-material.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `camPos` | vec3 | camera-relative.ts:36 `camPos` |
| `glassMixes` | vec4 | facade-material.ts:1237 `pages.flatMap((p) => (GLASS_LOOKS[p.replace(/-far$/, '')] ?? GLA` |
| `wallTex` | sampler2D | texture: facade-material.ts:1128 `wall` |
| `atlasTex` | sampler2D | texture: facade-material.ts:1129 `atlas` |
| `sunDir` | vec3 | facade-material.ts:1298 `look.sun`<br>road-material.ts:1024 `look.sun` |
| `sunColour` | vec3 | facade-material.ts:1299 `look.sunColour`<br>road-material.ts:1025 `look.sunColour` |
| `skyColour` | vec3 | facade-material.ts:1300 `look.skyColour`<br>road-material.ts:1026 `look.skyColour` |
| `groundColour` | vec3 | facade-material.ts:1301 `look.groundColour`<br>road-material.ts:1027 `look.groundColour` |
| `fogColour` | vec3 | facade-material.ts:1302 `look.fogColour`<br>road-material.ts:1028 `look.fogColour` |
| `fogDensity` | float | facade-material.ts:1303 `look.fogDensity`<br>road-material.ts:1029 `look.fogDensity` |
| `eye` | vec3 | facade-material.ts:1133 `new Vector3(0, 1e5, 0)`<br>facade-material.ts:1240 `new Vector3(0, 1e5, 0)` |
| `zenith` | vec3 | facade-material.ts:1304 `look.zenith`<br>road-material.ts:1032 `look.zenith` |
| `horizon` | vec3 | facade-material.ts:1305 `look.horizon`<br>road-material.ts:1033 `look.horizon` |
| `night` | float | facade-material.ts:1306 `NIGHT`<br>road-material.ts:1030 `NIGHT` |
| `flatGround` | float | facade-material.ts:1131 `variant === 'ground' ? 1 : 0`<br>facade-material.ts:1239 `0` |
| `weathering` | float | facade-material.ts:1293 `v`<br>facade-material.ts:1297 `WEATHERING` |
| `stoneKind` | float | facade-material.ts:1111 `kind`<br>facade-material.ts:1234 `0` |
| `pageCourses` | float | facade-material.ts:1112 `courses`<br>facade-material.ts:1235 `0` |
| `pageTex` | sampler2DArray | texture: facade-material.ts:1266 `tex` |
| `glassMix` | vec4 | facade-material.ts:1114 `new Vector4(sheer, drapes, blind, room)` |
| `glassCoat` | float | facade-material.ts:1115 `coat`<br>facade-material.ts:1236 `0` |
| `grassTime` | float | grass-glsl.ts:112 `(performance.now() / 1000) % 3600)` |
| `ltZone` | vec4 | litter-glsl.ts:178 `Array.from(ZONES)` |
| `ltAmt` | vec4 | litter-glsl.ts:179 `Array.from(AMTS)` |
| `ltBase` | vec4 | litter-glsl.ts:180 `{ x: BASE[0], y: BASE[1], z: BASE[2], w: BASE[3] } as never` |
| `tagTex` | sampler2D | texture: litter-glsl.ts:181 `tagAtlas(scene, REGION) as Texture` |
| `leafTex` | sampler2D | texture: litter-glsl.ts:182 `leafTexture(scene)` |
| `shopTex` | sampler2DArray | texture: shop-interiors.ts:276 `TEX`<br>shop-interiors.ts:308 `TEX ?? placeholder(scene)` |
| `shopFronts` | vec4 | shop-interiors.ts:305 `EMPTY`<br>shop-interiors.ts:325 `arr` |
| `shopAux` | sampler2DArray | texture: shop_interiors_port.h `auxTex` |
| `shopPick` | vec4[32] | geo/shop_interiors.hpp `pickTable` (the draw for nameless shops) |
| `shopHomes` | vec4 | geo/shop_interiors.hpp `groupsOf` (first flat, flats, first office, offices) |
| `shopHalls` | vec4 | geo/shop_interiors.hpp `groupsOf` (first hall, halls) |

### road-material  (src/render/road-material.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `surfaceTex` | sampler2D | texture: road-material.ts:970 `tex`<br>road-material.ts:975 `small` |
| `cliff` | float | road-material.ts:948 `CLIFF_SURFACES.has(surface) && !variant ? 1 : 0` |
| `sunDir` | vec3 | road-material.ts:1024 `look.sun`<br>facade-material.ts:1298 `look.sun` |
| `sunColour` | vec3 | road-material.ts:1025 `look.sunColour`<br>facade-material.ts:1299 `look.sunColour` |
| `skyColour` | vec3 | road-material.ts:1026 `look.skyColour`<br>facade-material.ts:1300 `look.skyColour` |
| `groundColour` | vec3 | road-material.ts:1027 `look.groundColour`<br>facade-material.ts:1301 `look.groundColour` |
| `fogColour` | vec3 | road-material.ts:1028 `look.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | road-material.ts:1029 `look.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `pageMetres` | float | road-material.ts:983 `ROAD_PAGE_METRES` |
| `marked` | float | road-material.ts:985 `MARKED.has(surface) && !look ? 1 : 0` |
| `lanes` | float | road-material.ts:987 `variant === 'layer:carriage' // (!variant && MARKED.has(surface)` |
| `night` | float | road-material.ts:1030 `NIGHT`<br>facade-material.ts:1306 `NIGHT` |
| `wetness` | float | road-material.ts:1031 `WETNESS` |
| `zenith` | vec3 | road-material.ts:1032 `look.zenith`<br>facade-material.ts:1304 `look.zenith` |
| `horizon` | vec3 | road-material.ts:1033 `look.horizon`<br>facade-material.ts:1305 `look.horizon` |
| `eye` | vec3 | road-material.ts:1035 `new Vector3(0, 1e5, 0)`<br>facade-material.ts:1133 `new Vector3(0, 1e5, 0)` |
| `grassTime` | float | grass-glsl.ts:112 `(performance.now() / 1000) % 3600)` |
| `ltZone` | vec4 | litter-glsl.ts:178 `Array.from(ZONES)` |
| `ltAmt` | vec4 | litter-glsl.ts:179 `Array.from(AMTS)` |
| `ltBase` | vec4 | litter-glsl.ts:180 `{ x: BASE[0], y: BASE[1], z: BASE[2], w: BASE[3] } as never` |
| `tagTex` | sampler2D | texture: litter-glsl.ts:181 `tagAtlas(scene, REGION) as Texture` |
| `leafTex` | sampler2D | texture: litter-glsl.ts:182 `leafTexture(scene)` |

### grass-near-shell  (src/render/grass-near.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `uSky` | vec3 | grass-near.ts:406 `L.sky); m.setColor3('uSunCol', L.sunCol); m.setVector3('uSunDir'` |
| `uSunCol` | vec3 | grass-near.ts:406 `L.sunCol); m.setVector3('uSunDir', this.sun` |
| `uSunDir` | vec3 | grass-near.ts:406 `this.sun` |
| `uFog` | vec3 | grass-near.ts:407 `L.fog); m.setFloat('uFogD', L.fogD); m.setFloat('uExpo', L.expo` |
| `uFogD` | float | grass-near.ts:407 `L.fogD); m.setFloat('uExpo', L.expo` |
| `uExpo` | float | grass-near.ts:407 `L.expo` |
| `uCam` | vec3 | grass-near.ts:408 `this.cam` |
| `uMaskO` | vec3 | grass-near.ts:409 `new Vector3(o.x, o.z, o.size)` |
| `uMask` | sampler2D | texture: grass-near.ts:319 `this.mask.texture` |
| `uBaseY` | float | grass-near.ts:320 `opt.baseY ?? 0` |
| `uHeight` | sampler2D | texture: grass-near.ts:317 `hTex` |
| `uShell` | vec4 | grass-near.ts:345 `new Vector4(R, 0, 0, 0)` |
| `uShH` | vec4 | grass-near.ts:346 `v4(GN.shellH)` |
| `uShCell` | vec4 | grass-near.ts:347 `v4(GN.shellDens)` |
| `uStraw` | vec4 | grass-near.ts:348 `v4(GN.straw)` |

### grass-near-card  (src/render/grass-near.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `uSky` | vec3 | grass-near.ts:406 `L.sky); m.setColor3('uSunCol', L.sunCol); m.setVector3('uSunDir'` |
| `uSunCol` | vec3 | grass-near.ts:406 `L.sunCol); m.setVector3('uSunDir', this.sun` |
| `uSunDir` | vec3 | grass-near.ts:406 `this.sun` |
| `uFog` | vec3 | grass-near.ts:407 `L.fog); m.setFloat('uFogD', L.fogD); m.setFloat('uExpo', L.expo` |
| `uFogD` | float | grass-near.ts:407 `L.fogD); m.setFloat('uExpo', L.expo` |
| `uExpo` | float | grass-near.ts:407 `L.expo` |
| `uCam` | vec3 | grass-near.ts:408 `this.cam` |
| `uMaskO` | vec3 | grass-near.ts:409 `new Vector3(o.x, o.z, o.size)` |
| `uMask` | sampler2D | texture: grass-near.ts:319 `this.mask.texture` |
| `uBaseY` | float | grass-near.ts:320 `opt.baseY ?? 0` |
| `uHeight` | sampler2D | texture: grass-near.ts:317 `hTex` |
| `uLayer` | vec4 | grass-near.ts:412 `v4(c.layer)); c.m.setVector2('uInOut', new Vector2(c.inOut[0], c` |
| `uCH` | vec4 | grass-near.ts:387 `v4(GN.cardH)); m.setVector4('uCW', v4(GN.cardW)); m.setVector4('` |
| `uCW` | vec4 | grass-near.ts:387 `v4(GN.cardW)); m.setVector4('uCWind', v4(GN.wind)); m.setVector4` |
| `uCWind` | vec4 | grass-near.ts:387 `v4(GN.wind)); m.setVector4('uCStraw', v4(GN.straw)` |
| `uCStraw` | vec4 | grass-near.ts:387 `v4(GN.straw)` |
| `uK0` | vec4 | grass-near.ts:389 `v4([0, 0, 0, GN.bKeep])); m.setVector4('uK1', v4([1, 1, 1, GN.bR`<br>grass-near.ts:391 `v4(GN.aKeep)); m.setVector4('uK1', v4(s(GN.aR0))); m.setVector4(` |
| `uK1` | vec4 | grass-near.ts:389 `v4([1, 1, 1, GN.bR0 * rg])); m.setVector4('uK2', v4([1, 1, 1, GN`<br>grass-near.ts:391 `v4(s(GN.aR0))); m.setVector4('uK2', v4(s(GN.aR1))` |
| `uK2` | vec4 | grass-near.ts:389 `v4([1, 1, 1, GN.bR1 * rg])`<br>grass-near.ts:391 `v4(s(GN.aR1))` |
| `uInOut` | vec2 | grass-near.ts:412 `new Vector2(c.inOut[0], c.inOut[1])); c.m.setFloat('uTime', time` |
| `uTime` | float | grass-near.ts:412 `time` |
| `uTex` | sampler2D | texture: grass-near.ts:366 `tex` |

### cartoon-material  (src/render/cartoon-material.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `camPos` | vec3 | camera-relative.ts:36 `camPos` |
| `eye` | vec3 | cartoon-material.ts:940 `eye`<br>facade-material.ts:1133 `new Vector3(0, 1e5, 0)` |
| `sunDir` | vec3 | cartoon-material.ts:929 `look.sun`<br>facade-material.ts:1298 `look.sun` |
| `sunColour` | vec3 | cartoon-material.ts:930 `look.sunColour`<br>facade-material.ts:1299 `look.sunColour` |
| `skyColour` | vec3 | cartoon-material.ts:931 `look.skyColour`<br>facade-material.ts:1300 `look.skyColour` |
| `groundColour` | vec3 | cartoon-material.ts:932 `look.groundColour`<br>facade-material.ts:1301 `look.groundColour` |
| `fogColour` | vec3 | cartoon-material.ts:933 `look.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | cartoon-material.ts:934 `look.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `night` | float | cartoon-material.ts:935 `NIGHT`<br>facade-material.ts:1306 `NIGHT` |
| `stone` | float | cartoon-material.ts:908 `name === 'cartoonLandmark' // name === 'cartoonBridge' ? 1 : 0` |
| `flood` | float | cartoon-material.ts:910 `name === 'cartoonLandmark' // name === 'cartoonBridge' // name.s` |
| `marine` | float | cartoon-material.ts:912 `name === 'cartoonBoat' ? 1 : 0` |
| `rockTex` | sampler2D | texture: cartoon-material.ts:905 `rockTex` |

### cartoon-material-static  (src/render/cartoon-material.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `camPos` | vec3 | camera-relative.ts:36 `camPos` |
| `eye` | vec3 | cartoon-material.ts:940 `eye`<br>facade-material.ts:1133 `new Vector3(0, 1e5, 0)` |
| `sunDir` | vec3 | cartoon-material.ts:929 `look.sun`<br>facade-material.ts:1298 `look.sun` |
| `sunColour` | vec3 | cartoon-material.ts:930 `look.sunColour`<br>facade-material.ts:1299 `look.sunColour` |
| `skyColour` | vec3 | cartoon-material.ts:931 `look.skyColour`<br>facade-material.ts:1300 `look.skyColour` |
| `groundColour` | vec3 | cartoon-material.ts:932 `look.groundColour`<br>facade-material.ts:1301 `look.groundColour` |
| `fogColour` | vec3 | cartoon-material.ts:933 `look.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | cartoon-material.ts:934 `look.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `night` | float | cartoon-material.ts:935 `NIGHT`<br>facade-material.ts:1306 `NIGHT` |
| `stone` | float | cartoon-material.ts:908 `name === 'cartoonLandmark' // name === 'cartoonBridge' ? 1 : 0` |
| `flood` | float | cartoon-material.ts:910 `name === 'cartoonLandmark' // name === 'cartoonBridge' // name.s` |
| `marine` | float | cartoon-material.ts:912 `name === 'cartoonBoat' ? 1 : 0` |
| `rockTex` | sampler2D | texture: cartoon-material.ts:905 `rockTex` |

### water-material  (src/render/water-material.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `sunDir` | vec3 | water-material.ts:109 `look.sun`<br>facade-material.ts:1298 `look.sun` |
| `sunColour` | vec3 | water-material.ts:110 `look.sunColour`<br>facade-material.ts:1299 `look.sunColour` |
| `skyColour` | vec3 | water-material.ts:111 `look.skyColour`<br>facade-material.ts:1300 `look.skyColour` |
| `groundColour` | vec3 | water-material.ts:112 `look.groundColour`<br>facade-material.ts:1301 `look.groundColour` |
| `fogColour` | vec3 | water-material.ts:113 `look.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `zenith` | vec3 | water-material.ts:114 `look.zenith`<br>facade-material.ts:1304 `look.zenith` |
| `horizon` | vec3 | water-material.ts:115 `look.horizon`<br>facade-material.ts:1305 `look.horizon` |
| `fogDensity` | float | water-material.ts:116 `look.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `time` | float | water-material.ts:144 `seconds`<br>shadows.ts:369 `0` |
| `eye` | vec3 | water-material.ts:145 `eye`<br>facade-material.ts:1133 `new Vector3(0, 1e5, 0)` |
| `deep` | vec3 | water-material.ts:118 `new Color3(0.07, 0.11, 0.12)` |

### sky  (src/render/sky.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `zenith` | vec3 | sky.ts:204 `DAYLIGHT.zenith`<br>facade-material.ts:1304 `look.zenith` |
| `horizon` | vec3 | sky.ts:205 `DAYLIGHT.horizon`<br>facade-material.ts:1305 `look.horizon` |
| `sunDir` | vec3 | sky.ts:206 `DAYLIGHT.sun`<br>facade-material.ts:1298 `look.sun` |
| `sunColour` | vec3 | sky.ts:207 `DAYLIGHT.sunColour`<br>facade-material.ts:1299 `look.sunColour` |
| `night` | float | sky.ts:203 `DAYLIGHT.fogDensity > 0.004 ? 1 : 0`<br>facade-material.ts:1306 `NIGHT` |
| `time` | float | sky.ts:208 `0`<br>sky.ts:323 `this.t` |
| `cover` | float | sky.ts:211 `cover` |
| `shade` | vec3 | sky.ts:213 `DAYLIGHT.horizon.scale(OVERCAST > 0 ? 0.62 : 0.86)`<br>shadows.ts:167 `softened(HARD_SHADE)` |

### shadows  (src/render/shadows.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `fogDensity` | float | shadows.ts:157 `0.0016`<br>shadows.ts:340 `0.0016` |
| `shade` | vec3 | shadows.ts:167 `softened(HARD_SHADE)`<br>shadows.ts:341 `softened(HARD_SHADE)` |

### shadows-soft  (src/render/shadows.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `fogDensity` | float | shadows.ts:157 `0.0016`<br>shadows.ts:340 `0.0016` |
| `shade` | vec3 | shadows.ts:167 `softened(HARD_SHADE)`<br>shadows.ts:341 `softened(HARD_SHADE)` |

### shadows-leaf  (src/render/shadows.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `fogDensity` | float | shadows.ts:157 `0.0016`<br>shadows.ts:340 `0.0016` |
| `shade` | vec3 | shadows.ts:167 `softened(HARD_SHADE)`<br>shadows.ts:341 `softened(HARD_SHADE)` |
| `leafA` | vec4 | shadows.ts:367 `new Vector4(t.clump, t.gap, t.cover, t.coreEdge)` |
| `leafB` | vec4 | shadows.ts:368 `new Vector4(t.near, t.far, t.farDim, t.sway)` |
| `time` | float | shadows.ts:369 `0`<br>shadows.ts:370 `performance.now() / 1000)` |

### shadows-blob  (src/render/shadows.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `fogDensity` | float | shadows.ts:157 `0.0016`<br>shadows.ts:340 `0.0016` |
| `shade` | vec3 | shadows.ts:167 `softened(HARD_SHADE)`<br>shadows.ts:341 `softened(HARD_SHADE)` |

### water-flow  (src/render/water.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `time` | float | water.ts:212 `performance.now() / 1000`<br>water-material.ts:144 `seconds` |
| `light` | float | water.ts:215 `1 - 0.7 * NIGHT`<br>beach-surf.ts:355 `1 - 0.72 * NIGHT` |
| `fogColour` | vec3 | water.ts:216 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | water.ts:217 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |

### water-pool  (src/render/water.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `time` | float | water.ts:212 `performance.now() / 1000`<br>water-material.ts:144 `seconds` |
| `light` | float | water.ts:215 `1 - 0.7 * NIGHT`<br>beach-surf.ts:355 `1 - 0.72 * NIGHT` |
| `fogColour` | vec3 | water.ts:216 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | water.ts:217 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `cameraPosition` | vec3 | (see note) |
| `sunDir` | vec3 | water.ts:218 `DAYLIGHT.sun`<br>facade-material.ts:1298 `look.sun` |
| `skyTop` | vec3 | water.ts:219 `DAYLIGHT.zenith` |
| `skyLow` | vec3 | water.ts:220 `DAYLIGHT.horizon` |

### water-splash  (src/render/water.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `time` | float | water.ts:212 `performance.now() / 1000`<br>water-material.ts:144 `seconds` |
| `light` | float | water.ts:215 `1 - 0.7 * NIGHT`<br>beach-surf.ts:355 `1 - 0.72 * NIGHT` |
| `fogColour` | vec3 | water.ts:216 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | water.ts:217 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |

### rock-material  (src/render/rock-material.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `greyTex` | sampler2D | texture: (see note) |
| `crackedTex` | sampler2D | texture: (see note) |
| `darkTex` | sampler2D | texture: (see note) |
| `sunDir` | vec3 | rock-material.ts:112 `DAYLIGHT.sun`<br>facade-material.ts:1298 `look.sun` |
| `sunColour` | vec3 | rock-material.ts:113 `DAYLIGHT.sunColour`<br>facade-material.ts:1299 `look.sunColour` |
| `skyColour` | vec3 | rock-material.ts:114 `DAYLIGHT.skyColour`<br>facade-material.ts:1300 `look.skyColour` |
| `groundColour` | vec3 | rock-material.ts:115 `DAYLIGHT.groundColour`<br>facade-material.ts:1301 `look.groundColour` |
| `fogColour` | vec3 | rock-material.ts:116 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | rock-material.ts:117 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |

### far-massing  (src/render/far-massing.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `eye` | vec3 | far-massing.ts:171 `e`<br>facade-material.ts:1133 `new Vector3(0, 1e5, 0)` |
| `zenith` | vec3 | far-massing.ts:176 `DAYLIGHT.zenith`<br>facade-material.ts:1304 `look.zenith` |
| `horizon` | vec3 | far-massing.ts:177 `DAYLIGHT.horizon`<br>facade-material.ts:1305 `look.horizon` |
| `sunDir` | vec3 | far-massing.ts:172 `DAYLIGHT.sun`<br>facade-material.ts:1298 `look.sun` |
| `sunColour` | vec3 | far-massing.ts:173 `DAYLIGHT.sunColour`<br>facade-material.ts:1299 `look.sunColour` |
| `skyColour` | vec3 | far-massing.ts:174 `DAYLIGHT.skyColour`<br>facade-material.ts:1300 `look.skyColour` |
| `fogColour` | vec3 | far-massing.ts:175 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | far-massing.ts:178 `fogIsOff() ? 0 : regionFog() ?? FAR_FOG)  // the city's own air,`<br>facade-material.ts:1303 `look.fogDensity` |
| `hazeMax` | float | far-massing.ts:179 `FAR_HAZE_MAX` |
| `debug` | float | far-massing.ts:183 `DEBUG_RED ? 1 : 0` |
| `ringCentre` | vec2 | far-massing.ts:180 `{ x: this.ringCentre.x, y: this.ringCentre.z } as never` |
| `ringHalf` | float | far-massing.ts:181 `this.ringHalf() + RING_SLACK` |
| `tile` | float | far-massing.ts:182 `this.tile` |

### fountains  (src/render/fountains.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `time` | float | fountains.ts:105 `0`<br>fountains.ts:109 `(performance.now() - t0) / 1000)` |
| `fogColour` | vec3 | fountains.ts:106 `{ r: 0.78, g: 0.83, b: 0.88 } as never`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | fountains.ts:107 `0.0009`<br>facade-material.ts:1303 `look.fogDensity` |

### signs  (src/render/signs.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `signs` | sampler2D | texture: signs.ts:182 `tex` |
| `fogColour` | vec3 | signs.ts:183 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | signs.ts:184 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `ink` | vec3 | signs.ts:185 `this.look.ink` |
| `night` | float | signs.ts:186 `NIGHT`<br>facade-material.ts:1306 `NIGHT` |

### sign-plates  (src/render/sign-plates.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `plate` | sampler2D | texture: sign-plates.ts:324 `tex` |
| `glow` | sampler2D | texture: sign-plates.ts:341 `gt`<br>sign-plates.ts:344 `tex` |
| `sunDir` | vec3 | sign-plates.ts:325 `DAYLIGHT.sun`<br>facade-material.ts:1298 `look.sun` |
| `sunColour` | vec3 | sign-plates.ts:326 `DAYLIGHT.sunColour`<br>facade-material.ts:1299 `look.sunColour` |
| `skyColour` | vec3 | sign-plates.ts:327 `DAYLIGHT.skyColour`<br>facade-material.ts:1300 `look.skyColour` |
| `groundColour` | vec3 | sign-plates.ts:328 `DAYLIGHT.groundColour`<br>facade-material.ts:1301 `look.groundColour` |
| `fogColour` | vec3 | sign-plates.ts:329 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | sign-plates.ts:330 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `night` | float | sign-plates.ts:331 `NIGHT`<br>facade-material.ts:1306 `NIGHT` |
| `hasGlow` | float | sign-plates.ts:342 `1`<br>sign-plates.ts:345 `0` |

### road-signs  (src/render/road-signs.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `faces` | sampler2D | texture: road-signs.ts:162 `tex` |
| `fogColour` | vec3 | road-signs.ts:163 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | road-signs.ts:164 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `night` | float | road-signs.ts:165 `NIGHT`<br>facade-material.ts:1306 `NIGHT` |

### street-mosaics  (src/render/street-mosaics.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `tiles` | sampler2D | texture: street-mosaics.ts:123 `tex` |
| `fogColour` | vec3 | street-mosaics.ts:124 `DAYLIGHT.fogColour`<br>facade-material.ts:1302 `look.fogColour` |
| `fogDensity` | float | street-mosaics.ts:125 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |
| `night` | float | street-mosaics.ts:126 `NIGHT`<br>facade-material.ts:1306 `NIGHT` |

### beach-surf  (src/render/beach-surf.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `time` | float | beach-surf.ts:352 `fixed ?? performance.now() / 1000`<br>water-material.ts:144 `seconds` |
| `light` | float | beach-surf.ts:355 `1 - 0.72 * NIGHT`<br>water.ts:215 `1 - 0.7 * NIGHT` |
| `fogColour` | vec3 | beach-surf.ts:346 `DAYLIGHT.fogColour`<br>beach-surf.ts:356 `DAYLIGHT.fogColour` |
| `fogDensity` | float | beach-surf.ts:347 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |

### rock-spray  (src/render/beach-surf.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `time` | float | beach-surf.ts:352 `fixed ?? performance.now() / 1000`<br>water-material.ts:144 `seconds` |
| `light` | float | beach-surf.ts:355 `1 - 0.72 * NIGHT`<br>water.ts:215 `1 - 0.7 * NIGHT` |
| `fogColour` | vec3 | beach-surf.ts:346 `DAYLIGHT.fogColour`<br>beach-surf.ts:356 `DAYLIGHT.fogColour` |
| `fogDensity` | float | beach-surf.ts:347 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |

### rain  (src/render/rain.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `time` | float | rain.ts:171 `this.t`<br>water-material.ts:144 `seconds` |
| `height` | float | rain.ts:150 `HEIGHT` |
| `fall` | float | rain.ts:151 `FALL` |
| `tint` | vec3 | rain.ts:158 `Color3.Lerp(sky, new Color3(1, 1, 1), 0.35).scale(NIGHT > 0.5 ? ` |

### eiffel-beam  (src/render/paris/eiffel-night.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `eye` | vec3 | paris/eiffel-night.ts:311 `eye`<br>facade-material.ts:1133 `new Vector3(0, 1e5, 0)` |
| `colour` | vec3 | paris/eiffel-night.ts:251 `new Color3(...BEAM_COLOUR)`<br>paris/eiffel-night.ts:256 `new Color3(...SPARKLE_COLOUR)` |
| `gain` | float | paris/eiffel-night.ts:312 `BEAM_GAIN * Math.min(1, NIGHT)`<br>paris/eiffel-night.ts:320 `0.9 * (1 + LAMP_FLASH * Math.max(0, flash) ** LAMP_FLASH_SHARP)` |
| `clip` | vec2 | paris/eiffel-night.ts:252 `new Vector2(...BEAM_CLIP)` |

### eiffel-dot  (src/render/paris/eiffel-night.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `screen` | vec2 | paris/eiffel-night.ts:323 `screen` |
| `time` | float | paris/eiffel-night.ts:324 `this.t`<br>water-material.ts:144 `seconds` |
| `minPx` | float | paris/eiffel-night.ts:254 `SPARKLE_MIN_PX`<br>paris/eiffel-night.ts:258 `LAMP_MIN_PX` |
| `dimFar` | float | paris/eiffel-night.ts:255 `SPARKLE_DIM_FAR`<br>paris/eiffel-night.ts:259 `1` |
| `colour` | vec3 | paris/eiffel-night.ts:251 `new Color3(...BEAM_COLOUR)`<br>paris/eiffel-night.ts:256 `new Color3(...SPARKLE_COLOUR)` |
| `gain` | float | paris/eiffel-night.ts:312 `BEAM_GAIN * Math.min(1, NIGHT)`<br>paris/eiffel-night.ts:320 `0.9 * (1 + LAMP_FLASH * Math.max(0, flash) ** LAMP_FLASH_SHARP)` |

### pathmap  (src/render/pathmap.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|

### pathsoft  (src/render/pathmap.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `alpha` | float | pathmap.ts:83 `alpha` |

### lamp-glow  (src/render/lamp-glow.ts)

| uniform | type | TS sets it to (file:line) |
|---|---|---|
| `night` | float | lamp-glow.ts:95 `NIGHT`<br>facade-material.ts:1306 `NIGHT` |
| `fogDensity` | float | lamp-glow.ts:96 `DAYLIGHT.fogDensity`<br>facade-material.ts:1303 `look.fogDensity` |

## Not yet ported

* In scope but partial: `sky.ts` -- only the dome shader (`DOME_*`); the cloud/bird/plane furniture reuses cartoon-material. `shop-interiors.ts` -- only
  `SHOP_IM_GLSL` (the room mapper); the sheet loader is runtime. `camera-relative.ts` -- as `bjs_vp_rel`. `litter-glsl`/`plaza-glsl`/`grass-glsl`
  are includes and are verified only through facade/road/grass-near.
* Not touched (rest of the list): aircraft, crowd-baked, grade, post, obscura, photo, pbr-fog, depth (grade/post/obscura/photo are post-process passes, not
  material shaders).
* Not done: visual verification against the web build; `mediump` tuning; per-style facade variants (STONE_PAGES/GLASS_LOOKS are uniforms, so one
  shader serves all styles); the `groundLayer` depth-clear emulation; a `-far` stand-in facade variant (same shader, LITTER 0).

## Later modules: semantic doubts and runtime wiring

All compile on the Mobile renderer (check.sh); none has been seen rendering. Shared points first.

* **Vertex colour.** `COLOR` (8-bit, values 0..1) for rock-material, far-massing (a = 0/1 water flag), signs (a = lettering-colour code 0/.2/.45/.7/.9, thresholds
  at .05/.3/.55/.8 so 8 bits are enough), beach-surf + rock-spray (r = fade, g = rock flag), rain (a = per-streak alpha), pathmap/pathsoft. `BJS_COLOR` (CUSTOM0,
  float) for water-flow/pool/splash (g = life in metres, b flag), fountains (r = kind 0..3), eiffel-dot (size in metres), lamp-glow (a = halo half-size in metres).
* **zOffset.** Godot has no polygon offset. signs, sign-plates, street-mosaics, pathmap, pathsoft carry `bjs_pos.z += BJS_ZBIAS * bjs_pos.w` (NDC, reverse-Z, default
  5e-6, `#define BJS_ZBIAS` before the include to tune). It is a constant, not Babylon's slope-scaled factor, and pathmap's per-material offsets (-2/-3/-4) all map to
  the one value: if the live overlay must win over the base overlay, wrap it with a larger define.
* **Textures made on a canvas** (signs, sign-plates, road-signs, street-mosaics) are Babylon DynamicTextures (invertY = true): the runtime must flip them (or flip V).
* **Alpha cut + blend** (sign-plates, fountains, water, beach-surf, rain): `discard` is used as in the TS; sign-plates and water-pool use `depth_draw_always` (the
  TS blended materials write depth), the moving water and surf do not.
* **Additive** (eiffel-beam, eiffel-dot, lamp-glow): the TS adds display-space colour (ONE, ONE); here ALBEDO = `bjs_lin(rgb)` is added by `blend_add` in linear space
  and the output curve brightens it again, so a sum of overlapping lights is not identical to the TS (it is dimmer for faint values). Doubt only if lights stack.
* **Stages that define one name twice** (beach-surf: `breakAt`, `waveHeight`, differing constants in vertex and fragment) are emitted with the fragment copy renamed
  `<name>_fs` (glsl2gd.mjs build()).

| module | semantic doubts | what the runtime must provide |
|---|---|---|
| water-flow/pool/splash | none beyond the above; `time`, `light` (= 1 - 0.7 NIGHT) set per frame; pool alpha is the quad's vertex a (always 1 in the TS) | meshes with UV, CUSTOM0 colour; one material per kind; flow/splash `depth_draw_never` |
| rock-material | triplanar uses `vPos` (TS world) so a node transform other than the root flip changes the texturing; mat3(world) normal | three rock textures (V flipped); `DAYLIGHT` look uniforms every frame |
| far-massing | no `world`: positions are TS world coordinates, so the mesh needs an identity local transform under the root flip; `discard` inside the tile ring; stencil `write, compare_always, 1` stands for func ALWAYS + REPLACE-on-depth-pass; whether Godot also writes it where the depth test fails is unverified | `eye` per frame, `ringCentre`/`ringHalf`/`tile`/`hazeMax`/`debug`; keep stencil bit 1 for the ground (city.ts GROUND_STENCIL) |
| fountains | `p.x += sin(time*7...)` shimmer uses `position` (local), as the TS | `time` per frame; kind 3 = boat wake |
| signs / sign-plates / road-signs / street-mosaics | zbias above; `signs` two-sided variant for `look.cull == false`; sign-plates `discard` at a < 0.02; road-signs `vN` is the raw mesh normal (not rotated by world) | atlas pages bound per material; `night` per frame; sign-plates `hasGlow` and a second texture |
| beach-surf / rock-spray | vertex displacement by `waveHeight(uv.x, uv.y, time)` with float noise via `sin` hash: highp precision of `sin(dot(...)*43758)` differs per GPU, as on the web; `time` may be huge (use a modulo on the CPU like the TS `__surfTime`); `near = smoothstep(6, 30, vDepth)` | strips with uv = (along u, distance d), COLOR (fade, rock flag); `time`, `light` |
| rain | `taper` attribute is carried in CUSTOM0.x (a custom float channel); uv.x holds heights > 1 (needs float UV) | the box mesh with `alwaysSelectAsActiveMesh` (huge AABB), drawn after a depth clear in the TS (rendering group): in Godot the box needs no-depth-test or a render priority; uniforms `time`, `height`, `fall`, `tint` |
| eiffel-beam / eiffel-dot | additive doubt above; the dot vertex uses `projection[1][1]` (cot of half the fov) and `screen` (viewport px), `world[0].xyz` scale | `screen`, `minPx`, `dimFar`, `time`, `colour`, `gain`, `clip`, `eye` per frame |
| pathmap / pathsoft | zbias above; `alpha` uniform (pathsoft) | per-material `alpha` |
| lamp-glow | the previous hand translation used `camPos` + the camera-relative clip; the generated one follows the TS (`viewProjection`, no camPos, `view` rows = the camera's right/up in the TS frame). Same maths, but a plain float32 projection: if tile-scale precision shows shimmering far from the origin, switch it to `bjs_vp_rel` and `camPos` by hand in config | `night`, `fogDensity`; halo quads carry (rgb, a = half-size) in CUSTOM0, UV = corner |
