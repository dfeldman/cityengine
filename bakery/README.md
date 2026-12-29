# The bakery: the new bake

Makes the files of a city that the game reads. It works like a CI system, for assets instead of code: steps with declared inputs, run only when something changed, tested before anything uses them, and every result traceable to its sources.

It grows here, on the branch `port-traced`, beside the C++ game, and will replace `tools/bake.ts`, `port/tools/postbake.py` and the scripts round them. **We say "bake", never "build"**: buildings are something else. The whole plan and the reasons: [plans/bake-refactor/PLAN.md](../plans/bake-refactor/PLAN.md).

## Use

    bakery/bake cite-mini                 what is needed, and no more
    bakery/bake plan paris-centre         what would run, and why
    bakery/bake tests cite-mini           what was tested, what was found
    bakery/bake trace cite-mini           steps, versions, settings, input files, all with hashes
    bakery/bake trace cite-mini public/cities/cite-mini/post/surfaces.bin
    bakery/bake credits cite-mini         who made what it was made from, and what nobody knows
    bakery/bake use cite-mini             puts its files where the game reads them
    bakery/bake use --back cite-mini      puts back what was there
    bakery/bake maps                      the maps, and the current bake of each
    bakery/bake source                    the sources; `source add`, `source check`: below
    bakery/bake help                      the rest
    python3 bakery/tests/test_runner.py   the runner's own tests (seconds)

Only `use` touches the game's folders. The first time, and whenever it finds files there that it did not put there, it takes them into the store before it writes, and says so. It never deletes a file of somebody else. It refuses to write through a linked folder that leads out of the checkout (`public/cities` of a worktree is often one) unless you say `--through-links`. `bake lay BAKE FOLDER` puts the files of a bake into a folder you name.

## Where it stands (29 December 2026)

- Done: runner, store, tests as steps, trace, clean, use; sources, made assets, credits, Node packages, though no step reads a source or an asset yet. The four steps of the old post-bake (`places`, `profile`, `words`, `surfaces`), which still use its modules in `port/tools/postbake`.
- The tiles still come from the old bake: steps read them as `map:` files. The old bake itself is not in here yet; first its two lines of work must be joined (plan, phase 0).
- The files equal those of `postbake.py`, byte for byte, but for two things: `profile.json` no longer keeps keys of its former self that no source has, and a test area gets its city's lists of holes, decks and tunnels.
- So `bake credits` still fails for every map: nobody noted what the tiles of the old bake were made from.
- Not yet: `bake fetch`, copies of the sources in R2, zones, work by square, publishing, `stamp.json` for the game.

## A recipe: `recipes/<map>.json`

```json
{"extends": "standard", "data": "paris-centre",
 "products": {"surfaces": ["+", "one-more-step"]},
 "tests": {"surfaces": ["+", "test-one-more"]},
 "params": {"test-surfaces": {"highest": 600}}}
```

- A **product** is made by a chain of steps: the first makes it, each later one refines it. `"+"` is the chain of the recipe it extends. Readers of a product always get the end of the chain, so a step in the middle needs no other change.
- `game` in `standard.json` says which products go into the game, and where. Every other product is an intermediate and may be deleted.
- A difference between cities is a step or a parameter in a recipe. **No step, and nothing in the runner, may know a city's name**; `tests/test_runner.py` looks for them.

## A step: `steps/<name>/step.json` and its code

| Key | |
|---|---|
| `does` | one sentence |
| `reads` | `{input: from}`. From is `data:...` (files of `port/data`, `{data}` is the city's folder), `map:...` (tiles of the old bake), `source:NAME/PATTERN`, `asset:INDEX/ID`, `asset:INDEX/*` or `product:<name>`; a list of them, but for products. `*`, `**`, `{map}` and `{data}` work in all but products. A `?` at the end, or `{"from": ..., "optional": true}` for a product: it may be absent. For assets `{"from": ..., "files": "prod"}`, or `"source"`: only these files of each |
| `writes` | the files it makes, all of them; anything else is an error |
| `params` | `{name: {"type", "default", "does"}}` |
| `run`, `code` | the command; every file of its code: beside `step.json`, `repo:...` or `lib:...`. With `imports:` before it (`imports:main.ts`, `imports:repo:tools/x.ts`): that TypeScript or JavaScript file and all it imports by relative path. A file whose name is put together at run time must be named |
| `packages` | the Node packages it uses. It gets these and what they depend on, from `node_modules` of the checkout or of the main checkout; no others can be found. Their versions are part of the key |
| `refines` | it takes what the step before it made, as the input `before` |
| `tests` | it is a test |
| `path` | folders of the checkout for Python's imports |

The program finds `$JOB`, a JSON file with the folders of its inputs, its parameters and the folder to write to. Any language will do; `lib/job.py` reads it for Python.

It runs in a **clean room**: copies of its inputs and code, an empty environment, no network, no view of the checkout or the home folder. So an input that was not declared fails at once. Before the first step starts, the runner finds every file, source, asset and package that any of them will need. An error stops it; there is no "warn and go on".

## A source: `sources/<name>.json`

A file somebody else made, unchanged. Write this by hand:

```json
{"name": "city-trees", "what": "Every street tree with its species.", "maker": "City of Vienna", "license": "CC-BY-4.0",
 "credit": "Data: City of Vienna", "url": "https://...", "redistribute": true}
```

and then `bake source add city-trees 2026-12 FOLDER --accessed 2026-12-29`, which takes the files into the store and adds the rest:

```json
 "use": "2026-12",
 "snapshots": {"2026-12": {"accessed": "2026-12-29", "tree": "39f4...", "files": 3, "bytes": 81234}}
```

- `name`, `maker`, `license`, `url`, `redistribute` and each `accessed` are required. Without `--accessed` it is today: say it if the files are older.
- A path in the snapshot is the path below the folder you gave, or the name of the file you gave. `.DS_Store` is left out.
- A new download is a new snapshot. It is used once `use` names it. `--more` adds files to a snapshot; it never changes one.
- `bake source check` reads every byte again.

## A made asset

What an AI model, a person or a long render made once, as assetmgr's indexes list it (`indexes/asset-index-*.json`). The bake checks each file against its hash there and takes it into the store the first time. It downloads nothing: if a file is not here, it says so (`npx assetmgr download`). A step finds it at `<id>/<filename>`.

## Credits

The record of a bake holds maker, licence, date and address of every source and asset as they were known that day. `bake credits` goes from the game's files back through the steps and lists them; what only a test read is left out. A **gap** is one of these four missing (for our own work `generator` or `aiTool` does instead of an address), or files whose origin nobody noted; with a gap it exits with 1. After you fill a gap in a source or an index, bake again: the ID stays, the record gets a new line.

## A test

A step with `"tests": true`, named in the recipe under the product it looks at (input `tested`), or under `bake` for the whole. It notes each check with `check(name, ok, found)` and ends with `done()` (`lib/testing.py`); `note()` is for what is worth knowing but stops nothing. Results are stored and stand in the bake's record.

If one fails, nothing that needs the product is made, the bake gets no ID, and the current bake stays. Products that do not depend on it are still made and tested, so one run shows all faults. A test reads a format on its own account; sharing the writer's code finds nothing.

## The store: `~/city-store` (or `CITY_STORE`)

Every content under its own hash, outside the checkout, and only once: in `kept/` sources, made assets and what `use` replaced, which nobody can make again and nothing deletes; in `objects/` all else. A step's key is the hash of its code, the program's version, its parameters and the content of its inputs; a result is only ever found by that key. Contents are checked when they are read. `--fresh` makes everything again and fails if a step gives other files than before.

`bake clean` says what it would delete, `--yes` does it: results that no current bake uses, and files of older bakes. It keeps the current bake of each map, **the record of every bake** with the exact code and data it was made from, and whatever it does not know. It never looks into `kept/`, also not with `--all`.
