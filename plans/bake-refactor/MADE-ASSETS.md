# Files of the game that no step makes

They are pinned as they are: an index of assetmgr holds their hashes (`indexes/asset-index-<index>.json`). The scripts and notes that made them are kept in `bakery/workshop/`, their originals in `bakery/sources/`. State of 29 December 2026.

## Made once: an AI model, a hand or a long render

| Files | Index | How made; originals (source) and recipe | Why no step |
|---|---|---|---|
| `port/assets/people/*` | cityengine-people | outfits put on, clothes mended, clips added; style3d-outfits, 100style-walks, cityengine-cast-bakes, cityengine-cast-before; `workshop/clothes-mending`, `workshop/people-clips`, `workshop/from-ml1`, `port/tools/people` | the recipe is not whole, and part of it ran on another machine |
| `public/food/*.glb` | cityengine-food | FLUX picture, then Trellis, then Blender; flux-food; `workshop/food` | AI output |
| `public/props/*` | cityengine-props | FLUX, Hunyuan or Trellis, fitted by hand; flux-props, cityengine-props-fitted; `workshop/props`, `port/tools/stones.py` | AI output, choices by eye. Only its last part, `pack.py`, could be a step |
| `port/assets/cars/cars.bin`, `skin_*.webp` | cityengine-cars | two bought packs, cut and painted; sketchfab-passenger-cars, sketchfab-civil-service-cars, comrade1280-cars-unpacked; `workshop/cars`, `port/tools/cars` | corrected by hand between the programs |
| `port/assets/greens/*` | cityengine-greens | Blender; polyhaven-plants; `workshop/greens`, `port/tools/greens-bake.py` | not tried: Blender is no program of the runner yet |
| `public/shop-interiors/*` | cityengine-shop-rooms | Blender Cycles, then toned; cityengine-shop-room-renders; `workshop/rooms`, `tools/shop-interiors` | long render |
| `public/traced/lib/*` | cityengine-surfaces | scans by Poly Haven and ambientCG, `port/tools/materials-bake.py` | the raw scans are not here. A step as soon as they are fetched and pinned |
| `kits/assetkit/public/img2glb/**` before `statues-webp` | assetkit-models-paris, assetkit-models-sf (in the kit) | photograph, then Hunyuan (img2glb); commons-statue-photos, commons-statue-photos-paris, statue-photos-guided; `workshop/statues` | AI output |
| statues of our own (in part from second photographs) | cityengine-statues-own | cityengine-statues-made, statue-shapes-raw; `workshop/statues` | AI output, trimmed by hand |
| the generic statues | cityengine-statues-own | flux-generic-statues, hunyuan-generic-statues-raw, cityengine-generic-statues-made; `workshop/generic-statues` | AI output. The list of where they stand (`port/tools/generic-statues.py`) could be a step |
| `public/models/common/*.glb` (animals) | streetrunner | Tripo, then clips in Blender; tripo-animals; `workshop/tripo`, `tools/animals` | AI output |
| plants, trees, rocks | cityengine-nature-copies; assetkit-plants, -trees, -rocks (in the kit) | generators of the asset kit | another repository; the game's copies differ in the paths of their pictures |
| `port/assets/bridges/masks.bin` | cityengine-statues-own | carved heads; statue-shapes-raw; `workshop/statues`, `port/tools/masks-bin.py` | AI output, placed by hand |
| splash pictures, `og.jpg`, trailer | cityengine-splash | stills of the game; cityengine-trailer-stills; `workshop/trailer` | made by riding, chosen by eye |
| `port/engine/shaders/variants/*` | in git | written down while the game runs | what the renderer asks for is known only then. The input of a later step for the shaders |

## Could be steps, and are not yet

| Files | Script | What is missing |
|---|---|---|
| `port/assets/signs/glyphs.*`, `glyphs-lm.*` | `port/tools/sign-glyphs.mjs`, `sign-glyphs-lm.mjs` | steps `sign-letters` and `landmark-letters` stand, in no recipe. All but the Chinese signs and about 20 others equal today's; those come from no font of the input (see the note in the step) |
| `public/affiches/{paris,sf}.webp` | `tools/affiches/render.ts` | its fonts are pinned (`macos-fonts/drawn`); its page is HTML, so `lib/drawn.mjs` must also replace the general font names in what `setContent` gets |
| `port/assets/signs/letters3d.bin`, `ext-*.bin` | `port/tools/letters-bake.py`, `tools/signgen/gen.py`, `port/tools/sign-extruded.mjs` | Blender as a program |
| `near.webp` | `tools/shop-interiors/near.py` | the same |
| `port/build/texweb/**` | `port/engine/tools/tex-pack.py`, `surf-pack.sh` | names by content; the pictures of the rooms were left by a ride, no script makes them |
| `port/build/shaders/**` | `port/engine/tools/bake_shaders.py`, `lite_shaders.py`, `metal_libs.py` | sokol-shdc as a program |
| lists of cemeteries, flag poles, vases, fountains | `tools/cemeteries.ts`, `flags.ts`, `versailles-*.ts` | not looked at; their inputs were not traced |

Tables turned into C++ (`port/tools/gen-*.ts`, `port/shaders/tools/glsl2gd.mjs`) are source code in git, and their generators are frozen.
