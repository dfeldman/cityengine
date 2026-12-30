# Taking the old bake away

Done on 29 December 2026. What was deleted once the cities baked by `bakery/` had been compared with the old ones. Nothing in `bakery/` imports `tools/*.ts` any more.
Checked on 29 December 2026 by following every import, and by a search for the names in `tools/`, `src/`, `port/`, `tests/`, `package.json` and the docs. What was
found outside the lists below is comments only.

## First

1. Done, 29 December 2026: full Paris and San Francisco are equal to the old bake. Paris but for one building with a broken height; San Francisco but for `bake`/`baked` in
   `index.json` and `farmass.bin`, which the old tool wrote in random order.
2. **Save the old private packages** if they may be needed: `tools/cache/bake/<city>/` is ignored by git, and the next step writes over it.
3. **After each `bake use MAP`, for the inspection tools**: `python3 bakery/tools/package.py MAP tools/cache/bake/MAP --replace`. About 70 tools (at-point, level-map, tour-sheet,
   junctions, rides ...) and four tests read these files through `tools/bake-files.ts`, and refuse them if their number is not that of `public/cities/MAP/v3`. `--replace` is needed
   only over files of the old bake. In a worktree `tools/cache` is a link to the main checkout: the tool stops there unless told `--through-links`.
   Compared for Cité: tiles and `terrain.bin` are the same to the byte; `package.json` and `index.json` differ only in `baked` (2000-01-01), `bake.json` in number, time and a new `from`.
   Not made: `decks-undo.json`. Only `bake.ts --decks` read it. A full city has not been tried with the tool.
4. **Two short ways are lost.** `--rides`: now `bake MAP --to ride-graphs`. `--decks`: change the constant and bake. For Cité (ramp length and steepest grade in the bridge code):
   23 of 36 steps, 54 s, of it `city` 17 s; `--to map` 9 of 12 steps, 21 s. `city` took 37-51 s when the machine was busy. In a full city `city` runs whole again (time not measured).

## Delete (one commit, about 12,400 lines)

In `tools/`: `bake.ts bake-lock.ts bake-audit.ts map-v3.ts v3-writer.ts far-massing.ts landmark-where.ts detail.ts elevated-walks.ts heights.ts multilevel.ts paris-bdtopo.ts
seabed.ts sf-parcels.ts sf-trees.ts step-walls.ts street-paint.ts survey-pins.ts trail-clear.ts tunnels.ts`. In `src/city/`: `bike-ramps.ts`.

Also `docs/bake-audit-baseline.json`: its 4 for San Francisco are now lines with reasons in `port/data/cities/san-francisco/known/landmarks.json` (Paris had none). `bake-audit.ts` is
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

`port/tools/postbake/`: stays, another session owns it. Steps call `places.py`, `city_profile.py`, `stamp.py`, `language.py`, `surfaces.py` and `surf/`. `bake_regions.py` writes
`src/city/regions.json`, which the browser game and the steps still read.

## Scripts in package.json

- `bake`: becomes `python3 bakery/bake`, or goes. `map:v3`, `audit:bake`: go.
- Stay: `audit:builders`, `osm:fetch`, `osm:compare`, `devmaps:prep`, `landmarks`.

## Docs that name the old command

- To change: `README.md` (41, 364, 371, 404), `port/NEW-CITY.md` (step 4 and line 31), `docs/PIPELINE.md`, `docs/MAP-FORMAT.md`, `docs/ASSETS.md`, `docs/ARCHITECTURE-MAP.md`, `CREDITS.md:10`, `port/TOOLS.md`, `bakery/README.md:5`.
- History, leave: `BUGS.md`, `CHANGELOG.md`, `PARIS_PARITY.md`, `PARIS-BRIDGEHEAD.md`, the dated docs, `port/BAKE-CHOICES.md`.
- The owner's `CLAUDE.md` does not name the old command. For it, or the main README: "Cities are baked with `python3 bakery/bake MAP`, then `bake use MAP`; `npm run bake` is gone."

## When the browser game goes

The owner, 30 December 2026: the browser game (TypeScript, `src/`) is retired soon. `src/` cannot simply be deleted then: the steps in TypeScript still import from it (counted that day: 69 files
with what those import, 41 of them named by `bakery/` itself; most lie in `src/city`, 12 in `src/vendor/streets-gl`), and the steps that draw in a headless browser take their drawings from `src/render`
(`flags.ts`, `metrosigns.ts`, `street-mosaics-designs.ts`, `litter-glsl.ts`, `leaf-map.ts`, `graffiti-tags.ts`, `landmarks/signage.ts`, Guimard's letters) and `src/game/stations.ts`.

1. Before it is deleted, move those files into `bakery/lib` (the tables, such as `regions.json` and `styles.json`, to `port/data`), and prove on the small maps that no file changes.
2. The C++ game may read some of them too (`src/city/styles.json`, `park-roads.json`): `port/data/files` says which.
3. After that nothing shares code with the steps in TypeScript, so a pass can be ported to C++ without keeping a second copy for the browser.
