# What leans on what

Written by `python3 tools/links.py > docs/DEPENDENCIES.md`; do not edit. Links between `bakery` and `runtime` are fine: this is where they are.
Links to `src/` must be gone before it is deleted. Not seen: paths put together from pieces, and what a compiler finds by its include folders.

| | runtime | bakery | tools | src |
|---|---|---|---|---|
| **runtime** uses |  | 10 | 13 | 61 |
| **bakery** uses | 126 |  | 8 | 0 |
| **tools** uses | 27 | 7 |  | 80 |

## runtime uses bakery

| Path | Named in |
|---|---|
| `bakery/bake` | `tools/web-pack.py`, `tools/web-upload.sh`, `tools/web-version.sh` |
| `bakery/lib/city-model/buildings/paris-looks.json` | `tests/callsite_extra.ts`, `tools/building-labels.py` |
| `bakery/lib/city-model/regions.json` | `tools/postbake/bake_regions.py` |
| `bakery/steps/flags/flags.ts` | `tools/flags-atlas.mjs` |
| `bakery/steps/landmark-letters/faces.ts` | `tools/sign-glyphs-lm.mjs` |
| `bakery/steps/litter` | `tools/litter-bake.mjs` |
| `bakery/steps/metro-sign/sign.ts` | `tools/metrosign-atlas.mjs` |
| `bakery/steps/sign-letters/shopnames.ts` | `tools/sign-glyphs.mjs` |
| `bakery/steps/sign-letters/stations.ts` | `tools/sign-glyphs.mjs` |
| `bakery/steps/street-mosaics/designs.ts` | `tools/mosaics-atlas.mjs` |

## runtime uses tools

| Path | Named in |
|---|---|
| `tools/*gen/*.json` | `tools/asan-far.sh` |
| `tools/*gen/species` | `tools/asan-far.sh` |
| `tools/facadegen/paint.py` | `data/buildings/styles.json` |
| `tools/img2glb-statues.ts` | `tools/statue-credits.py` |
| `tools/sftrees` | `tools/asan-far.sh` |
| `tools/sftrees/library-monterey.json` | `godot/src/veg_gen.cpp`, `web-site/start-paris-centre.txt`, `web-site/start-san-francisco.txt` |
| `tools/sftrees/library.json` | `godot/src/veg_gen.cpp`, `web-site/start-paris-centre.txt`, `web-site/start-san-francisco.txt` |
| `tools/sftrees/species` | `godot/src/veg_gen.cpp`, `tests/treekit_test.cpp` |
| `tools/shop-interiors/pack.py` | `godot/src/shop_interiors_port.h` |
| `tools/signgen/signs.json` | `tools/letters-bake.py` |
| `tools/tour-movie/clips.json` | `tools/trailer.mjs` |
| `tools/tour-movie/reel.ts` | `tools/trailer.mjs` |
| `tools/{g}` | `tools/ml1-live.py` |

## runtime uses src

| Path | Named in |
|---|---|
| `src/city` | `tools/ml1-live.py`, `tools/ml1.sh` |
| `src/city/**/tours.ts` | `tools/generic-statues.py` |
| `src/city/facade.ts` | `data/buildings/styles.json` |
| `src/city/frontage.ts` | `tests/callsite_extra.ts` |
| `src/city/geo.ts` | `tests/golden/ride-summary-paris-centre.json`, `tests/golden/ride-summary-san-francisco.json` |
| `src/city/graph.ts` | `tests/golden/ride-summary-paris-centre.json`, `tests/golden/ride-summary-san-francisco.json` |
| `src/city/hand-looks.ts` | `tests/callsite_extra.ts` |
| `src/city/ridebin.ts` | `tests/golden/ride-summary-paris-centre.json`, `tests/golden/ride-summary-san-francisco.json` |
| `src/city/ridegraph.ts` | `tests/golden/ride-summary-paris-centre.json`, `tests/golden/ride-summary-san-francisco.json` |
| `src/city/sf/pier39-route.ts` | `tools/gen-pier39-style-data.ts` |
| `src/city/terrain.ts` | `tests/golden/ride-summary-paris-centre.json`, `tests/golden/ride-summary-san-francisco.json` |
| `src/map/footing.ts` | `tests/callsite_extra.ts` |
| `src/render` | `shaders/tools/glsl2gd.mjs`, `shaders/tools/readme.mjs`, `tools/gen-sf-tower-rows.ts`, `tools/ml1-live.py` |
| `src/render/beach-surf.ts` | `shaders/tools/extract.ts` |
| `src/render/buildings.ts` | `tools/gen-facade-rows.ts` |
| `src/render/cartoon-material.ts` | `shaders/tools/extract.ts` |
| `src/render/deck-cap.ts` | `tests/callsite_extra.ts` |
| `src/render/facade-material.ts` | `shaders/tools/extract.ts` |
| `src/render/far-massing.ts` | `shaders/tools/extract.ts` |
| `src/render/fountains.ts` | `shaders/tools/extract.ts` |
| `src/render/grass-glsl.ts` | `shaders/tools/extract.ts` |
| `src/render/grass-mask.ts` | `shaders/tools/extract.ts` |
| `src/render/grass-near.ts` | `shaders/tools/extract.ts` |
| `src/render/lamp-glow.ts` | `shaders/tools/extract.ts` |
| `src/render/landmarks` | `tools/gen-facade-rows.ts`, `tools/gen-recipe-rows.ts`, `tools/landmarks-left.py`, `tools/lm-status.ts` and 1 more |
| `src/render/landmarks/facade.ts` | `tools/gen-facade-rows.ts` |
| `src/render/landmarks/fountains/canyoneaustrate-lidar.ts` | `tools/gen-lmt30-data.ts` |
| `src/render/landmarks/paris/place-vendome-plan.ts` | `tools/gen-places-plan.ts` |
| `src/render/landmarks/paris/place-vosges-plan.ts` | `tools/gen-places-plan.ts` |
| `src/render/landmarks/paris/stations/data.ts` | `tools/gen-stations-data.ts` |
| `src/render/landmarks/paris/venues/halles-garden-layout.ts` | `tools/gen-lmt30-data.ts` |
| `src/render/landmarks/procedural.ts` | `tools/gen-facade-rows.ts`, `tools/lm-status.ts` |
| `src/render/landmarks/sf/index.ts` | `tools/gen-facade-rows.ts`, `tools/gen-recipe-rows.ts` |
| `src/render/landmarks/sf/pier39-style.ts` | `tools/gen-pier39-style-data.ts` |
| `src/render/landmarks/sf/recipes.ts` | `tools/gen-recipe-rows.ts` |
| `src/render/landmarks/sf/tea-garden-layout.ts` | `tools/gen-tea-garden-layout.ts` |
| `src/render/landmarks/sf/wharf-docks.ts` | `tools/gen-wharf-docks.ts` |
| `src/render/litter-glsl.ts` | `shaders/tools/extract.ts` |
| `src/render/paris-grade.ts` | `tests/callsite_extra.ts` |
| `src/render/paris/eiffel-night.ts` | `shaders/tools/extract.ts` |
| `src/render/paris/hand-boats.json` | `tests/boats_test.cpp` |
| `src/render/passages.ts` | `tests/callsite_extra.ts` |
| `src/render/pathmap.ts` | `shaders/tools/extract.ts` |
| `src/render/plaza-glsl.ts` | `shaders/tools/extract.ts` |
| `src/render/rain.ts` | `shaders/tools/extract.ts` |
| `src/render/road-material.ts` | `shaders/tools/extract.ts` |
| `src/render/road-signs.ts` | `shaders/tools/extract.ts` |
| `src/render/rock-material.ts` | `shaders/tools/extract.ts` |
| `src/render/shadows.ts` | `shaders/tools/extract.ts` |
| `src/render/shop-interiors.ts` | `shaders/tools/extract.ts` |
| `src/render/sign-plates.ts` | `shaders/tools/extract.ts` |
| `src/render/signs.ts` | `shaders/tools/extract.ts` |
| `src/render/sky.ts` | `shaders/tools/extract.ts` |
| `src/render/sliver.ts` | `tests/callsite_extra.ts` |
| `src/render/street-mosaics.ts` | `shaders/tools/extract.ts` |
| `src/render/water-material.ts` | `shaders/tools/extract.ts` |
| `src/render/water.ts` | `shaders/tools/extract.ts` |
| `src/sim/navigate.ts` | `tests/golden/ride-summary-paris-centre.json`, `tests/golden/ride-summary-san-francisco.json` |
| `src/sim/ride.ts` | `tests/golden/ride-summary-paris-centre.json`, `tests/golden/ride-summary-san-francisco.json` |
| `src/sim/route.ts` | `tests/golden/ride-summary-paris-centre.json`, `tests/golden/ride-summary-san-francisco.json` |
| `src/vendor/*` | `tools/credits-page.py` |

## bakery uses runtime

| Path | Named in |
|---|---|
| `runtime/ASSETS.md` | `lib/zips.py` |
| `runtime/SURFACES.md` | `steps/surfaces/step.json` |
| `runtime/assets` | `recipes/shared.json`, `recipes/standard.json`, `steps/metro-sign/main.mjs`, `steps/statue-models/main.py` |
| `runtime/assets/cars` | `recipes/shared.json`, `steps/truck-sides/main.py` |
| `runtime/assets/credits/credits.html` | `sources/commons-statue-photos.json`, `sources/google-sign-fonts.json` |
| `runtime/assets/flags` | `recipes/shared.json`, `steps/flags/main.mjs` |
| `runtime/assets/greens/.*` | `steps/ad-plan/main.py`, `steps/upper/main.py` |
| `runtime/assets/land` | `recipes/standard.json` |
| `runtime/assets/litter` | `recipes/shared.json`, `steps/litter/main.mjs` |
| `runtime/assets/mosaics` | `recipes/shared.json`, `steps/street-mosaics/main.mjs` |
| `runtime/assets/poi` | `recipes/standard.json`, `steps/script-letters/main.py` |
| `runtime/assets/poi/{map}.bin` | `steps/script-letters/step.json` |
| `runtime/assets/roadsigns` | `recipes/shared.json`, `steps/road-signs/main.mjs` |
| `runtime/assets/signs` | `recipes/shared.json`, `steps/chalk-boards/main.py`, `steps/landmark-letters/main.mjs`, `steps/script-letters/main.py` and 2 more |
| `runtime/assets/signs/glyphs.json` | `steps/shops-mapped/step.json`, `steps/shops/step.json` |
| `runtime/assets/signs/letters.json` | `steps/shops/step.json` |
| `runtime/assets/upper` | `recipes/paris-centre.json` |
| `runtime/assets/upper/.*` | `lib/planner.py` |
| `runtime/base` | `runner/compiled.py`, `steps/ad-plan/step.json`, `steps/foot-low/step.json`, `steps/land/step.json` and 2 more |
| `runtime/build/live/fonts` | `steps/script-letters/main.py` |
| `runtime/build/live/kiosk/covers.py` | `steps/kiosk-covers/main.py` |
| `runtime/build/live/kiosk/out` | `steps/kiosk-covers/main.py` |
| `runtime/build/live/kiosk2/out` | `steps/kiosk-covers/main.py` |
| `runtime/build/live/sound/bank` | `steps/sound-banks/main.py` |
| `runtime/build/murals` | `steps/murals/main.py` |
| `runtime/build/poi-src/fonts` | `steps/chalk-boards/main.py`, `steps/kiosk-covers/main.py`, `steps/sign-fonts/main.py` |
| `runtime/build/shaders` | `recipes/shared-shaders.json`, `steps/shaders/main.py` |
| `runtime/build/texweb` | `recipes/shared-textures.json` |
| `runtime/build/truck-sides` | `steps/truck-sides/main.py` |
| `runtime/build/web/index.txt` | `steps/web-lists/main.py` |
| `runtime/data` | `lib/planner.py`, `lib/postbake.py`, `runner/bakes.py`, `runner/credits.py` and 4 more |
| `runtime/data/buildings/styles.json` | `lib/city-model/buildings/facade.ts`, `steps/ad-plan/ad_plan_city.cpp`, `steps/ad-plan/step.json`, `steps/facades/step.json` and 2 more |
| `runtime/data/cities` | `runner/inputs.py`, `runner/recipes.py`, `tools/area.py` |
| `runtime/data/cities/san-francisco/districts.json` | `lib/city-model/buildings/btype-sf.ts` |
| `runtime/data/files` | `runner/diagram.py` |
| `runtime/data/files/*.json` | `steps/test-packs/main.py` |
| `runtime/data/languages` | `steps/ad-plan/step.json`, `steps/upper/step.json` |
| `runtime/data/posters` | `runner/recipes.py`, `steps/ad-plan/ad_plan_city.cpp`, `steps/ad-plan/step.json`, `steps/upper/step.json` |
| `runtime/data/posters/*.json` | `steps/posters/step.json` |
| `runtime/data/posters/{param` | `steps/ad-plan/step.json`, `steps/upper/step.json` |
| `runtime/data/regions` | `lib/bake/place.ts` |
| `runtime/data/roads/park-roads.json` | `lib/city-model/plants/park-area.ts`, `steps/ad-plan/step.json`, `steps/foot-low/step.json`, `steps/upper/step.json` |
| `runtime/engine/app` | `steps/web-textures/step.json` |
| `runtime/engine/include` | `steps/ad-plan/step.json`, `steps/foot-low/step.json`, `steps/land/step.json`, `steps/upper/step.json` and 1 more |
| `runtime/engine/shaders/*.gdshader*` | `steps/shader-texts/step.json`, `steps/shaders/step.json` |
| `runtime/engine/shaders/*.txt` | `steps/shaders/step.json` |
| `runtime/engine/shaders/variants/*.gdshader` | `steps/shader-texts/step.json`, `steps/shaders/step.json` |
| `runtime/engine/src` | `steps/surface-textures/step.json`, `steps/web-textures/step.json` |
| `runtime/engine/src/image.cpp` | `steps/web-textures/step.json` |
| `runtime/engine/third_party/astc-encoder/include` | `steps/surface-textures/step.json`, `steps/web-textures/step.json` |
| `runtime/engine/third_party/astc-encoder/source` | `steps/surface-textures/step.json`, `steps/web-textures/step.json` |
| `runtime/engine/third_party/fonts/*.ttf` | `steps/truck-sides/step.json` |
| `runtime/engine/third_party/fonts/OpenSans-ExtraBold.ttf` | `tools/binaries.py` |
| `runtime/engine/third_party/fonts/OpenSans-SemiBold.ttf` | `tools/binaries.py` |
| `runtime/engine/third_party/libwebp` | `steps/web-textures/step.json` |
| `runtime/engine/third_party/libwebp/src` | `steps/web-textures/step.json` |
| `runtime/engine/third_party/libwebp/src/dec/*.c` | `steps/web-textures/step.json` |
| `runtime/engine/third_party/libwebp/src/dsp/*.c` | `steps/web-textures/step.json` |
| `runtime/engine/third_party/libwebp/src/utils/*.c` | `steps/web-textures/step.json` |
| `runtime/engine/third_party/sokol` | `steps/surface-textures/step.json`, `steps/web-textures/step.json` |
| `runtime/engine/third_party/stb` | `steps/surface-textures/step.json`, `steps/web-textures/step.json` |
| `runtime/engine/tools` | `steps/metal-libs/step.json`, `steps/shader-programs/step.json`, `steps/shader-texts/step.json`, `steps/shaders/step.json` |
| `runtime/engine/tools/bake_shaders.py` | `steps/shader-programs/step.json`, `steps/shader-texts/step.json`, `steps/shaders/step.json` |
| `runtime/engine/tools/lite_shaders.py` | `steps/shaders/main.py`, `steps/shaders/step.json` |
| `runtime/engine/tools/metal_libs.py` | `steps/metal-libs/step.json` |
| `runtime/engine/tools/surf-pack.cpp` | `steps/surface-textures/step.json` |
| `runtime/engine/tools/tex-pack.cpp` | `steps/web-textures/step.json` |
| `runtime/engine/tools/tex-pack.py` | `steps/web-lists/step.json`, `steps/web-textures/main.py`, `steps/web-textures/step.json` |
| `runtime/geo` | `steps/ad-plan/step.json`, `steps/foot-low/step.json`, `steps/land/step.json`, `steps/upper/step.json` and 1 more |
| `runtime/geo/kiosk_racks.hpp` | `steps/upper/step.json` |
| `runtime/geo/landmarks/*.hpp` | `steps/landmark-builders/main.py`, `steps/landmark-builders/step.json` |
| `runtime/geo/landmarks/*venues*.hpp` | `steps/shops/step.json` |
| `runtime/geo/ride` | `steps/ad-plan/step.json`, `steps/foot-low/step.json`, `steps/land/step.json`, `steps/upper/step.json` |
| `runtime/geo/sim` | `steps/ad-plan/step.json`, `steps/foot-low/step.json`, `steps/land/step.json`, `steps/upper/step.json` |
| `runtime/godot/shaders/*.gdshader*` | `steps/shader-texts/step.json`, `steps/shaders/step.json` |
| `runtime/godot/src` | `steps/web-textures/step.json` |
| `runtime/godot/src/landmarks_port.cpp` | `steps/landmark-builders/main.py`, `steps/landmark-builders/step.json` |
| `runtime/shaders/*.gdshader*` | `steps/shader-texts/step.json`, `steps/shaders/step.json` |
| `runtime/tests` | `steps/upper/step.json` |
| `runtime/tests/foot_low_make.cpp` | `steps/foot-low/step.json` |
| `runtime/tools` | `lib/declared.py`, `steps/web/step.json` |
| `runtime/tools/build-packs.py` | `steps/pack-lists/step.json`, `steps/test-packs/step.json`, `steps/web-lists/step.json`, `steps/web/step.json` |
| `runtime/tools/chalk-boards.py` | `steps/chalk-boards/main.py`, `steps/chalk-boards/step.json` |
| `runtime/tools/extra-courts.py` | `steps/courts/main.py` |
| `runtime/tools/files.py` | `steps/pack-lists/step.json`, `steps/test-packs/step.json`, `steps/web-lists/step.json`, `steps/web/step.json` |
| `runtime/tools/files_rules.py` | `steps/pack-lists/step.json`, `steps/test-packs/step.json`, `steps/web-lists/step.json`, `steps/web/step.json` |
| `runtime/tools/files_web.py` | `steps/web-lists/step.json` |
| `runtime/tools/flags-atlas.mjs` | `steps/flags/main.mjs`, `steps/flags/step.json` |
| `runtime/tools/flux-wishes.txt` | `steps/posters/step.json` |
| `runtime/tools/kiosk/*.py` | `steps/kiosk-covers/step.json` |
| `runtime/tools/kiosk/*.txt` | `steps/kiosk-covers/step.json` |
| `runtime/tools/kiosk/covers.py` | `steps/kiosk-covers/main.py` |
| `runtime/tools/kiosk/covers_sf.py` | `steps/kiosk-covers/main.py` |
| `runtime/tools/land/land-bake.cpp` | `steps/land/step.json` |
| `runtime/tools/lawn-bake.py` | `steps/lawn/main.py`, `steps/lawn/step.json` |
| `runtime/tools/litter-bake.mjs` | `steps/litter/main.mjs`, `steps/litter/step.json` |
| `runtime/tools/louvre-bake.py` | `steps/louvre/main.py`, `steps/louvre/step.json` |
| `runtime/tools/metrosign-atlas.mjs` | `steps/metro-sign/main.mjs`, `steps/metro-sign/step.json` |
| `runtime/tools/mosaics-atlas.mjs` | `steps/street-mosaics/main.mjs`, `steps/street-mosaics/step.json` |
| `runtime/tools/murals-pack.py` | `steps/murals/main.py`, `steps/murals/step.json` |
| `runtime/tools/not-free-models.json` | `steps/pack-lists/step.json`, `steps/statue-models/step.json`, `steps/statues-webp/main.mjs`, `steps/statues-webp/step.json` and 3 more |
| `runtime/tools/own-models.json` | `steps/statue-models/step.json` |
| `runtime/tools/poi-bake.py` | `steps/shops-mapped/main.py`, `steps/shops-mapped/step.json`, `steps/shops/step.json` |
| `runtime/tools/poi/build.py` | `steps/shops/main.py`, `steps/shops/step.json` |
| `runtime/tools/postbake` | `runner/bakes.py`, `steps/courts/step.json`, `steps/places/step.json`, `steps/profile/step.json` and 4 more |
| `runtime/tools/postbake.py` | `runner/declared.py` |
| `runtime/tools/postbake/bake_regions.py` | `lib/bake/place.ts` |
| `runtime/tools/postbake/city_profile.py` | `steps/courts/step.json`, `steps/places/step.json`, `steps/profile/step.json`, `steps/setts/step.json` and 2 more |
| `runtime/tools/postbake/language.py` | `steps/words/step.json` |
| `runtime/tools/postbake/places.py` | `steps/courts/step.json`, `steps/places/step.json`, `steps/setts/step.json`, `steps/zoo-herds/step.json` |
| `runtime/tools/postbake/stamp.py` | `steps/courts/step.json`, `steps/places/step.json`, `steps/profile/step.json`, `steps/setts/step.json` and 3 more |
| `runtime/tools/postbake/surf/*.py` | `steps/surfaces/step.json` |
| `runtime/tools/postbake/surfaces.py` | `steps/surfaces/step.json` |
| `runtime/tools/road-signs-atlas.mjs` | `steps/road-signs/main.mjs`, `steps/road-signs/step.json` |
| `runtime/tools/sign-fonts.py` | `steps/sign-fonts/main.py`, `steps/sign-fonts/step.json` |
| `runtime/tools/sign-glyphs-lm.mjs` | `steps/landmark-letters/main.mjs`, `steps/landmark-letters/step.json` |
| `runtime/tools/sign-glyphs.mjs` | `steps/sign-letters/main.mjs`, `steps/sign-letters/step.json` |
| `runtime/tools/sign-scripts.py` | `steps/script-letters/main.py`, `steps/script-letters/step.json` |
| `runtime/tools/sound-bank.py` | `steps/sound-banks/main.py`, `steps/sound-banks/step.json` |
| `runtime/tools/statue-index.py` | `steps/statue-models/main.py`, `steps/statue-models/step.json` |
| `runtime/tools/truck-sides.py` | `steps/truck-sides/main.py`, `steps/truck-sides/step.json` |
| `runtime/tools/truck-sides.txt` | `steps/truck-sides/step.json` |
| `runtime/tools/web-pack.py` | `steps/web/step.json` |
| `runtime/tune` | `steps/ad-plan/ad_plan_city.cpp`, `steps/upper/ground.cpp` |
| `runtime/tune/*.conf` | `steps/ad-plan/step.json`, `steps/foot-low/step.json`, `steps/shader-texts/step.json`, `steps/upper/step.json` |
| `runtime/tune/sound/zones.conf` | `steps/sound-banks/step.json` |

## bakery uses tools

| Path | Named in |
|---|---|
| `tools/affiches/render.ts` | `steps/posters/main.mjs`, `steps/posters/step.json` |
| `tools/bake-files.ts` | `tools/package.py` |
| `tools/facadegen/draw.py` | `steps/facades/step.json`, `steps/roads/step.json` |
| `tools/facadegen/paint.py` | `steps/facades/main.py`, `steps/facades/step.json` |
| `tools/lidar/dtm.py` | `lib/bake/city/hand-levels.ts` |
| `tools/palmgen/paint.py` | `steps/palms/main.py`, `steps/palms/step.json` |
| `tools/roadgen/paint.py` | `steps/roads/main.py`, `steps/roads/step.json` |
| `tools/signgen` | `sources/cityengine-galeries-lafayette-sign.json` |

## tools uses runtime

| Path | Named in |
|---|---|
| `runtime/assets/litter` | `acid/faubourg.py` |
| `runtime/assets/litter/litter.json` | `acid/faubourg.py` |
| `runtime/build/engine/cityride` | `acid/shoot.py` |
| `runtime/data/buildings/styles.json` | `lidar/patch.py`, `sf-check.ts` |
| `runtime/data/cities` | `acid/cases.py`, `acid/make.py`, `acid/make2.py` |
| `runtime/data/cities/acidcity1/CHECKLIST.md` | `acid/greenery.py`, `acid/make.py` |
| `runtime/data/cities/acidcity1/known/landmarks.json` | `acid/make2.py` |
| `runtime/data/cities/acidcity1/places` | `acid/make.py` |
| `runtime/data/cities/acidcity2` | `acid/make2.py` |
| `runtime/data/cities/paris-centre/fixes/street-furniture.json` | `acid/make.py` |
| `runtime/data/cities/san-francisco/districts.json` | `appearance/sample.py` |
| `runtime/data/cities/san-francisco/places/far-towns.json` | `acid/make.py` |
| `runtime/data/cities/san-francisco/places/tunnel-styles.json` | `acid/make2.py` |
| `runtime/data/posters` | `affiches/render.ts` |
| `runtime/data/regions/{r}.json` | `acid/faubourg.py` |
| `runtime/engine/tools/lite_shaders.py` | `shop-interiors/flat.py` |
| `runtime/geo/ride/free_world.hpp` | `acid/bridges-check.py` |
| `runtime/geo/shop_rooms.hpp` | `shop-interiors/flat.py`, `shop-interiors/look.py`, `shop-interiors/pack.py` |
| `runtime/godot/src/landmarks_port.cpp` | `acid/rank-marks.cpp` |
| `runtime/godot/src/shop_interiors_port.h` | `shop-interiors/flat.py` |
| `runtime/tests/compare.hpp` | `acid/rank-marks.cpp` |
| `runtime/tools/flux-wishes.txt` | `affiches/render.ts`, `assetmgr-trucks.mjs` |
| `runtime/tools/flux.py` | `assetmgr-trucks.mjs` |
| `runtime/tools/heavy.py` | `shop-interiors/make.sh` |
| `runtime/tools/truck-sides.py` | `assetmgr-trucks.mjs` |
| `runtime/tools/truck-sides.txt` | `assetmgr-trucks.mjs` |
| `runtime/tune` | `acid/ride-corner.cpp`, `acid/ride-names.cpp`, `acid/side-check.cpp` |

## tools uses bakery

| Path | Named in |
|---|---|
| `bakery/bake` | `acid/levels-check.py`, `acid/make.py`, `acid/make2.py`, `acid/stations-check.py` and 2 more |
| `bakery/lib/city-model/buildings/paris-looks.json` | `paris-looks.py` |
| `bakery/lib/city-model/regions.json` | `parvis-gap.ts`, `rail-audit.ts` |
| `bakery/recipes/{CITY}.json` | `acid/make2.py` |
| `bakery/steps/posters/layout.ts` | `affiches/render.ts` |
| `bakery/tools/downloads.py` | `acid/make.py`, `acid/make2.py` |
| `bakery/tools/package.py` | `bake-files.ts`, `lidar/ept.py`, `sf-rules.ts`, `shoot-landmark.sh` |

## tools uses src

| Path | Named in |
|---|---|
| `src/cities.json` | `link-assets.js`, `rides.ts`, `splash-stats.ts` |
| `src/city/appearance.ts` | `appearance/impute.py`, `appearance/labels_file.py`, `appearance/looks.py`, `devmaps-prep.ts` |
| `src/city/bridge-axis.ts` | `bridge-views.ts`, `river.ts` |
| `src/city/bridge-decks.ts` | `air-paths.ts`, `bridge-chain.ts`, `bridge-fit.ts`, `deck-conform.ts` |
| `src/city/carriageways.ts` | `junctions.ts`, `kerb-audit.ts` |
| `src/city/facade.ts` | `cities.ts` |
| `src/city/geo.ts` | `.ll2xz.ts`, `.overpass-profile.ts`, `.tr-mnt.ts`, `_g.ts` and 68 more |
| `src/city/grade.ts` | `rail-audit.ts` |
| `src/city/graph.ts` | `audit-ride.ts`, `corridor-survey.ts`, `crowd-in-road.ts`, `gardens/paths.ts` and 6 more |
| `src/city/hand-looks.ts` | `devmaps-prep.ts`, `paris-restyle-list.ts` |
| `src/city/junction-shape.ts` | `junction-survey.ts`, `junctions.ts` |
| `src/city/manifest.ts` | `audit-builders.ts`, `group-shots.ts`, `model-shots.ts`, `model-views.ts` and 5 more |
| `src/city/overrides.ts` | `audit-ride.ts`, `corridor-survey.ts`, `junction-survey.ts`, `junctions.ts` |
| `src/city/package.ts` | `.crossings.ts`, `.near-walls.ts`, `.overpass-profile.ts`, `air-paths.ts` and 41 more |
| `src/city/paris/rail-decks-data.ts` | `paris-portals.ts` |
| `src/city/paris/ride-links.ts` | `deck-conform.ts` |
| `src/city/paris/tour-stats.json` | `check-tours.ts` |
| `src/city/paris/tours.ts` | `check-tours.ts`, `devmaps-prep.ts`, `life-census.ts`, `tour-movie/tour-movie.ts` and 2 more |
| `src/city/paris/unesco-trails.ts` | `deck-conform.ts` |
| `src/city/park-planting.ts` | `gardens/index.ts` |
| `src/city/region.ts` | `defense-decks-check.ts`, `level-plans.ts` |
| `src/city/ridebin.ts` | `bake-files.ts` |
| `src/city/ridefile.ts` | `bake-files.ts`, `bridge-scoreboard.ts`, `bridgehead-legs.ts`, `check-scenic.ts` and 17 more |
| `src/city/ridegraph.ts` | `audit-ride.ts`, `bridge-scoreboard.ts`, `bridgehead-legs.ts`, `check-tours.ts` and 9 more |
| `src/city/ring-forms.ts` | `cities.ts`, `ring-forms.ts` |
| `src/city/scenic.ts` | `check-scenic.ts`, `route-movie.ts` |
| `src/city/sf/bridges.ts` | `bridge-fit.ts`, `deck-conform.ts` |
| `src/city/sf/far` | `far-clusters.ts` |
| `src/city/sf/pier39-route.ts` | `deck-conform.ts` |
| `src/city/sf/tea-garden-loop.ts` | `deck-conform.ts` |
| `src/city/sf/tour-stats.json` | `check-tours.ts` |
| `src/city/sf/tours.ts` | `check-tours.ts`, `devmaps-prep.ts`, `life-census.ts`, `tour-movie/tour-movie.ts` and 2 more |
| `src/city/sights.ts` | `tour-sights.ts` |
| `src/city/specials.ts` | `appearance/specials.py` |
| `src/city/terrain-tweaks.ts` | `parvis-gap.ts` |
| `src/city/terrain.ts` | `.overpass-profile.ts`, `.tr-mnt.ts`, `air-paths.ts`, `at-point.ts` and 26 more |
| `src/city/tiles.ts` | `bake-files.ts`, `footprint.ts`, `ground-ridges.ts` |
| `src/city/tree-forms.ts` | `gardens/index.ts`, `gardens/plan.ts`, `gardens/vincennes.ts` |
| `src/city/wall-ground.ts` | `wall-probe.ts`, `wall-tess-cost.ts` |
| `src/game/tour-same.ts` | `tour-sights.ts` |
| `src/gtb/content` | `gtb-ride-bot.mjs` |
| `src/map/format.ts` | `devmaps-prep.ts` |
| `src/map/simple.ts` | `lidar/simple.py` |
| `src/map/store.ts` | `junction-audit.ts` |
| `src/map/zones.ts` | `gardens/paths.ts` |
| `src/render/buildings.ts` | `air-paths.ts`, `fleet-check.ts`, `nonbuildings.ts` |
| `src/render/facade-material.ts` | `facadegen/ktx2.py`, `facadegen/paint.py` |
| `src/render/flags.ts` | `.flag-sheet.mjs` |
| `src/render/fountains.ts` | `versailles-fountains.py` |
| `src/render/landmarks.ts` | `audit-builders.ts`, `blender/philharmonie.py`, `nonbuildings.ts` |
| `src/render/landmarks/procedural.ts` | `air-paths.ts`, `audit-builders.ts`, `builder-audit.ts`, `nonbuildings.ts` |
| `src/render/landmarks/sf/**/*.ts` | `sf-statue-gaps.py` |
| `src/render/landmarks/sf/art.ts` | `nonbuildings.ts` |
| `src/render/landmarks/sf/de-young-rings.ts` | `deyoung/rings.py` |
| `src/render/landmarks/sf/experiments/kit-demo.ts` | `kit-shots.ts` |
| `src/render/landmarks/sf/piers.ts` | `nonbuildings.ts` |
| `src/render/landmarks/sf/tea-garden-layout.ts` | `teagarden/layout.py` |
| `src/render/palms.ts` | `palmgen/paint.py` |
| `src/render/paris/boats.ts` | `fleet-check.ts` |
| `src/render/paris/hand-boats.json` | `moored-shot.ts` |
| `src/render/paris/moored.ts` | `fleet-check.ts` |
| `src/render/paris/square-benches.json` | `square-benches.py` |
| `src/render/prepare.ts` | `route-through-buildings.ts` |
| `src/render/rail-overbridge.ts` | `paris-portals.ts` |
| `src/render/road-material.ts` | `roadgen/paint.py` |
| `src/render/sf/**/*.ts` | `sf-statue-gaps.py` |
| `src/render/ships.ts` | `fleet-check.ts` |
| `src/render/shop-interiors-layout.ts` | `shop-interiors/halls.ts`, `shop-interiors/homes.ts`, `shop-interiors/render.ts`, `shop-interiors/rooms.ts` |
| `src/render/sign-plates.ts` | `signgen/signs.json` |
| `src/render/statues.ts` | `nonbuildings.ts` |
| `src/render/street-mosaics-designs.ts` | `street-mosaics.ts` |
| `src/render/watermask.ts` | `animals/pick-sites.ts` |
| `src/sim/collide.ts` | `rider-traffic-soak.ts`, `traffic-soak-head.ts`, `traffic-soak.ts` |
| `src/sim/crowd.ts` | `crowd-in-road.ts` |
| `src/sim/ride.ts` | `route-movie.ts`, `tour-movie/tour-movie.ts` |
| `src/sim/route.ts` | `bridge-scoreboard.ts`, `bridgehead-legs.ts`, `check-scenic.ts`, `check-tours.ts` and 4 more |
| `src/sim/signals.ts` | `rider-traffic-soak.ts`, `traffic-soak-head.ts`, `traffic-soak.ts` |
| `src/sim/traffic-head.ts` | `traffic-soak-head.ts` |
| `src/sim/traffic.ts` | `rider-traffic-soak.ts`, `traffic-soak.ts` |
| `src/splash-stats.json` | `splash-stats.ts` |
