# Today, part 4: what the C++ game reads that a script makes (city tiles left out)

Read-only survey of `/Users/dfeldman/cityengine/.claude/worktrees/port-traced` at HEAD 0d2af041. I ran no generator, only `files.py sizes` and hashing.

**Main findings**
1. `port/data/files/*.json` already lists every file the game may read (`files.py check` enforces it). It is the right output contract for these steps.
2. About 217 MB (978 files) of tracked binaries are game files. About 202 MB are docs pictures, 45 MB are neither.
3. **Most raw inputs are in no index and not in git.** They sit in git-ignored `port/build/`, `~/Downloads` or on ml1. Pin these before anything else.
4. Two input sets were not found here: the raw scans for the ground surfaces and the renders of the shop rooms. The civil-vehicles car pack is gone from `~/Downloads`; only its unpacked form remains.
5. Different contents can get the same name in three places (question 2).

## Products
Git = output tracked. Det = looks deterministic from reading the script (not tested): y, n, or "ver" = depends on the version of Blender, browser, encoder or fonts. PB = `port/build`, T = `port/tools`. **PIN** = cannot be remade from what I found. Readers are the `by` entries of the declarations.

### Shared pictures and models
| Product (count, MB) | Git | Script | Inputs, and where they are | Needs | Det | Reader |
|---|---|---|---|---|---|---|
| `public/traced/lib/m*_{c,n,a}.jpg` (174, 59.3), `layers.txt`, `shaders/materials.gdshaderinc` | y | T/materials-bake.py | list `T/materials.txt` in git; raw Poly Haven/ambientCG scans **not found here**, no fetch script seen. **PIN** (refetchable by name) | numpy, scipy, PIL | y | materials.inl |
| `public/traced/m8..m15` (16, 2.3) | y | T/lawn-bake.py, louvre-bake.py | none, seeded | numpy, PIL | y | materials.inl |
| `public/facades/atlas.png`, `walls/` (49, 10.6) | n; index streetrunner | tools/facadegen/paint.py | none, seeded | PIL | y | city_port.cpp |
| `public/roads` (9, 2.8), `public/palms` (13, 1.0) | n; streetrunner | tools/roadgen, palmgen `paint.py` | none | PIL | y | ground_port.h, veg_port.h |
| `geo/facade_openings.hpp`, `facade-openings.gdshaderinc` | y | T/facade-openings.py | the atlas | PIL | y | compiled in |
| `public/murals` (100, 12.8) | y | T/murals-gen.py (FLUX), murals-pack.py | PB/murals, 229 MB, **ignored, no index** | PIL | pack ver, FLUX no | ground_port.h |
| `cars/sides-{en,fr}.webp` (2, 1.2) | n; index cityengine-trucks | T/truck-sides.py | PB/truck-sides, 31 MB, ignored | PIL | ver | cars_real.h |
| `cars/cars.bin`, `skin_*.webp` (25, 5.5) | y | T/cars/: cars_unpack.py, bake_cars.cpp, pack.py, fix_suv.py | passenger pack in ~/Downloads; **civil pack gone**; PB/cars/raw, 65 MB, ignored | C++, PIL | y / ver | cars_real.h |
| `people/cast.bin`, `p*_{c,a}.jpg` (128, 28.5) | y | T/people/: bake-ml1.sh, dress-bake.cpp, people-bake.cpp; then **ignored** scripts in PB/live/clothes-tools (mend) and people-tools (addclips) | 38 outfits in ~/Downloads (all present); 100STYLE in research/teststreet; avatarkit | ml1, C++ | unsure; **recipe incomplete, treat as PIN** | cast_port.cpp |
| avatarkit body, clothes, pictures (1,345, 149) | other repo; indexes avatarkit-* (all but `mhbase.json`) | avatarkit | - | - | - | assets.hpp, crowd_bake.cpp |
| Zoo `public/models/common/*.glb` (13, 13.5) | n; streetrunner | tools/animals/pack.ts, *-clips.py | `~/cityengine/animal_experiments`, ignored, no index | Blender, sharp | ver | zoo_port.cpp |
| `public/food` (48 GLB read, 9.5) | y | **ignored** PB/live/food/*.py; index by T/food-index.py | FLUX + Trellis. **PIN** | Blender | n | food_port.h |
| `public/props` (113 GLB + 317 jpg, 8.1) | y | **ignored** PB/live/props/pack.py; T/stones.py adds 8 stones afterwards | FLUX + Hunyuan/Trellis; partly on ml1. **PIN** | numpy | pack y | veg_port.h, props.hpp |
| `greens/*` (4, 12.6) | y | T/greens-bake.py | PB/live/ph, 125 MB, Poly Haven, ignored | Blender | ver | greens.hpp, furniture_port.cpp |
| Statues, both cities (1,811, 482) | n | assetkit img2glb, then PB/statues-recipe or T/ktx2webp.mjs | 262 are in indexes by hash; **1,549 are not**, mostly WebP copies of indexed KTX2 GLBs | sharp, Basis transcoder | shrink ver, AI n | statues_port.cpp |
| `statue-models-{paris,sf}.json` | y | T/statue-index.py | assetkit indexes (uncommitted edits there) | - | y | statues_port.cpp |
| Plants, rocks, autumn trees (1,161, 145) | n | assetkit plantgen, rockgen, deciduousgen | index holds **other bytes**: import rewrites texture paths | Blender | seeded | veg_port.h |
| Tree textures (47, 39) | n; indexed | assetkit, tools/sftrees/pages.py | Poly Haven, assetkit cache | PIL | y | veg_port.h |
| Tree species files and libraries (~46) | sftrees yes, assetkit's in its own git | library.py | table in code | - | y | veg_gen.cpp |
| `bridges/masks.bin` (0.1) | y | T/masks-bin.py | PB/statues-recipe/heads.json, ignored | Blender upstream | pack y | bridge_masks_file.hpp |

### Lettering, signs, posters, rooms, sound
| Product (count, MB) | Git | Script | Inputs | Needs | Det | Reader |
|---|---|---|---|---|---|---|
| `glyphs.*`, `glyphs-lm.*` | y | T/sign-glyphs.mjs, sign-glyphs-lm.mjs | `src/render/*.ts`, **fonts of the Mac's browser** | playwright, esbuild | ver | signs_port |
| `flags/atlas.png`, `litter/*`, `mosaics/*`, `metrosign.png`, `roadsigns/*` (~1.5) | y | T/flags-atlas, litter-bake, mosaics-atlas, metrosign-atlas, road-signs-atlas `.mjs` | `src/render/*.ts`; road signs: assetkit/signkit | same | ver | flags_port, ride_port, mosaics_port, ground_port, road_signs_port |
| `glyphs-shop.*` | y | T/sign-fonts.py | PB/poi-src/fonts (22 free fonts, ignored) | PIL | y | signs_port |
| `scripts.*` | y | T/sign-scripts.py | OSM exports, `assets/poi`, PB/live/fonts (ignored) | osmium, PIL + raqm | y | sign_scripts.hpp |
| `boards-{en,fr}.png` | y | T/chalk-boards.py | same free fonts | PIL | y | goods_port.cpp |
| `letters3d.bin` | y | T/letters-bake.py ("seconds") | **macOS system fonts** | Blender | ver | letters3d_file.hpp |
| `ext-*.bin` (2, 2.0) | y | tools/signgen/gen.py, T/sign-extruded.mjs | `signs.json`; Mac fonts; galeries-lafayette.glb is in no index | Blender | ver | signs_port.cpp |
| `near.webp` | y | tools/shop-interiors/near.py | own models in code | Blender | ver | signs_port.h |
| Posters `affiches/{paris,sf}.webp` (5.7) | y | tools/affiches/render.ts | `src/city/affiches/*.json` in git; Mac fonts; optional FLUX photo folder (not traced) | playwright, sharp | ver | ground_port.h |
| Kiosk covers (4, 3.2) | y | T/kiosk/covers.py, covers_sf.py (FLUX ~15 min) | pictures in PB/live/kiosk{,2}/out, 90 MB, ignored | PIL | ver | ground_port.h |
| Shop rooms (12, 40.2), `shop_rooms.hpp`, `shop_room_look.hpp` | y | tools/shop-interiors/: make.sh, pack.py, look.py; `-web` sheets not traced | models in git; **renders not found here** | Blender Cycles, hours likely (my guess) | render ver | shop_interiors_port.h |
| Sound banks (3, 7.6) | y | T/sound-bank.py | data/sound, 2.4 GB, ignored; **all 246 indexed with licence** (cityengine-sounds) | ffmpeg + libvorbis, ml1 | ver | sound_bank.hpp |
| `ui/food.png`, `food_index.hpp` | y | T/ui-food.py | Noto Emoji at a fixed commit | network, PIL | y | compiled in |
| Splash (8), trailer (22.6), og.jpg | y / n / n | trailer: T/trailer.mjs; others not found. **PIN** | screenshots | game, ffmpeg | n | the page |

### Per city (depend on tiles or OSM; run after your colleague's part)
| Product | Git | Script | Inputs | Needs, time |
|---|---|---|---|---|
| `poi/<city>.bin` (3.3 MB) | y | T/poi-bake.py, then T/poi/build.py | tiles, OSM pbf, Overture, BDCOM, DataSF, INSEE; raw files in PB/poi, PB/poi-src, ignored | duckdb, osmium; fetch ~10 min |
| `poi/<city>-use.bin` (1.1) | y | T/building-use.py | tiles, OSM pbf | osmium |
| `ad-plan-<city>.bin` (0.5) | y | T/ad-plan.sh, C++ | tiles, geo, posters list | builder machine |
| `places/foot-low.json` | y | T/foot-low.sh, C++ | tiles, `bridges-sf.txt` | builder, ~2 min |
| `upper/paris-centre.bin` | y | T/upper/make.sh, C++ + Python | tiles, IGN lidar | builder |
| `land/<city>.txt` | y | T/land/: extract.sh, run.sh, C++ | OSM, tiles | ml1, osmium |
| `geo/town_heat.hpp` | y | T/town-heat.py | SF tiles. **A bake result compiled into code** | - |
| Generic statues and fountains lists | y | T/generic-statues.py | tiles, PB/live/genstat (ignored) | - |
| `courts`, `setts`, `building-labels`, `zoo-herds` keepOut | y | T/extra-courts, setts-data, building-labels, zoo-keepouts `.py` | OSM, `src/city/paris-looks.json` | osmium |
| Cemeteries, flag poles, vases, fountains | y | tools/cemeteries.ts, flags.ts, versailles-vases.ts, versailles-fountains.py | OSM and others, not traced | - |

### Shaders, web textures, tables turned into C++
| Product | Git | Script | Notes |
|---|---|---|---|
| `PB/shaders/*.json`, `.libs`, web split (465 MB program, 192 MB web) | n | port/engine/tools/bake_shaders.py, lite_shaders.py, metal_libs.py | sokol-shdc, clang. Input `engine/shaders/variants/` is **collected by running the game** (SF sweep ~10 min); new variants are untracked now |
| `PB/texweb/{astc,bc}` (2,456, 1,025 MB) | n | tex-pack.py, surf-pack.sh | runs on builder; **room textures are left over from a ride** (`ENGINE_PUT_TEX=1`), no script makes them |
| Bird, critter, dog presets | y | T/gen-{bird,critter,dog}-presets.ts | assetkit birdkit, critterkit, dogkit |
| Landmark tables (~13 `.hpp`) | y | T/gen-*.ts | `src/` TypeScript |
| ~30 `.gdshaderinc` | y | port/shaders/tools/glsl2gd.mjs | `src/render` |

The game reads no KTX2: it reads WebP/PNG/JPG and packs ASTC/BC itself or takes texweb files.

## 1. Binaries tracked at HEAD
| Group | Files | MB |
|---|---|---|
| **Read by the C++ game, packs or splash page** | 978 | ~217 |
| - `public/traced` jpg | 190 | 61.6 |
| - `public/shop-interiors` webp | 12 | 40.2 |
| - `port/assets/people` bin + jpg | 128 | 28.5 |
| - `port/assets/signs` bin, png, webp | 10 | 13.6 |
| - `public/murals` webp | 100 | 12.8 |
| - `port/assets/greens` bin + png | 3 | 12.6 |
| - `public/food` glb | 48 | 9.5 |
| - `public/affiches` webp | 6 | 8.9 |
| - `public/props` glb + jpg | 430 | 8.1 |
| - `public/sound` bank | 3 | 7.6 |
| - `port/assets/cars` bin + webp | 25 | 5.5 |
| - `port/assets/poi` bin | 4 | 4.4 |
| - rest (splash, flags, litter, roadsigns, mosaics, ad-plan, bridges, upper, metrosign) | 19 | ~3.8 |
| **Reference pictures under docs** (429 jpg, 301 png, 8 tif, 5 webp) | 743 | 201.5 |
| **Neither** | 247 | ~45 |

- Neither: `tools/benchmark` 23 jpg, 26.3 MB; `public/affiches/*-preview.png` 2, 11.2; `plans/` 198, 3.9; `public/traced/m0..m7` 16, 1.5 (superseded by `lib/`); app icon; `public/food/{flowers,lobster}.glb`; `out.glb`; `public/fonts/metropolitain.ttf` (no reader found). Compiled into the program: `ui/food.png` and two OpenSans fonts.
- **Only the old browser game reads: none found.** It shares the poster pages and splash pictures. Its own shop-room code asks for `shop-interiors/<REGION>.webp`; the files are now named french/american.

## 2. Packs today
- **How:** `packs.sh` runs `files.py check`, `start --check` and `lists`, then `build-packs.py pack` for `shared` and each city's `basic` and `advanced`, then `index`. Lists come from the declarations and `files_rules.py`; the game is not run. Format: zip with `manifest.json`.
- **Names:** `<id>.zip` (`shared.zip`, `<shot>-basic.zip`), always the same. Version = UTC minute (`2026.12.29-1033`) unless `--version` is given.
- **Published:** packs go to `port/build/packs` only; that folder does not exist now and I found no upload script. The **web version** is what gets published: `web-version.sh` → `web-pack.py` → `web-upload.sh` → R2 bucket behind dash.dfeldman.org, loose files under `g/data/<path>`.
- **Same name, different content? Yes:**
  1. **Pack zips:** always the same file name. The index carries a sha256, but the downloader skips a pack whose *version* matches, so two builds in one minute look equal. Equal content also gives different zips (`created`, file times).
  2. **Web files:** plain path names; `?b=<stamp>` hides it from browsers. But `web-upload.sh` copies `g/` with rclone `--size-only`: **a changed file of the same size is not uploaded**, though it is served as "immutable".
  3. **Packed web textures:** the name is a hash of path + *size* + settings, not content (people and cars do use content). `surf*.tex` has fixed names and a key made from file sizes. A same-size edit keeps the old texture.
- Only the web program (`app-<sha1>`) is named by content.

## 3. Suggested steps, by value over effort
0. **First, no step: pin.** Put today's outputs and the ignored raw inputs into assetmgr indexes. Copy the ignored recipe scripts (food, props, statues, clothes mending) into `workshop/`. This alone lets the game binaries leave git.
1. `packs`: lists and zips with content names, fixed times, no clock. Pure Python.
2. `web-textures`: tex-pack + surf-pack, content keys, and a real recipe for the room textures.
3. `statues`: ktx2webp + statue-index; ~480 MB that no index covers today.
4. `city-shops`: poi, building-use, courts, setts, script letters; pinned OSM and registers as sources.
5. `city-plans`: ad-plan, foot-low, upper, land, town-heat (as data, not a header). They go stale at every bake. Needs C++ steps.
6. `pictures`: murals-pack, truck sides, kiosk covers, boards, shop fonts. PIL only, inputs on disk.
7. `painted`: facades, roads, palms, lawn, louvre, openings. No inputs.
8. `sounds`: inputs already indexed; needs a pinned ffmpeg.
9. `browser-atlases`: glyphs, flags, litter, mosaics, metro sign, road signs, posters. Needs pinned Chromium **and fonts in the store**, and `src/` must survive or be copied.
10. `shaders`: bake_shaders, lite, metal libs. Variants stay a collected, committed input.
11. `models`: cars, greens, props packing, 3D letters and signs (Blender version in the key).

**Outside the bake, as made assets:** all FLUX, Hunyuan, Trellis and Tripo output; people (`cast.bin` and pictures) until the recipe is whole; shop-room renders; scanned surfaces until the raw scans are fetched again; zoo; carved heads; avatarkit and assetkit libraries; splash and trailer. **Keep as committed source, freeze the generators:** `gen-*.ts` tables and `glsl2gd` output.

**Snag for `asset:` inputs:** plants, trees and rocks in the index are not the bytes the game reads (texture paths rewritten). A step must map them back, or the game's copies need their own index.

## Not checked
- No script was run, so determinism and "ver" are from reading. Times are given only where stated.
- ml1, builder and R2 contents. Some missing inputs may be on ml1. An inventory of 23 December (`port/local/helper-notes-2026-12.md, assets-inventory`) lists copies there; parts of it are already outdated.
- Whether Mac-font outputs may be redistributed; licences in general.
- That plant/tree/rock index copies differ only in texture paths (the index notes say so).
- How cemeteries, flag poles, vases and fountains lists are really made; the origin of the `-web` room sheets, splash pictures and og.jpg.
- "No reader found" is from text search; a name put together at run time could be missed.

(Survey by a helper, 29 December 2026, from reading, nothing run.)
