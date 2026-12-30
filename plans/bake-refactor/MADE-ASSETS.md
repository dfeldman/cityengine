# Files of the game that no step makes

They are pinned as they are: an index of assetmgr holds their hashes (`indexes/asset-index-<index>.json`). The scripts and notes that made them are kept in `bakery/workshop/`, their originals in `bakery/sources/`. State of 29 December 2026.

## Made once: an AI model, a hand or a long render

| Files | Index | How made; originals (source) and recipe | Why no step |
|---|---|---|---|
| `runtime/assets/people/*` | cityengine-people | outfits put on, clothes mended, clips added; style3d-outfits, 100style-walks, cityengine-cast-bakes, cityengine-cast-before; `workshop/clothes-mending`, `workshop/people-clips`, `workshop/from-ml1`, `runtime/tools/people` | the recipe is not whole, and part of it ran on another machine |
| `public/food/*.glb` | cityengine-food | FLUX picture, then Trellis, then Blender; flux-food; `workshop/food` | AI output |
| `public/props/*` | cityengine-props | FLUX, Hunyuan or Trellis, fitted by hand; flux-props, cityengine-props-fitted; `workshop/props`, `runtime/tools/stones.py` | AI output, choices by eye. Only its last part, `pack.py`, could be a step |
| `runtime/assets/cars/cars.bin`, `skin_*.webp` | cityengine-cars | two bought packs, cut and painted; sketchfab-passenger-cars, sketchfab-civil-service-cars, comrade1280-cars-unpacked; `workshop/cars`, `runtime/tools/cars` | corrected by hand between the programs |
| `runtime/assets/greens/*` | cityengine-greens | Blender; polyhaven-plants; `workshop/greens`, `runtime/tools/greens-bake.py` | not tried: Blender is no program of the runner yet |
| `public/shop-interiors/*` | cityengine-shop-rooms | Blender Cycles, then toned; cityengine-shop-room-renders; `workshop/rooms`, `tools/shop-interiors` | long render |
| `public/traced/lib/*` | cityengine-surfaces | scans by Poly Haven and ambientCG, `runtime/tools/materials-bake.py` | the raw scans are not here. A step as soon as they are fetched and pinned |
| `kits/assetkit/public/img2glb/**` before `statues-webp` | assetkit-models-paris, assetkit-models-sf (in the kit) | photograph, then Hunyuan (img2glb); commons-statue-photos, commons-statue-photos-paris, statue-photos-guided; `workshop/statues` | AI output |
| statues of our own (in part from second photographs) | cityengine-statues-own | cityengine-statues-made, statue-shapes-raw; `workshop/statues` | AI output, trimmed by hand |
| the generic statues | cityengine-statues-own | flux-generic-statues, hunyuan-generic-statues-raw, cityengine-generic-statues-made; `workshop/generic-statues` | AI output. The list of where they stand (`runtime/tools/generic-statues.py`) could be a step |
| `public/models/common/*.glb` (animals) | streetrunner | Tripo, then clips in Blender; tripo-animals; `workshop/tripo`, `tools/animals` | AI output |
| plants, trees, rocks | cityengine-nature-copies; assetkit-plants, -trees, -rocks (in the kit) | generators of the asset kit | another repository; the game's copies differ in the paths of their pictures |
| `runtime/assets/bridges/masks.bin` | cityengine-statues-own | carved heads; statue-shapes-raw; `workshop/statues`, `runtime/tools/masks-bin.py` | AI output, placed by hand |
| splash pictures, `og.jpg`, trailer | cityengine-splash | stills of the game; cityengine-trailer-stills; `workshop/trailer` | made by riding, chosen by eye |
| `runtime/engine/shaders/variants/*` | in git | written down while the game runs | what the renderer asks for is known only then. The input of the steps for the shaders (`bake shared-shaders`) |

## Could be steps, and are not yet

| Files | Script | What is missing |
|---|---|---|
| `runtime/assets/signs/glyphs.*` | `runtime/tools/sign-glyphs.mjs` | step `sign-letters` stands, in no recipe: one sign, the shell in a shop's name, is in no pinned font. Pin an emoji font. (`glyphs-lm.*` is made: step `landmark-letters`, `bake shared`) |
| `public/affiches/{paris,sf}.webp` | `tools/affiches/render.ts` | step `posters` stands, in no recipe: Cochin, Herculanum and Party LET must be pinned in `macos-fonts/drawn` and named in the step. Tried outside the clean room with them: the same pictures and fonts, some lines break elsewhere (1 % of the pixels) |
| `runtime/assets/signs/letters3d.bin`, `ext-*.bin` | `runtime/tools/letters-bake.py`, `tools/signgen/gen.py`, `runtime/tools/sign-extruded.mjs` | Blender as a program |
| `near.webp` | `tools/shop-interiors/near.py` | the same |
| lists of cemeteries, flag poles, vases, fountains | `tools/cemeteries.ts`, `flags.ts`, `versailles-*.ts` | not looked at; their inputs were not traced |

## Made by steps now

| Files | Recipe | What to know |
|---|---|---|
| `runtime/build/texweb/**` | `bake shared-textures` (steps `web-textures`, `surface-textures`) | a picture's texture is named by its content and found through `index.txt`; the game reads it since 29 December 2026 (publish it in the same go as the pictures). The parameter `names: asked` still gives the names of before. Surfaces keep their names; 10 of 16 differ from those of before in up to 103 bytes, because the runner compiles without fused sums |
| `runtime/build/shaders/**` | `bake shared-shaders` (steps `shader-texts`, `shader-programs`, `shaders`, `metal-libs`) | the same names and contents. `lite_shaders.py` has two results, by Python's hash seed: they differ in two shaders. The runner fixes the seed |
| `runtime/assets/signs/glyphs-lm.*` | `bake shared` (step `landmark-letters`) | Chinese from Noto Sans SC, not PingFang. Not approved yet: `use` leaves it out |
| `kits/assetkit/public/img2glb/webp/**`, `runtime/assets/statue-models-{paris,sf}.json` | `bake shared` (steps `statues-webp`, `statue-models`) | the 9 statues trimmed by hand or made anew come unchanged from cityengine-statues-own; the recipe lists them with the reason (`corrected`). A statue corrected by hand from now on needs a line there. `use` writes into the kit only with `--through-links` |

Tables turned into C++ (`runtime/tools/gen-*.ts`, `runtime/shaders/tools/glsl2gd.mjs`) are source code in git, and their generators are frozen.
