# The repository

## Four simple commands (the owner, 30 December 2026: "eventually")

One short script each, at a place easy to find, which call the tool chains we have and add nothing of their own:

1. **Build all the code**: the game for the Mac, the web and the iPhone. Today: cmake in `runtime/`, `runtime/engine/tools/build-web-far.sh`, `runtime/IOS.md`.
2. **Bake all the cities**: `bakery/bake` for each map, and the shared bakes (pictures, textures, shaders, sounds).
3. **Sync the assets to R2**: assetmgr, over all of `indexes/`.
4. **Publish the baked game data to R2**: `bakery/bake publish packs`, `runtime/tools/web-version.sh`, `runtime/tools/web-upload.sh`.

Each says first what it would do, stops at the first failure, and can be run again.

## Clear out tools/

Many of the tools there are obsolete (the owner). `runtime/TOOLS.md` lists about 100 that only drive the old browser game in a browser. Go through the rest: does
the bake run it (`docs/DEPENDENCIES.md`), did anybody use it since the new bake, is what it made still made by it? Then delete, with a line in the commit on what it did.

## Delete the old browser game

`src/`, `tests/`, `native/`, `godot-spike/`, `views/`, `worker/`, the pages and `vite.config.ts` at the top. First: `todo/RETIRE-OLD-GAME.md`, and the list
"runtime uses src" in `docs/DEPENDENCIES.md` (the far towers' `src/city/sf/far/*.json`, generators, golden recorders). `runtime/LANDMARKS-LEFT.md` and its script go too.

## Then

- Go through `docs/archive/` and delete what nobody needs.
- `data/` holds records (how statues and sounds were made, the labelled photographs) beside tables that the bake reads (`zones`, `trees`, `water`, `islands`): the tables could join `runtime/data`.

## Lists that say the same thing twice

- RUNTIME-LEFT.md and OWNER-LIST.md, LOOK-NOTES.md, SURFACES.md, SOUND.md: RUNTIME-LEFT repeats them in short lines (sources OL, LN, SF, SO). Keep the detail there, tick in both, or drop one side.
- RUNTIME-LEFT.md group 8 and the "bake:" lines of group 9, plans/bake-refactor/STATUS.md ("Later"), LATER-TILES.md ("Faults in today's baked heights", "Map data that the bake reads wrongly"): the same height, tunnel and roof faults, three times. One bake list would do.
- RUNTIME-LEFT.md group 9 and acidcity1/acidcity2 CHECKLIST.md: the same faults by case number. WISHLIST.md and the CHECKLISTs: the same cases.
- RUNTIME-LEFT.md (Japanese signs, group 9) and LATER-JA-SIGNS.md.
- RUNTIME-LEFT.md group 4 and 5, LATER-SHADERS.md, engine/shaders/README.md "Left", SOKOL.md "Not at parity yet": shaders, first start, web.
- RUNTIME-LEFT.md still says the bake waits until its page is empty and points to BAKE-CHOICES.md; the new bake is in use, so its head and that line are out of date.
- LATER-TILES.md, tile-v4/DESIGN.md and PLAN.md section 11: the redesign of tiles.
- RETIRE.md and RUNTIME-LEFT.md / MERGE-PLAN.md: tables to move out of src/.
- OWNER-LIST.md (statues, temporary sculptures), RUNTIME-LEFT.md group 2, STATUS.md and todo/STATUES-BROKEN.md: statue work in four places.
