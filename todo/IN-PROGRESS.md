# In progress

What is being worked on, and what is half done. One entry for each project. **Update yours when you start, pause or finish**, with the date; when it is finished, take it out
(what remains goes to that project's file here).

## New layout of the repository
- **Updated**: 30 December 2026. **State**: port-traced is merged into master, everything moved to the main checkout, `port/` is `runtime/`.
- **Checked**: Mac and iPhone builds, rides in both cities, acidcity1 baked anew (1370 of 1373 files as before, the other three differ in paths they name), C++ tests on builder: 213 of 221 pass.
- **Half done**: eight C++ tests failed before the move too and still do: cloth, treekit detail, carkit, landmarks, and city_state, city_street, lampglow, signs on sf-mini. The web build was not tried. The folders on ml1 and builder still have the old names inside.
- **Removed**: the worktrees port-traced, port-b to port-e and ja-shop-signs with their branches (all in master). The older copy
  in `~/CityRide`, game-1230-1312, no longer starts.
- **Next**: `todo/REPOSITORY.md`.

## Pier 14, San Francisco
- **Updated**: 30 December 2026. **State**: paused; rideable in the simulation, on the branch `pier14-walk`, not merged.
- **Next**: `todo/PIER-14.md`.

## The new bake
- **Updated**: 30 December 2026, from its own status page, `plans/bake-refactor/STATUS.md`. **State**: both cities, and the shared pictures, textures, shaders and sounds, are baked with it and in use.
- **Half done**: after the rename most steps will run again on the next bake (not started; compare its result with the maps in use before `use`). Until then `bake compare` shows `profile.json` and `stamp.json` of the cities as different: their paths were put right by hand. Packs are not baked with it yet. `statues-webp` waits for its corrected models. `runtime/data/cities/paris-centre` has a ground fix at the Orangerie that no bake has yet.

## Clothes of the people
- **Updated**: 30 December 2026 (b149cfaf). **State**: seven outfits made better, seven torn ones worn by nobody; in the game.
- **Notes**: `bakery/workshop/clothes-mending/clothes.md`.

## The old browser game goes
- **Updated**: 30 December 2026. **State**: `bakery/` no longer uses `src/`; the game still reads its far towers there, and generators and recorders import from it.
- **Next**: `todo/RETIRE-OLD-GAME.md`.
