# Taking the old bake away

What can be deleted once the cities baked by `bakery/` have been compared with the old ones. Nothing in `bakery/` imports `tools/*.ts` any more.
Checked on 29 December 2026 by following every import, and by a search for the names in `tools/`, `src/`, `port/`, `tests/`, `package.json` and the docs. What was
found outside the lists below is comments only.

## First

1. Compare full San Francisco and Paris. Only four test areas have been compared so far (Cité, San Francisco, Sausalito, Montréal): every file is the same but for the new `post/stamp.json`.
2. **Decide about the private package.** The old bake writes `tools/cache/bake/<city>/package.json`; the new one writes nothing there. About 70 tools (at-point, level-map,
   tour-sheet, junctions, rides ...) and four tests read it through `tools/bake-files.ts`. After the switch they refuse, or go on with the last old bake. Either a small export from
   the step `city`, or let them go.
3. **Two short ways are lost**: `--rides` (ride graphs only) and `--decks` (bridge decks only). `bake MAP --to ride-graphs` does the first; for the second the step `city` runs again.

## Delete (one commit, about 12,400 lines)

In `tools/`: `bake.ts bake-lock.ts bake-audit.ts map-v3.ts v3-writer.ts far-massing.ts landmark-where.ts detail.ts elevated-walks.ts heights.ts multilevel.ts paris-bdtopo.ts
seabed.ts sf-parcels.ts sf-trees.ts step-walls.ts street-paint.ts survey-pins.ts trail-clear.ts tunnels.ts`. In `src/city/`: `bike-ramps.ts`.

`bake-audit.ts` (are landmarks standing in the bake?) has no successor in `bakery/`: say so, or make it a test step first.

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
| `audit-builders.ts` | `npm run audit:builders`, 1 test | none |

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
