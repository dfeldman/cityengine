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
    bakery/bake publish packs --to FOLDER packs and web files by content: below
    python3 bakery/tests/test_compiled.py steps in C++ (seconds)
    python3 bakery/tests/test_packs.py    data packs, web files, publishing (seconds)
    python3 bakery/tests/test_old_bake.py missing downloads, and the lists of hand-made data (seconds)

Only `use` touches the game's folders. The first time, and whenever it finds files there that it did not put there, it takes them into the store before it writes, and says so. It never deletes a file of somebody else. It refuses to write through a linked folder that leads out of the checkout (`public/cities` of a worktree is often one) unless you say `--through-links`. `bake lay BAKE FOLDER` puts the files of a bake into a folder you name.

## Where it stands (29 December 2026)

- Done: runner, store, tests as steps, trace, clean, use; sources, made assets, credits, Node packages. The four steps of the old post-bake (`places`, `profile`, `words`, `surfaces`), which still use its modules in `port/tools/postbake`.
- The old bake is one step, `old-bake`: a copy of `tools/bake.ts` that bakes one map from pinned downloads, and nothing else. `far-city` and `landmark-places` are steps of their own. No step reads `map:` files any more.
- A download that is not there stops `old-bake`, with the file and the query, unless the recipe says the map has none: `"params": {"old-bake": {"without": ["usgs-lidar"]}}`. `python3 bakery/tools/downloads.py pin MAP --cache FOLDER` finds what a map reads in an old cache and pins it; `fetch MAP` gets what is missing from the network. No step does.
- What `landmark-places` makes is not put into the game yet: the file is one per region, and a test area would overwrite its city's.
- The files equal those of `postbake.py`, byte for byte, but for two things: `profile.json` no longer keeps keys of its former self that no source has, and a test area gets its city's lists of holes, decks and tunnels.
- Not yet: `bake fetch`, copies of the sources in R2, zones, work by square, uploading, `stamp.json` for the game.

## A recipe: `recipes/<map>.json`

```json
{"extends": "standard", "data": "paris-centre",
 "products": {"surfaces": ["+", "one-more-step"]},
 "tests": {"surfaces": ["+", "test-one-more"]},
 "params": {"test-surfaces": {"highest": 600}}}
```

- A **product** is made by a chain of steps: the first makes it, each later one refines it. `"+"` is the chain of the recipe it extends. Readers of a product always get the end of the chain, so a step in the middle needs no other change.
- `game` in `standard.json` says which products go into the game, and where. Every other product is an intermediate and may be deleted.
- What is special about a city's tiles is a list of passes in its recipe (`split-paris-centre.json`, `split-san-francisco.json`): `"pass-changes": {"1-city": [...]}` of the step `city`; a small map extends its city and adds `"2-map": [...]`. The standard passes alone make a city of OSM and elevation tiles (`split-plain.json`). Single places (heights, cobbles, mistakes of the survey) are data: `port/data/cities/<city>/fixes/`, each with its reason.
- A difference between cities is a step or a parameter in a recipe. **No step, and nothing in the runner, may know a city's name**; `tests/test_runner.py` looks for them.

## A step: `steps/<name>/step.json` and its code

| Key | |
|---|---|
| `does` | one sentence |
| `reads` | `{input: from}`. From is `declared:...` ("Packs and the web"), `data:...` (files of `port/data`, `{data}` is the city's folder), `map:...` (tiles of the old bake), `source:NAME/PATTERN`, `asset:INDEX/ID`, `asset:INDEX/*` `product:<name>` or `product:<name>/PATTERN` (only these files of it, so that the step does not run again for others); a list of them, but products and files from outside in inputs of their own. `*` and `**` work in all, `{map}` and `{data}` in all but products. A `?` at the end, or `{"from": ..., "optional": true}` for a product: it may be absent. For assets `{"from": ..., "files": "prod"}`, or `"source"`: only these files of each |
| `writes` | the files it makes, all of them; anything else is an error |
| `params` | `{name: {"type", "default", "does"}}` |
| `run`, `code` | the command; every file of its code: beside `step.json`, `repo:...` or `lib:...`. With `imports:` before it (`imports:main.ts`, `imports:repo:tools/x.ts`): that TypeScript or JavaScript file and all it imports by relative path. A file whose name is put together at run time must be named. With `includes:` before it: a C++ program and all the headers it includes, below |
| `c++` | `{"headers": ["repo:port/base"], "flags": [], "libraries": ["z"]}`: what the compiler is told for them |
| `packages` | the Node packages it uses. It gets these and what they depend on, from `node_modules` of the checkout or of the main checkout; no others can be found. Their versions are part of the key |
| `programs` | programs of this machine that it starts, such as `osmium`. Their versions are part of the key; the job says where each is |
| `refines` | it takes what the step before it made, as the input `before` |
| `tests` | it is a test |
| `path` | folders of the checkout for Python's imports |

The program finds `$JOB`, a JSON file with the folders of its inputs, its parameters and the folder to write to. Any language will do; `lib/job.py` reads it for Python.

It runs in a **clean room**: copies of its inputs and code, an empty environment, no network, no view of the checkout or the home folder. So an input that was not declared fails at once. Before the first step starts, the runner finds every file, source, asset and package that any of them will need. An error stops it; there is no "warn and go on".

### C++

`"code": ["includes:main.cpp"], "run": ["c++", "main.cpp"]`: the step is that program. Or a Python step starts it: `"code": ["main.py", "includes:repo:port/tests/x.cpp"]`, and `$JOB` says under `programs` where `x` is. The compiler finds the headers (`-MM`); a header of the checkout is code of the step, those of the system are covered by the compiler's version. Both the version and the flags are part of the key. A program is compiled once for each (code, compiler, flags), in the clean room, one at a time, and only when a step has to run; `bake clean` may delete it. A mistake shows the compiler's first lines.

The game's own planners read a city as the game does, from a checkout, and go on when a file is missing. `lib/planner.py` lays the inputs where they look for them and stops for every missing file that the step did not name. `foot-low`, `ad-plan`, `land` and `upper` are such steps. A recipe that has `map-today` in place of the step that bakes the map takes today's tiles, to try them.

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
- `bake source fetch NAME [SNAPSHOT]` brings what the store lacks from assetmgr's bucket and checks it. It goes by `sources/trees/` (each snapshot's list of files, in git, written by `add`) and the indexes. Sealed files need `ASSETMGR_SEAL_KEY`; without it they are named and the rest is fetched.
- After a new source or snapshot: `python3 bakery/sources/deposit.py` writes the indexes `cityengine-src-*` again, with credits, the tag `not-in-game` and what is sealed, and lays the files out in `assets/` as clones. What `sources/sealed-in-bucket.txt` lists is sealed in the bucket by other indexes and stays so, under the same name. A new source needs a line there. Then `assetmgr upload`, from its `src/cli.ts`: the `dist/` of 19 October cannot seal.

## A made asset

What an AI model, a person or a long render made once, as assetmgr's indexes list it (`indexes/asset-index-*.json`). The bake checks each file against its hash there and takes it into the store the first time. It downloads nothing: if a file is not here, it says so (`npx assetmgr download`). A step finds it at `<id>/<filename>`.

## Credits

The record of a bake holds maker, licence, date and address of every source and asset as they were known that day. `bake credits` goes from the game's files back through the steps and lists them; what only a test read is left out. A **gap** is one of these four missing (for our own work `generator` or `aiTool` does instead of an address), or files whose origin nobody noted; with a gap it exits with 1. After you fill a gap in a source or an index, bake again: the ID stays, the record gets a new line.

## A test

A step with `"tests": true`, named in the recipe under the product it looks at (input `tested`), or under `bake` for the whole. It notes each check with `check(name, ok, found)` and ends with `done()` (`lib/testing.py`); `note()` is for what is worth knowing but stops nothing. Results are stored and stand in the bake's record.

If one fails, nothing that needs the product is made, the bake gets no ID, and the current bake stays. Products that do not depend on it are still made and tested, so one run shows all faults. A test reads a format on its own account; sharing the writer's code finds nothing.

## Packs and the web

    bakery/bake packs                     the data packs and the web files of all cities (packs-mini: of one test area)
    bakery/bake publish packs --to FOLDER

The recipe `packs` has no `data`, so it is no map and `bake all` leaves it out; `maps` says whose files it puts together. **Which files** the declarations say (`port/data/files`), opened by the game's own `port/tools/files.py`, in the clean room again. The inputs, for a step of such a recipe: `declared:made/PART` is what the bakes in use of these maps made, `declared:checkout/PART` all the rest; PART is `packs`, `web` or `rules` (what the rules read), and `declared:maps` the maps. In the record the first stand as `bake:ID/path`, so `bake inputs packs` says of every file which it is, and it changes by itself once a step makes a file. A bake of a map made from other files than lie here now stops it. Of files declared by a pattern (tiles), a map gets the bake's or the checkout's, never a mixture.

**Names.** A name with 16 letters of a hash stands for one content, for ever. Same files, same bytes: entries sorted, one date, one set of rights, no clock.

| In the folder | |
|---|---|
| `packs/<id>-<hash>.zip` | hash over all that is in it and how it was deflated; `version` in the index and in its `manifest.json` |
| `packs/<id>-<hash>.files.json` | the hash of each entry |
| `packs/index.json` | `{"format": 1, "packs": [{"id", "version", "file", "url", "bytes", "sha256", "requires", ...}]}`: from the old id to the new name. `url` is the same as `file`: what the game reads today |
| `g/files/<hash>.<ending>` | a web file as it is sent, texts and tables packed with gzip |
| `g/manifest.json` | `all` and `maps.<map>.paths`: files of lines `size name path`; `maps.<map>.tiles`: the same for its tiles, needed only while riding; `maps.<map>.start`: names to fetch at once; `headers`: type and encoding by ending |

`publish` writes the named files first, never over one that is there (another content under a name stops it before it writes anything), then the two heads, `index.json` and `manifest.json`, each in one move. It deletes nothing, and keeps each head also as `index-<hash>.json`: the way back is `publish` of the older bake. `FOLDER.tsv` says how to send each file, as `web-upload.sh` reads it. An upload must keep that order: named files with `rclone copy --immutable`, then `rclone check`, then the heads with `--ignore-times`.

The page, its scripts and the program are not in here; `port/tools/web-pack.py` makes them.

## The store: `~/city-store` (or `CITY_STORE`)

Every content under its own hash, outside the checkout, and only once: in `kept/` sources, made assets and what `use` replaced, which nobody can make again and nothing deletes; in `objects/` all else. A step's key is the hash of its code, the program's version, its parameters and the content of its inputs; a result is only ever found by that key. Contents are checked when they are read. `--fresh` makes everything again and fails if a step gives other files than before.

`bake clean` says what it would delete, `--yes` does it: results that no current bake uses, and files of older bakes. It keeps the current bake of each map, **the record of every bake** with the exact code and data it was made from, and whatever it does not know. It never looks into `kept/`, also not with `--all`.
