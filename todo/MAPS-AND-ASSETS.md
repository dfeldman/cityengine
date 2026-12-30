# Maps and assets

Collected from old docs on 30 December 2026, not checked in the game: many items, above all those marked "[status unknown]", are probably done. Look before you start on one.
The source stands after each; its line numbers are those of the archived file.

## Tiles, maps and data

- Stable ids from OSM for streets, areas and point objects in the tile format. [status unknown] (source: docs/MAP-FORMAT.md, §12 step 4)
- Move special cases into data: the landmark list as patches, planting from zones, zones in place of regions.json and city-named code. [status unknown] (source: docs/MAP-FORMAT.md, §12 steps 2, 4b, 6)
- Large whole-city files should shrink or load in pieces: city index, coarse terrain, and the running graph (55 MB of text, never converted). [status unknown] (source: docs/archive/TILE-V2.md, §9; docs/archive/MAP-MEMORY.md, line 144)
- Buildings outside the detail box cannot be claimed by a landmark. [status unknown] (source: docs/archive/root/PLAN.md, item W, line 2009)
- Cover the whole City and County of San Francisco; a cheaper step is south to Dogpatch, Pier 70 and Mount Sutro's summit (south edge 3600 to 4300 m). [status unknown] (source: docs/archive/root/SF_PLAN.md §10; docs/archive/BOX-EXPANSION.md, line 23)
- Construction dates by era as an input to building looks. [status unknown] (source: docs/archive/root/SF_PLAN.md, §10)

## Bake

- index.json's stamp covers tiles, index and terrain only, so a change in ride-*, farmass.bin or river.json alone is not fetched anew by a browser (may end with the old browser game). (source: docs/archive/plans/bake-refactor/SPLIT.md)
- Landmarks and zones by region are not data yet. (source: docs/archive/plans/bake-refactor/SPLIT.md)
- Test areas bercy-mini, porte-versailles-mini and versailles-mini had no recipe yet [status unknown]. (source: docs/archive/plans/bake-refactor/SPLIT.md)
- An IGN lidar tile that fails five times silently leaves coarse heights; edge ids are a counter, so one new OSM way renumbers all later ones [status unknown in the new bake]. (source: docs/archive/plans/bake-refactor/TODAY-1.md)
- How the lists of cemeteries, flag poles, vases and fountains, the -web room sheets, splash pictures and og.jpg were made is not known. (source: docs/archive/plans/bake-refactor/TODAY-4.md)
- Index copies of plants, trees and rocks differ from the game's files in texture paths: map them back or give them an own index [status unknown]. (source: docs/archive/plans/bake-refactor/TODAY-4.md)

## Repository, worktrees, assets

- Move the 19 JSON tables the C++ game reads out of src/ into the game's data folder; the bake and packs read them there (RETIRE.md has the present, shorter table). (source: docs/archive/runtime/MERGE-PLAN.md)
- After renaming the folder fix: build scripts, lock and compile scripts in tools/*.py, remote folders, ~/CityRide launchers, upload scripts, .claude/launch.json, notes. Prove with Mac, web and iPhone builds, the tests and one mini bake. (source: docs/archive/runtime/MERGE-PLAN.md)
- Commit the main checkout's unfinished work (80 changed, 61 untracked files, last saved 18 December) on its branch before anything is moved [status unknown; the branch was joined on 29 December]. (source: docs/archive/runtime/BAKE-CHOICES.md)
- Old worktrees gtb, shop-interiors: pigeons, mime, bakery, cafe terrace could give ideas; the rest is superseded. (source: docs/archive/runtime/MERGE-PLAN.md)
- 440 photographs under docs/landmarks/refs are sealed for lack of licence; look up the 38 with a known Commons title and open them. (source: docs/archive/plans/bake-refactor/BINARIES.md)
- Statues droits-group and droits-toga: sealed as WebP, public as models: seal both or open both. (source: docs/archive/plans/bake-refactor/BINARIES.md)
- Not checked: whether letters and posters drawn with macOS fonts may be public (the owner said fine for signs). (source: docs/archive/plans/bake-refactor/BINARIES.md)
- About 226 to 248 statue models are placed nowhere; decide what happens to them. (source: docs/archive/runtime/SCOPE.md; counted in runtime/ASSETS.md)

## City modules (to join RUNTIME-LEFT; most is there already)

- In `refined` (shop_interiors.hpp) the word "french" became `frenchSet` in a rename and finds nothing; the finer room kinds are still patterns in code, both languages mixed. (source: docs/archive/runtime/CITY-MODULES-LEFT.md)
- Poster sets are still called paris and sf. (source: docs/archive/runtime/CITY-MODULES-LEFT.md)
- traffic.parked is full from 1.5 upwards; traffic.density 2 climbs slowly. (source: docs/archive/runtime/CITY-MODULES-LEFT.md)

## Loose ends inside bakery/workshop (folder stays, items named so that they are not forgotten)

- Clothes: 7 of 64 people are better the new way, not in the game, waits for the owner; third round of torn clothes stopped. (source: bakery/workshop/clothes-mending/clothes.md, outer-shell-3.md)
- Food: 11 models to redo (macarons, cookies, dimsum, oysters, pita, tacos, breadbowl, sushi, escargots, seafood-tower, lobster). (source: bakery/workshop/food/food.md)
- Kiosks: no sellers; the bay looks along the street; 2 still stand in bus shelters, 1 in a tree, 1 in a lantern; ad plan not run again. (source: bakery/workshop/kiosk-covers/kiosk.md)
- Rooms: tower lobby glass downtown does not show the tower rooms, cause not found; too few rooms for hairdressers, jewellers, gifts [status unknown]. (source: bakery/workshop/rooms/rooms.md)
- Statues: batch 2 (11 subjects, 30 runs queued on ml1), Briand, Gramme, Charité again with other photos; Balzac's tilted plinth; zoo_test has no golden [status unknown]. (source: bakery/workshop/statues/statues.md)
- Greens, props, cars: a few never-seen checks (lawn border, tree beds without grille, moving dirty cars, Lands End stones). (source: bakery/workshop/greens/greens.md, props/props.md, cars/cars.md)
