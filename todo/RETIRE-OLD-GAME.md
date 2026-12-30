# Taking the old bake away

Done on 29 December 2026. What was deleted once the cities baked by `bakery/` had been compared with the old ones. Nothing in `bakery/` imports `tools/*.ts` any more.
Checked on 29 December 2026 by following every import, and by a search for the names in `tools/`, `src/`, `runtime/`, `tests/`, `package.json` and the docs. What was
found outside the lists below is comments only.

## First

1. Done, 29 December 2026: full Paris and San Francisco are equal to the old bake. Paris but for one building with a broken height; San Francisco but for `bake`/`baked` in
   `index.json` and `farmass.bin`, which the old tool wrote in random order.
2. **Save the old private packages** if they may be needed: `cache/bake/<city>/` is ignored by git, and the next step writes over it.
3. **After each `bake use MAP`, for the inspection tools**: `python3 bakery/tools/package.py MAP cache/bake/MAP --replace`. About 70 tools (at-point, level-map, tour-sheet,
   junctions, rides ...) and four tests read these files through `tools/bake-files.ts`, and refuse them if their number is not that of `public/cities/MAP/v3`. `--replace` is needed
   only over files of the old bake. In a worktree `cache` is a link to the main checkout: the tool stops there unless told `--through-links`.
   Compared for Cité: tiles and `terrain.bin` are the same to the byte; `package.json` and `index.json` differ only in `baked` (2000-01-01), `bake.json` in number, time and a new `from`.
   Not made: `decks-undo.json`. Only `bake.ts --decks` read it. A full city has not been tried with the tool.
4. **Two short ways are lost.** `--rides`: now `bake MAP --to ride-graphs`. `--decks`: change the constant and bake. For Cité (ramp length and steepest grade in the bridge code):
   23 of 36 steps, 54 s, of it `city` 17 s; `--to map` 9 of 12 steps, 21 s. `city` took 37-51 s when the machine was busy. In a full city `city` runs whole again (time not measured).

## Delete (one commit, about 12,400 lines)

In `tools/`: `bake.ts bake-lock.ts bake-audit.ts map-v3.ts v3-writer.ts far-massing.ts landmark-where.ts detail.ts elevated-walks.ts heights.ts multilevel.ts paris-bdtopo.ts
seabed.ts sf-parcels.ts sf-trees.ts step-walls.ts street-paint.ts survey-pins.ts trail-clear.ts tunnels.ts`. In `src/city/`: `bike-ramps.ts`.

Also `docs/bake-audit-baseline.json`: its 4 for San Francisco are now lines with reasons in `runtime/data/cities/san-francisco/known/landmarks.json` (Paris had none). `bake-audit.ts` is
followed by the test steps `test-landmark-lists` and `test-landmarks` (`bakery/README.md`, "Landmarks"); its list of tall buildings without a model is a note of the second.

In the same commit, or `npm test` fails:

| Test | Change |
|---|---|
| `tests/bake-audit.test.ts` | delete |
| `tests/bus-lanes.test.ts` | `busSide` from `../bakery/lib/bake/street-tags.ts` (not tried) |
| `tests/bake-heights.test.ts` | from `../bakery/lib/bake/storeys.ts` |
| `tests/seabed.test.ts` | from `../bakery/lib/bake/sea-bed.ts` |
| `tests/detail-regions.test.ts` | `detail.ts` becomes `../bakery/lib/bake/detail-regions.ts` |
| `tests/street-paint.test.ts` | from `../bakery/lib/bake/street-paint.ts` |
| `tests/tunnels.test.ts` | from `../bakery/lib/bake/tunnels.ts` |

The last five were run that way and pass. Trap: vitest makes a `node_modules` with only its cache in a worktree that has none; the bake then finds no packages. Delete it.

## Stays, and for whom

Each has a copy in `bakery/lib/bake`, so from now on a repair in one does not reach the other. They can go when their users import the copy, or go themselves.

| File in `tools/` | Used by | Copy |
|---|---|---|
| `bake-files.ts` | about 70 tools, 4 tests | none |
| `cities.ts`, `regions/*` | 12 tools, `bakery/tests/test_places.py` (compares the places; goes with it) | `map-spec.ts`; the places are data |
| `overpass.ts`, `osm-local.ts` | osm-fetch, osm-compare, landmarks, flags, straighten-report, gardens/patch | `osm-queries.ts`, `osm-answers.ts`, `osm-local.ts` |
| `ign-lidar.ts` | 12 tools | `lidar-tiles.ts` |
| `bdtopo-zones.ts`, `seine-band.ts` | bdtopo-measure, bdtopo-plan, bt-vs-mnt, bridge-scoreboard, defense-decks-check | `survey-roads.ts`, `river-band.ts` |
| `deck-zones.ts`, `level-plans.ts` | `src/city/region.ts` (a type), bdtopo-measure | `deck-zones.ts` and `deck-zone-*.ts`, `level-plans.ts` |
| `bridges.ts`, `defense-decks.ts` | defense-decks-check, 3 tests | `bridges.ts` and others, `foot-decks.ts` |
| `deck-conform.ts` | air-paths | `bridge-models.ts`, `authored-ways.ts` |
| `rail-levels.ts` | rail-audit, paris-portals, rail-bed-survey, 1 test | `rail-*.ts`, `rails-over-streets.ts` |
| `gaps.ts`, `wall-align.ts` | straighten-report, 1 test; bridge-scoreboard | `near-misses.ts`, `wall-align.ts` |
| `landmark-rank.ts`, `paris-apur.ts`, `terrarium.ts` | landmarks; paris-civic; far-clusters | `landmark-rank.ts`, `planning-office.ts`, `elevation-tiles.ts` |
| `gardens/*` | rides, gardens/patch, 1 test | `garden-*.ts`; the drawings in `bakery/workshop/gardens` |
| `signs.ts`, `signgen/` | `signgen/build.sh` (makes the sign models; the old bake also called it), `letters-bake.py` | none |
| `audit-builders.ts` | `npm run audit:builders`, 1 test; looks at the browser game's models and goes with them | `landmark-builders` (names in the C++ game) |

`src/`: all the rest stays; the browser game and `bakery/` share it. City checks left there and used by steps: `building-types.ts` (`classifierFor`), `plantings.ts:268`,
`ridefile.ts:58`, `overrides.ts:33`, `ridegraph.ts:1653` (see NEW-MAP.md). `src/city/sf/bridges.ts` is named in the recipe of San Francisco: the deck heights are formulas shared with the models.

`runtime/tools/postbake/`: stays, another session owns it. Steps call `places.py`, `city_profile.py`, `stamp.py`, `language.py`, `surfaces.py` and `surf/`. `bake_regions.py` writes
`bakery/lib/city-model/regions.json`, which the browser game and the steps still read.

## Scripts in package.json

- `bake`: becomes `python3 bakery/bake`, or goes. `map:v3`, `audit:bake`: go.
- Stay: `audit:builders`, `osm:fetch`, `osm:compare`, `devmaps:prep`, `landmarks`.

## Docs that name the old command

- To change: `README.md` (41, 364, 371, 404), `runtime/NEW-CITY.md` (step 4 and line 31), `docs/archive/PIPELINE.md`, `docs/MAP-FORMAT.md`, `docs/ASSETS.md`, `docs/archive/ARCHITECTURE-MAP.md`, `CREDITS.md:10`, `runtime/TOOLS.md`, `bakery/README.md:5`.
- History, leave: `BUGS.md`, `CHANGELOG.md`, `PARIS_PARITY.md`, `PARIS-BRIDGEHEAD.md`, the dated docs, `docs/archive/runtime/BAKE-CHOICES.md`.
- The owner's `CLAUDE.md` does not name the old command. For it, or the main README: "Cities are baked with `python3 bakery/bake MAP`, then `bake use MAP`; `npm run bake` is gone."

## When the browser game goes

The owner, 30 December 2026: the browser game (TypeScript, `src/`) is retired soon. The bake no longer needs its code (30 December 2026): what the steps used is copied, and `bakery/tests/test_own_code.py` fails when anything in `bakery/` imports or names a file of `src/`, but for the tables below.

- **Copied to `bakery/lib/city-model/`** (its README says what is where): 67 modules, 14,300 lines, of the 18,600 those files have in `src/`; only the declarations the bake reaches, word for word. From `src/render` the water mask and one function of `rail-overbridge.ts`; from `src/vendor/streets-gl` the 12 files that read OSM's tags, with its licence.
- **Copied to the step that draws it**: `flags`, `metro-sign`, `litter`, `street-mosaics`, `landmark-letters`, `posters`, `sign-letters`. The scripts that draw (`runtime/tools/*-atlas.mjs`, `litter-bake.mjs`, `sign-glyphs*.mjs`, `tools/affiches/render.ts`) read them there. The last two steps are in no recipe, so they were not run after the change.
- Until `src/` goes there are two copies. **A change to the bake belongs in `bakery/`**; the browser game does not get it. The tests in `tests/` still test `src/`: those of the rules that were copied should move with the copies before `src/` is deleted (`ridegraph`, `terrain`, `tiles`, `plantings`, `facade`, `bridge-decks` ...).

Tables: done, 30 December 2026. `styles.json`, `park-roads.json`, the posters, San Francisco's `districts.json` and both `restaurants.json` are in `runtime/data`; `regions.json` (still
generated by `runtime/tools/postbake/bake_regions.py`) and `paris-looks.json`, which only the bake needs, in `bakery/lib/city-model`. `test_own_code.py` allows no exception any more.

Still read from `src/` by the game: `src/city/sf/far/*.json` (the far towers, `skyline_geo.h`). The generators `runtime/tools/gen-*.ts`, `runtime/shaders/tools/extract.ts` and `runtime/golden/*.ts` import
from `src/` too: `docs/DEPENDENCIES.md`, "runtime uses src".

After that nothing shares code with the steps in TypeScript, so a pass can be ported to C++ without keeping a second copy for the browser.
