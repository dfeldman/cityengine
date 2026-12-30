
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
