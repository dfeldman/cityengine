# In progress

What is being worked on, and what is half done. One entry for each project. **Update yours when you start, pause or finish**, with the date; when it is finished, take it out
(what remains goes to that project's file here).

## New layout of the repository
- **Updated**: 30 December 2026. **State**: port-traced is merged into master, everything moved to the main checkout, `port/` is `runtime/`.
- **Half done**: the old worktrees under `.claude/worktrees` are still there; the folders on ml1 and builder still have the old names inside (new ones are made on first use).
- **Next**: `todo/REPOSITORY.md`.

## The new bake
- **Updated**: 30 December 2026, from its own status page, `plans/bake-refactor/STATUS.md`. **State**: both cities, and the shared pictures, textures, shaders and sounds, are baked with it and in use.
- **Half done**: after the rename most steps will run again on the next bake (not started; compare its result with the maps in use before `use`). Until then `bake compare` shows `profile.json` and `stamp.json` of the cities as different: their paths were put right by hand. Packs are not baked with it yet. `statues-webp` waits for its corrected models. `runtime/data/cities/paris-centre` has a ground fix at the Orangerie that no bake has yet.

## Clothes of the people
- **Updated**: 30 December 2026 (b149cfaf). **State**: seven outfits made better, seven torn ones worn by nobody; in the game.
- **Notes**: `bakery/workshop/clothes-mending/clothes.md`.

## The old browser game goes
- **Updated**: 30 December 2026. **State**: `bakery/` no longer uses `src/`; the game still reads its far towers there, and generators and recorders import from it.
- **Next**: `todo/RETIRE-OLD-GAME.md`.
