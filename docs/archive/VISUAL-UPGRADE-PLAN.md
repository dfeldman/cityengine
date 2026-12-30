# Visual upgrade plan: Paris and SF (2026-11-27)

Owner's request: *"Research what we have now and the real appearance of both Paris and SF. Determine how we can best
make significant visual improvements without costing too much in performance with changes to textures, shaders and
models."*

Evidence: `docs/shots/visual-plan/` holds the medres chase-camera shots taken for this, using `tools/ride-shot.ts`
and the dev build as of today:
`p-haussmann` (48.8738, 2.3300), `p-quai` (48.8585, 2.3430), `p-high` (the same alley, high view), `sf-mission`
(37.7605, −122.4215), `sf-mission-nofog`, `sf-fidi` (37.7905, −122.4005), `trees-ab` (fog on | off).

Where the comparisons with the real cities come from: **domain knowledge, not photographs.** No photos were
read for this pass. The photo pipeline already exists (`tools/panoramax.py`, docs/RESTYLE-WITH-PANORAMAX.md,
docs/APPEARANCE-RESEARCH.md §6, §9–10). Use it to check each item below before building it.

## The cost rule this plan follows

From docs/PERFORMANCE.md:

- **The desktop frame is CPU-bound by mesh count**: about 6.5 µs per active mesh, about 1,360 meshes. A new mesh
  costs CPU every frame, so new geometry must be merged into tiles or thin-instanced.
- **Fragment arithmetic is effectively free.** Facade detail, window dressing, road detail and grass levels all
  measured within noise. The facade pass is bound by geometry, not by fill.
- **Texture memory matters only on the phone tiers.** Phones have `textureCaps`, and facades are capped at 1024
  on the Low tier.
- Not yet measured: the AO blur and sample settings since the retune.

So the ranking is: **shader tricks first, textures second, meshes last** (and only if merged).
Each item below is tagged with its cost axis and the measurement it needs before it ships:
`node tools/perf/profile-frame.mjs --only=<prefix> --gpu`.

## What the shots show

| shot | what reads as fake |
|---|---|
| p-haussmann | Ground floors are long flat **navy panels**: closed metal shutters, or a shopfront page tinted solid. The street is a canyon of saturated blue blocks. In reality a Haussmann ground floor is glazed shops in dark painted wood, with awnings and lit interiors. Windows above are painted on, with no depth. |
| p-quai | Large **untextured grey asphalt and pavement planes**. The building on the left is a flat grey-green box. The far skyline and sky are good. |
| p-high | **Mansards are plain flat grey**, with no zinc standing seams, slate courses, chimney-stack rhythm or flashing. Roofs are most of the view from any height. |
| sf-mission | **Glass reads as bright-blue paint** (the building on the right). The centre-line yellow is neon. Sidewalks are flat. Trees are paler than everything else (see item 1). |
| sf-fidi | Towers read as **block models**: dark slot windows on a flat wall, and a teal curtain wall with no reflection variation. There is no strong sun and shade contrast between towers. |

Real-world references, at a glance:

- **Paris**: warm cream Lutetian limestone, blue-grey zinc mansards with ochre chimney pots, black wrought iron on
  the 2nd and 5th floors, softer and hazier light (48.9°N, so a lower sun), wide grey asphalt pavements with granite
  kerbs, and big plane trees.
- **SF**: hard, high-contrast Pacific light under a deep-blue sky, or a flat white marine layer. Pastel painted
  wood Victorians and white or cream stucco. Pale scored concrete sidewalks on a ~1.5 m grid. Reflective downtown
  glass that mirrors its neighbours.

## Item 1. Trees washed out, hedges saturated (owner, 2026-11-27): FOG IN LINEAR LIGHT

**Measured.** Same view, fog on and off (`trees-ab.png`). On the green pixels of the near trees, mean saturation
is **0.52 with fog and 0.64 without**, and mean luminance is 31 vs 25. The buildings barely change.

Why: trees and avatars are the only glTF PBR materials. They take **Babylon's own fog** (game.ts:520,
`PBR_FOG = 0.25`), which PBR mixes **in linear light before gamma**. Every hand-written shader, including the hedges
(`garden.ts`, cartoon `surfaceTag('clipped')`), mixes fog **in gamma space**. In linear space a small share of pale
fog lifts a dark leaf colour a lot: leaf albedo is about sRGB (36, 61, 15). The tree also takes the fog colour as a
linear value, so its haze is paler than the city's. Quartering the density (the 2026-10-02 fix) fixed distant
hills, not this.

A second, smaller suspect: the `foliage` HemisphericLight is `skyColour × 1.5` (blue-grey) with Babylon's default
**white specular** (vegetation.ts:825). That is a grey sheen across a 0.75-rough canopy. Set `sky.specular` to black
and compare.

Fix, cheapest first:

1. A `MaterialPluginBase` on the tree and avatar PBR that turns Babylon fog off and applies the shaders' own fog
   (`1 − exp(−depth·fogDensity)`, the same `fogColour`) **after** the gamma conversion. Then `PBR_FOG` can go.
   Cost: arithmetic only.
2. If a plugin is awkward: fog the trees with `fogColour^2.2`, and give them their own lower near-field density
   (a fog start). Cheaper to write, only partly right.
3. Hedges: once trees match, decide whether the clipped-hedge tint is too saturated against the real ones, which
   are dark, slightly blue-green yew or box. That is a tint constant, not a global grade change.

## Item 2. A light and air look per city (shader constants only; highest value for the cost)

Both cities share one `LOOKS` table (facade-material.ts): the same sun direction, sky, fog and grade. They should not:

| | Paris | SF |
|---|---|---|
| sun elevation (summer afternoon) | lower (48.9°N) | higher (37.8°N) |
| sun colour | slightly warmer and softer | whiter, harder |
| sky ambient | paler, hazier, higher | deeper blue, lower (stronger shade contrast) |
| fog | warm grey haze, moderate | cool white marine layer when present; crisp when clear |
| grade | a touch lower contrast | higher contrast, more vibrance in the sky only |

Do it as `LOOKS[city][time]`, chosen in `setTimeOfDay`. It costs nothing at runtime, and the shadow bake
already uses DAYLIGHT.sun. Tunables: one table. Check it on four shots per city with `tools/fx-shots.ts`.

## Item 3. Glass that reflects something (shader; the biggest change downtown)

There are two problems: glass reads as tinted paint (`coatColour`, `GLASS_SKY_MIX`), and it only ever reflects the
two-colour sky gradient (`skyAt`). Fixes, in order:

1. **A fake-city reflection band in `skyAt`.** Below about 15° elevation, mix in a procedural skyline: a noise
   silhouette of building masses in the horizon colour darkened, with a few lit rows at night. This breaks the
   "uniform teal panel" in sf-fidi and on La Défense. Arithmetic only.
2. **Per-panel normal jitter** on curtain walls (a hash per panel): real glazing is never coplanar, so adjacent
   panels reflect different parts of the sky. That one effect is most of what makes glass read as glass.
3. **Interior mapping** for office floors (FACADE_DETAIL 2): ray-box into a room per window cell, with a ceiling,
   a back wall and a floor in the cell's random tint, and ceiling lights at night. It is the standard cheap trick,
   and it replaces dark slots with depth in every downtown street. Arithmetic plus about one fetch.
4. Pull the coat colours toward grey-green and drop `GLASS_SKY_GAIN` for blue reflective. Retune per material,
   not with the global grade (the owner has asked twice for *more* vibrance).

## Item 4. Window depth (shader parallax, no geometry)

An atlas window is a known rectangle in its cell (`wf`). Offset the glass and frame lookup by
`view.xz·depth/view.n`, and paint the exposed reveal side in the wall colour, shaded. That gives an analytic
box-parallax recess: 15–25 cm for Haussmann, about 10 cm for SF sash windows. Fade it out by `F_NEAR`. This is
what turns "painted windows" into a wall with thickness, at no mesh cost. Tunables: `W_RECESS_HAUSSMANN`,
`W_RECESS_SASH` and so on, per style.

## Item 5. Roofs as their own surface (shader; the skyline from every high view)

Roofs sample the wall page at a 2.4 m tile (roofs.ts:319) and render flat grey. Give roof triangles a kind code
and draw them procedurally:

- **zinc**: standing seams every 0.5 m down the slope, a slight sheen, and a lighter patina near the ridge
- **slate**: offset courses
- **clay tile** (SF Mission and Mediterranean stucco): barrel rows, with an orange-red variation per tile
- **flat**: tar and gravel, with lighter membrane patches and HVAC-coloured blocks (via noise)

Plus a darker gutter line at the eave. Arithmetic only. The chimney stacks already exist. If chimney pots are
missing, add them to the merged roof mesh (no new meshes).

## Item 6. Pavements and plazas (shader, in the road material)

The large grey planes in p-quai and sf-mission are the commonest untextured surface on screen.

- **SF**: scored concrete slabs on a ~1.5 m grid (aligned to the kerb, which the road vertex data already gives),
  per-slab tone and stain variation, and a darker expansion joint.
- **Paris**: fine-aggregate asphalt with a slight warm cast, granite kerb stones in 1 m blocks, and darker tree-pit
  grilles (cast-iron rings) where street trees stand.

Same method as the road markings: distance-across in the vertex, joints in the shader.

## Item 7. Ground floors (Paris shopfronts first)

p-haussmann's navy panels need a decision before any work. **Check first**: are they closed shutters
(`rideau métallique`) chosen deliberately, or a shopfront page tinted solid? `facade.ts` has no "shutter" term, so
it is probably the tint mask on the shopfront cell taking the dark palette colour. Either way the fix is in the
atlas and tint: a glazed shopfront with a dark painted frame (oxblood, bottle green, black, navy) and a fascia band
with a sign, the tint limited to the frame and not the glass, and the glass using the window-dressing backing (a lit
interior). Texture work in `tools/facadegen/paint.py`, plus one mask rule.

## Item 8. Smaller per-material colour fixes

- The SF centre-line yellow is neon. Real paint is a dusty amber (about sRGB 225, 180, 40) and wears off at
  wheel tracks. Change the colour constant in road-material.ts; the wheel polish already exists.
- Glass blue: see item 3.4.
- Tree bark (sf-mission): the plane-tree bark is too pale and large-scale. Check the GLB's bark tiling once item 1
  lands, because fog was lifting it too.

## Textures (the second lever)

- Wall pages are 512² and the atlas is 2048×5376 (PNG). Going to **1024² wall pages as KTX2** (`render/ktx2.ts`
  already decodes) would cost the same or less GPU memory than today's decoded PNGs and sharpen everything within
  10 m. Phones keep their caps.
- Set `anisotropicFilteringLevel = 8–16` on the wall, atlas and road pages on the High tier (Babylon's default is
  4; only affiches set 8). The road and pavements at a grazing angle are the main gain. Effectively free on desktop.

## Models (last, and only merged)

Nothing in the shots needs a new mesh type. Wires, poles, chimneys and furniture all exist. If one is added later,
it must merge into the tile mesh or thin-instance, per the 6.5 µs-per-mesh rule.

## Suggested order

1. Tree fog (item 1): a measured bug, one plugin.
2. A look per city (item 2): one table.
3. Roofs (item 5) and pavements (item 6): pure shader, large on-screen area.
4. Glass (item 3) and window parallax (item 4): the biggest downtown change. Measure FACADE_DETAIL 2 on GPU before
   and after.
5. Shopfronts (item 7): after checking the photos.
6. Texture resolution and anisotropy: measure memory on the phone tier.

## Status, 2026-11-27 (end of first pass; nothing committed yet)

Shots for every item are in `docs/shots/visual-plan/` (prefixes a- to f-). Typecheck is clean. No shader errors in
either city.

| item | state | where / knobs |
|---|---|---|
| 1 tree fog | done: near-tree saturation 0.56 → 0.68 (0.71 with fog off) | `render/pbr-fog.ts` `GAMMA_FOG_SCALE`, `?pbrfog=0`; foliage light has black specular |
| 2 city looks | done, day only (SF sun 58°, Paris 44°) | `render/city-looks.ts` `CITY_LOOKS`, `?nocitylook=1` |
| 3 glass | done: skyline band, pane jitter, tint retune, interior rooms (rooms subtle) | `SK_*`, `G_JITTER*`, `G_TINT_SAT`, `IM_*` in facade-material.ts |
| 4 window depth | done | `W_RECESS_*`, `W_REVEAL_SHADE` |
| 5 roofs | done: zinc, slate, tile, flat finishes (a kind-offset bug fixed) | `ROOF_*`; SF clay tile not yet seen in a shot |
| 6 pavements | done: SF slabs, Paris asphalt and granite kerb; kerb band covered at junction hulls | road-material.ts `PV`, `?roads=` |
| 6b plazas | done: Paris slabs and setts, SF concrete panels; type chosen by seed, not tag (a re-bake with `surface=` would fix that) | `render/plaza-glsl.ts` `PZ`, city.ts `PLAZA_*`, `?plazatype=` |
| 7 shopfronts | Grands Magasins vitrines, lit generic shop panes; frames still cream, some streaking at grazing angles | `VT_*` (batch3/grands.ts), `SHOP_*` |
| 8 centre line | toned down | city.ts `YELLOW` |
| textures | anisotropy 16 on High; KTX2 copies made (GPU 4× less) but **off** until published to the bucket; 1024 walls need draw.py scale work | `render/aniso.ts`; `render/facade-ktx2.ts` `FACADE_KTX2_DEFAULT` |

Not measured: GPU cost of the new facade, plaza and pavement code. profile-frame needs a `vite preview` on :5201.
Follow-ups: the plaza slab tone contrast is a bit strong (`PZ`); dark wood shopfront frames; seams where a square
is split across tiles; the rider torso sometimes missing in Paris shots (avatar load timing, not from this work).
