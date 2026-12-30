# The bakery: the new bake

Makes the files of a city that the game reads. It works like a CI system, for assets instead of code: steps with declared inputs, run only when something changed, tested before anything uses them, and every result traceable to its sources.

It leans on the game in `runtime/`, and is meant to: the small config files of both are in `runtime/data`, and steps compile or run code from `runtime/geo`, `runtime/engine` and `runtime/tools`. Every such place: [docs/DEPENDENCIES.md](../docs/DEPENDENCIES.md). It has replaced `tools/bake.ts`; it will replace `runtime/tools/postbake.py` and the scripts round it too. **We say "bake", never "build"**: buildings are something else. The whole plan and the reasons: [plans/bake-refactor/PLAN.md](../plans/bake-refactor/PLAN.md).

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
    bakery/bake diagram                   how everything is baked, as a page (bake.html): the bakes, the steps of each, the passes of a step; `diagram MAP`: of a test map
    bakery/bake publish packs --to FOLDER packs and web files by content: below
    python3 bakery/tests/test_compiled.py steps in C++ (seconds)
    python3 bakery/tests/test_packs.py    data packs, web files, publishing (seconds)
    python3 bakery/tests/test_downloads.py missing downloads, and which steps read them (seconds)
    python3 bakery/tests/test_places.py   where the maps lie (seconds)
    python3 bakery/tests/test_recipes.py  products taken away, names of maps, lists from two sides (seconds)
    python3 bakery/tests/test_split.py    the parts of a city survive writing and reading (seconds)
    python3 bakery/tests/test_own_code.py nothing here imports or names src/, the browser game (seconds)
    python3 bakery/tests/test_own_data.py a new city's hand-written files make no step of another map run again (half a minute)
    python3 bakery/tests/test_landmarks.py what the tests of the landmarks find, and what they leave alone (seconds)
    python3 bakery/tools/package.py MAP OUT  the old bake's private files (package.json ...) from a bake, for the tools in tools/ (seconds)

Only `use` touches the game's folders. The first time, and whenever it finds files there that it did not put there, it takes them into the store before it writes, and says so. It never deletes a file of somebody else. It refuses to write through a linked folder that leads out of the checkout (`public/cities` of a worktree is often one) unless you say `--through-links`. The same goes for files of a kit (`"game": {...: "kits/assetkit/..."}`): they lie in that repository of `bakery/kits.txt`, where the game looks for them, and not in the checkout; without the flag `use` changes nothing at all. `bake lay BAKE FOLDER` puts the files of a bake into a folder you name.

## Where it stands (29 December 2026)

- Done: runner, store, tests as steps, trace, clean, use; sources, made assets, credits, Node packages. The four steps of the old post-bake (`places`, `profile`, `words`, `surfaces`), which still use its modules in `runtime/tools/postbake`.
- The old `tools/bake.ts` was cut into steps ([SPLIT.md](../docs/archive/plans/bake-refactor/SPLIT.md)): the tiles, ride graphs and far city equal those of the old command, on the test areas and in full Paris and San Francisco (29 December 2026). The full list of steps: "The steps of a map".
- A download that is not there stops the step, with the file and the query, unless the recipe says the map has none: `"params": {"city": {"without": ["usgs-lidar"]}}`. No step asks the network: "A new map", below, gets and pins them.
- What `landmark-places` makes is not put into the game yet: the file is one per region, and a test area would overwrite its city's.
- The files equal those of `postbake.py`, byte for byte, but for these: `profile.json` no longer keeps keys of its former self that no source has; a test area gets its city's lists of holes, decks and tunnels; `courts`, `setts` and `zoo-herds` come from their steps; `foot-low` comes from its step but for a city whose recipe says `"take": "list"`.
- Nothing here comes from `src/`, the browser game, but six tables that the C++ game or `runtime/tools` has there too (`tests/test_own_code.py` lists them; [RETIRE.md](../todo/RETIRE-OLD-GAME.md)). What the steps know of a city (streets, houses, ground, tiles, the ride graph) is `lib/city-model/`, the drawings are beside the steps that draw them. The copies in `src/` are of the browser game: do not change the bake there.
- Not yet: `bake fetch`, copies of the sources in R2, zones, work by square, uploading.

## A recipe: `recipes/<map>.json`

```json
{"extends": "standard", "data": "paris-centre",
 "products": {"surfaces": ["+", "one-more-step"]},
 "tests": {"surfaces": ["+", "test-one-more"]},
 "params": {"test-surfaces": {"highest": 600}}}
```

- A **product** is made by a chain of steps: the first makes it, each later one refines it. `"+"` is the chain of the recipe it extends. Readers of a product always get the end of the chain, so a step in the middle needs no other change. `[]` takes a product away, with its tests and parameters: `"products": {"upper": []}`.
- The name of the recipe is the name of the map: `{map}` in what steps read and in `game`. **Where the map lies** (box, region, styles of building) says its place, `runtime/data/cities/<city>/maps/<map>.json`; the steps after `ground-measured` have it from the files. A second map of the same place, such as `plain-mini`, says `"place": "sf-mini"`: that file, and the folder it has in the sources that keep one for each place. It takes away the products whose files bear the name of the place (`runtime/assets/...`).
- **Lists of places** can come from a hand (`runtime/data/cities/<city>/places`) and from a step. `"places": {"from-steps": ["courts"]}` says that the step wins; a list that comes from both and is not named stops the bake.
- `game` in `standard.json` says which products go into the game, and where. Every other product is an intermediate and may be deleted.
- What is special about a city's tiles is a list of passes in its recipe (`paris-centre.json`, `san-francisco.json`): `"pass-changes": {"1-city": [...]}` of the step that has the pass (`ground-measured`, `city`, `plants`, `walls` ...); a small map extends its city and adds `"2-map": [...]`. The standard passes alone make a city of OSM and elevation tiles (`plain-mini.json`). Single places (heights, cobbles, mistakes of the survey) are data: `runtime/data/cities/<city>/fixes/`, each with its reason.
- Rules that go by the names of streets are words of one language: parameters of `city` (`quay-streets`, `lower-quay-roads`, `streets-of-stairs`, `cobbled-service-roads`), empty unless the recipe says otherwise.
- A difference between cities is a step or a parameter in a recipe. **No step, and nothing in the runner, may know a city's name**; `tests/test_runner.py` looks for them.

### The steps of a map

| Step | |
|---|---|
| `ground-measured` | the ground as measured: elevation tiles, lidar where a recipe adds it |
| `city` | streets, buildings, areas, rails and the ground under them: a list of passes |
| `plants`, `walls`, `furniture`, `name-plates`, `sports-grounds`, `named-places` | what stands there, each from the parts of `city` it needs; lists of passes too |
| `tiles` | cuts all of it into the tiles, `index.json` and `terrain.bin`: the product `map` |
| `ride-graphs` | the streets as the rider's routes |
| `archetypes` | `archetypes.csv`, every building with the rule that gave its style: to look at, not for the game; `tools/package.py` puts it where `tools/sf-rules.ts` reads it |
| `landmark-builders` | the names of the models the game can make, read from its C++ source as text; only the tests of the landmarks use them |
| `far-city` | `farmass.bin`, the blocks of the city far away |
| `landmark-places` | where the landmarks of the region stand; not in the game yet |
| `courts`, `zoo-herds` | boules, table tennis, skate parks, baseball; the herds and what they keep off |
| `places` | the lists of single places, from a hand and from steps, checked |
| `profile`, `words`, `surfaces` | what is true of the city; its texts; the surfaces of its ground |
| `town-heat` | how built-up it is, tile by tile |
| `foot-low` | heights of low footbridges |
| `land` | containers and masts on railway land |
| `ad-plan` | which poster hangs where |
| `shops-mapped`, `shops`, `building-use` | the shops on the map; with the registers of shops; what each building is used for |
| `river`, `upper`, `setts`, `building-labels` | only where a recipe adds them: the line of the river for boats; the street's level beside a lid; squares laid in setts; what a model read off photographs |

A small map has all of its city's, so that they are tried there; the first bake takes some minutes more for the C++ planners and the cuts of OpenStreetMap, later ones seconds. Its recipe takes away what lies outside it.

### How a city adds a pass

1. Write it: one file in `lib/bake/<step>/`, one function, a comment on what it changes, and a line in the `passes.ts` beside it, with what it needs and what it leaves.
2. Name it in the city's recipe, under the step that has it: `"params": {"city": {"pass-changes": {"1-city": [{"after": "bridges", "add": ["listed-walkways"]}]}}}`. The other changes: `{"drop": [...]}`, `{"replace": "rails", "with": [...]}`. A small map writes under `"2-map"`: recipes merge by these names, so it keeps what its city has.
3. What differs in a number is a parameter in `step.json`; single places are data, `runtime/data/cities/<city>/fixes/`.

`bake plan MAP` shows that only this step and those after it will run; `bake diff` what it changed.

### A new map

[NEW-MAP.md](NEW-MAP.md) tells it at length, with times.

1. Its place: `runtime/data/cities/<city>/maps/NAME.json`. Its recipe: `{"extends": "san-francisco"}`, or for a city `"extends": "standard"` with `"data"`, the folder in `runtime/data/cities`, and the `box` of `courts`. A city without herds: `"zoo-herds": []`, and out of `from-steps`.
2. Its downloads: `python3 bakery/tools/downloads.py fetch NAME --cache FOLDER`. It runs the steps of the recipe that read downloads, and those they need, in their order; takes each file they ask for from the folder, or else from the network, and pins them as `NAME/...` in the snapshots in use. It is the only thing here that may use the network. `--local`: only what osmium cuts from the extracts in `FOLDER/osm`, the network stays closed. `pin NAME`: only what lies there already.
3. `python3 bakery/sources/deposit.py`, for the indexes.
4. For a city also the sources that keep one file for each: `osm-area-CITY` (a cut of OpenStreetMap: `python3 bakery/tools/area.py NAME FOLDER` asks for a small one) and `overture-places`. Without the second, or without a register of shops: `"shops-mapped": {"without": ["overture-places"]}`, `"shops": {"without": ["registers"]}`.
5. `bake NAME`, then `bake credits NAME`.

## A step: `steps/<name>/step.json` and its code

| Key | |
|---|---|
| `does` | one sentence |
| `reads` | `{input: from}`. From is `declared:...` ("Packs and the web"), `data:...` (files of `runtime/data`, `{data}` is the city's folder), `hand:...` (hand-written data of a place outside `runtime/data`, "Data written by hand"), `map:...` (tiles of the old bake), `baked:PATH/{map}.bin` (this file of the game for each map in the recipe's `maps`: from the bake in use, or as it lies in the checkout), `source:NAME/PATTERN`, `asset:INDEX/ID`, `asset:INDEX/*` `product:<name>` or `product:<name>/PATTERN` (only these files of it, so that the step does not run again for others); a list of them, but products and files from outside in inputs of their own. `*` and `**` work in all, `{map}`, `{data}`, `{place}` and `{region}` (what `runtime/data/cities/<data>/maps/<place>.json` says) in all but products. A `?` at the end, or `{"from": ..., "optional": true}` for a product: it may be absent. For assets `{"from": ..., "files": "prod"}`, or `"source"`: only these files of each |
| `writes` | the files it makes, all of them; anything else is an error |
| `params` | `{name: {"type", "default", "does"}}`. `{param:NAME}` in `reads` is replaced by the value: so a recipe can name the source, and the step need not know a city. A list, or an object `{name: reason}`, stands for one place for each name |
| `run`, `code` | the command; every file of its code: beside `step.json`, `repo:...` or `lib:...`. With `imports:` before it (`imports:main.ts`, `imports:repo:tools/x.ts`): that TypeScript or JavaScript file and all it imports by relative path. A file whose name is put together at run time must be named. With `includes:` before it: a C++ program and all the headers it includes, below |
| `c++` | `{"headers": ["repo:runtime/base"], "flags": [], "libraries": ["z"]}`: what the compiler is told for them |
| `packages` | the Node packages it uses. It gets these and what they depend on, from `node_modules` of the checkout or of the main checkout; no others can be found. Their versions are part of the key |
| `python` | the Python packages it uses, such as `["numpy", "PIL"]`, by the names they are imported by. Then it runs with the Python and the packages of `bakery/python.txt`, and can import no others; the versions are part of the key. `bake python` puts them into the store, once for each machine (network) |
| `programs` | programs of this machine that it starts, such as `osmium`. Their versions are part of the key; the job says where each is |
| `browser` | `chromium-headless-shell`, with `playwright` in `packages`: the browser this Playwright was made for, its revision in the key. `lib/drawn.mjs` runs a drawing script with the fonts of the input `fonts` only |
| `reuses` | the step finds its earlier files in `job["known"]`, by content, so that one changed picture does not pack all again |
| `refines` | it takes what the step before it made, as the input `before` |
| `tests` | it is a test |
| `path` | folders of the checkout for Python's imports |

The program finds `$JOB`, a JSON file with the folders of its inputs, its parameters and the folder to write to. Any language will do; `lib/job.py` reads it for Python.

It runs in a **clean room**: copies of its inputs and code, an empty environment, no network, no view of the checkout, the home folder or the fonts of macOS (they change with the system; those in use are the source `macos-fonts`). So an input that was not declared fails at once. Before the first step starts, the runner finds every file, source, asset and package that any of them will need. An error stops it; there is no "warn and go on".

### Data written by hand

What people wrote about one place is an input of the step, never its `code`, and names whose it is: `"hand": ["hand:data/zones/{region}.json?", "hand:bakery/lib/city-model/regions.json#{region}?"]`. A new file of another city then makes nothing of this map run again. The folders are `HAND` in `runner/recipes.py`; a pattern there without `{region}`, `{place}`, `{data}`, `{map}` or a `{param:...}` is an error. The files keep their paths in the step's folder `in/hand`, and `lib/hand.ts` finds them there. `TABLE.json#ENTRY` is one entry of a table of all places, as the file `TABLE/ENTRY.json`: a new region in `regions.json` changes no other. Which posters hang in a city (`posters` of `ad-plan` and `upper`: a file of `runtime/data/posters`) and which lists of bridges lie on it (`bridges` of `foot-low`) the recipe says.

Shared by all maps, so a change makes the step run for each: `runtime/data/buildings/styles.json`, `park-roads.json`, `paris-looks.json`, `sf/districts.json`, `data/appearance/specials.json`, `public/facades/atlas.json`, and in `runtime/data` `regions/`, `languages/` and `landmarks/` (steps of a second, whose result seldom changes).

### What no map owns: `recipes/shared.json`

`bake shared` makes painted sheets, packed pictures and lettering for all maps; `bake shared-sounds` the sound banks, which need an ffmpeg with libvorbis (Homebrew's has none). They have no `data`, so `bake all` leaves them out. `use shared` puts in place what the owner approved, the products under `game`; `script-letters` and `landmark-letters` are made and not yet used. The scripts stay in `runtime/tools` and elsewhere: a step lays its inputs where the script looks for them (`lib/scripts.py`), and `lib/fonts.py` sees to it that text is set with raqm and with fonts of the inputs only.

### C++

`"code": ["includes:main.cpp"], "run": ["c++", "main.cpp"]`: the step is that program. Or a Python step starts it: `"code": ["main.py", "includes:repo:runtime/tests/x.cpp"]`, and `$JOB` says under `programs` where `x` is. The compiler finds the headers (`-MM`); a header of the checkout is code of the step, those of the system are covered by the compiler's version. Both the version and the flags are part of the key. A program is compiled once for each (code, compiler, flags), in the clean room, one at a time, and only when a step has to run; `bake clean` may delete it. A mistake shows the compiler's first lines.

The game's own planners read a city as the game does, from a checkout, and go on when a file is missing. `lib/planner.py` lays the inputs where they look for them and stops for every missing file that the step did not name. `foot-low`, `ad-plan`, `land` and `upper` are such steps. A recipe that has `map-today` in place of `tiles` takes today's tiles, to try them.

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
- After a new source or snapshot: `python3 bakery/sources/deposit.py` writes the indexes `cityengine-src-*` again, with credits, the tag `not-in-game` and what is sealed, and lays the files out in `assets/` as clones. What `sources/sealed-in-bucket.txt` lists is sealed in the bucket by other indexes and stays so, under the same name. A new source needs a line there. Then `assetmgr upload`, from its source (`cli.ts`): the `dist/` of 19 October cannot seal.

## A made asset

What an AI model, a person or a long render made once, as assetmgr's indexes list it (`indexes/asset-index-*.json`). The bake checks each file against its hash there and takes it into the store the first time. It downloads nothing: if a file is not here, it says so (`npx assetmgr download`). A step finds it at `<id>/<filename>`.

## Credits

The record of a bake holds maker, licence, date and address of every source and asset as they were known that day. `bake credits` goes from the game's files back through the steps and lists them; what only a test read is left out. A **gap** is one of these four missing (for our own work `generator` or `aiTool` does instead of an address), or files whose origin nobody noted; with a gap it exits with 1. After you fill a gap in a source or an index, bake again: the ID stays, the record gets a new line.

## A test

A step with `"tests": true`, named in the recipe under the product it looks at (input `tested`), or under `bake` for the whole. It notes each check with `check(name, ok, found)` and ends with `done()` (`lib/testing.py`); `note()` is for what is worth knowing but stops nothing. Results are stored and stand in the bake's record.

If one fails, nothing that needs the product is made, the bake gets no ID, and the current bake stays. Products that do not depend on it are still made and tested, so one run shows all faults. A test reads a format on its own account; sharing the writer's code finds nothing.

## Landmarks

`test-landmark-lists` looks at the map's own lists in `public/landmarks` by themselves: every model exists, no two entries want one building, every file is read. `test-landmarks` looks for the building of each entry, first in the parts of the city, then in the tiles. A landmark outside a small map is no fault; one whose place nobody knows (neither the entry nor `<region>.where.json`) is a note on a small map and a fault of the whole city.

A fault that stays for now stands in `runtime/data/cities/CITY/known/landmarks.json` with its reason; only others fail, and one that is mended is noted so that its line can go. The names of the models are the quoted words of the C++ source, so a misspelling that is itself another word there is not found.

## Packs and the web

    bakery/bake packs                     the data packs and the web files of all cities (packs-mini: of one test area)
    bakery/bake publish packs --to FOLDER

The recipe `packs` has no `data`, so it is no map and `bake all` leaves it out; `maps` says whose files it puts together. **Which files** the declarations say (`runtime/data/files`), opened by the game's own `runtime/tools/files.py`, in the clean room again. The inputs, for a step of such a recipe: `declared:made/PART` is what the bakes in use of these maps made, `declared:checkout/PART` all the rest; PART is `packs`, `web` or `rules` (what the rules read), and `declared:maps` the maps. In the record the first stand as `bake:ID/path`, so `bake inputs packs` says of every file which it is, and it changes by itself once a step makes a file. A bake of a map made from other files than lie here now stops it. Of files declared by a pattern (tiles), a map gets the bake's or the checkout's, never a mixture.

**Names.** A name with 16 letters of a hash stands for one content, for ever. Same files, same bytes: entries sorted, one date, one set of rights, no clock.

| In the folder | |
|---|---|
| `packs/<id>-<hash>.zip` | hash over all that is in it and how it was deflated; `version` in the index and in its `manifest.json` |
| `packs/<id>-<hash>.files.json` | the hash of each entry |
| `packs/index.json` | `{"format": 1, "packs": [{"id", "version", "file", "url", "bytes", "sha256", "requires", ...}]}`: from the old id to the new name. `url` is the same as `file`: what the game reads today |
| `g/files/<hash>.<ending>` | a web file as it is sent, texts and tables packed with gzip |
| `g/manifest.json` | `all` and `maps.<map>.paths`: files of lines `size name path`; `maps.<map>.tiles`: the same for its tiles, needed only while riding; `maps.<map>.start`: names to fetch at once; `headers`: type and encoding by ending |

`publish` writes the named files first, never over one that is there (another content under a name stops it before it writes anything), then the two heads, `index.json` and `manifest.json`, each in one move. It deletes nothing, and keeps each head also as `index-<hash>.json`: the way back is `publish` of the older bake. `FOLDER.tsv` says how to send each file, as `web-upload.sh` reads it. An upload must keep that order: named files with `rclone copy --immutable`, then `rclone check`, then the heads with `--ignore-times`.

The page, its scripts and the program are not in here; `runtime/tools/web-pack.py` makes them.

## Shared recipes

`shared` (pictures, letters, statues), `shared-sounds`, `shared-textures` (packed textures of the web, about 1 GB, 5 min), `shared-shaders` (about 15 min). Order: the maps and `shared`, `bake use`, then `shared-textures`. `bakery/programs.txt` names further folders to look for programs in; `"c++": {"sources": [...]}` adds source files to a program; the input `declared:checkout/web/PATTERN` gives what the web version reads.

## The store: `~/city-store` (or `CITY_STORE`)

Every content under its own hash, outside the checkout, and only once: in `kept/` sources, made assets and what `use` replaced, which nobody can make again and nothing deletes; in `objects/` all else. A step's key is the hash of its code, the program's version, its parameters and the content of its inputs; a result is only ever found by that key. Contents are checked when they are read. `--fresh` makes everything again and fails if a step gives other files than before.

`bake clean` says what it would delete, `--yes` does it: results that no current bake uses, and files of older bakes. It keeps the current bake of each map, **the record of every bake** with the exact code and data it was made from, and whatever it does not know. It never looks into `kept/`, also not with `--all`.
