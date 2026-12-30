# BAKE-REFACTOR: the plan

Draft 3, 29 December 2026, with the owner's decisions (§14). **Work has begun, in [`bakery/`](../../bakery/README.md).**

> **Where the work happens (owner, 29 December 2026).** The new bake lives in its own directory, **`bakery/`**, on `master` (until 30 December 2026: `port-traced`), in the same checkout as the C++ game. **No other branch and no other worktree is used for it.** The two are made side by side and will become the new combined system; `bakery/` will in the end replace the old bake (`tools/bake.ts`, `runtime/tools/postbake.py` and the scripts round them). Until then the old bake stays as it is and keeps working, and the bakery does not write into the game's folders unless told to. This also lifts the earlier order "only after the runtime is at 100 %".

Written from a reading of the code; no bake was run for it. Line numbers are `tools/bake.ts` in the worktree `port-traced` (3bfecd01).
- [TODAY-1.md](../../docs/archive/plans/bake-refactor/TODAY-1.md), [TODAY-2.md](../../docs/archive/plans/bake-refactor/TODAY-2.md): every phase of today's `bake()` with what it reads and changes.
- [docs/archive/runtime/BAKE-CHOICES.md](../../docs/archive/runtime/BAKE-CHOICES.md): the 37 places where it asks which city it is in.

Words: a **step** is one program with declared inputs and outputs. A **product** is a named result that steps make and read. A **recipe** is a city's list of steps. We say "bake", never "build", because buildings are something else here.

---

## 1. The design on one page

1. **A city is a recipe.** `bakery/recipes/<city>.json` lists, for each product, the steps that make it. No step knows the city's name.
2. **A product is made by a chain of steps.** The first makes it, each later one takes it and hands on a better one of the same type. A new step in the middle is one more line in the recipe; nothing downstream notices.
3. **A step runs only when it must.** Its key is a hash of its code, its parameters and the content of its inputs. Same key: the stored result is used. Same output as before: nothing after it runs.
4. **The bake never touches the network or an AI model.** Downloads are pinned **sources**. Pictures, statues and labels made by AI are stored **made assets**. The bake only reads them.
5. **Every file is named by its content.** A release is a list of "this path is that content", with one bake ID.
6. **Every source and asset carries maker, licence, date and URL.** Credits for a bake come from walking back from its files.
7. **Four kinds of file**: source, made asset, intermediate, release. Only intermediates may be deleted freely.
8. **Testing is part of baking.** This is CI for assets: tests are steps, on intermediates as well as on the end, and nothing untested is passed on.
9. **Every bake can be traced**: which steps, which versions, which settings, which input files, all with hashes.
10. **The game does not change** at first. The bake writes the same tiles to the same paths.

```
 sources (pinned)      made assets            hand-written data
 OSM, lidar, records   statues, labels,       city, region, language,
        |              pictures, sounds       zones, landmarks, fixes
        +---------------------+----------------------+
                              v
     PLAN (flat)  ->  GROUND  ->  LEVELS  ->  DRESSING  ->  GAME FILES  ->  PACKS  ->  RELEASE
     roads, areas,    bare        heights of   trees,       tiles, ride      zips,      manifest,
     buildings,       earth       roads, decks furniture,   graphs, far      web        credits,
     rails                        and tunnels  shops        city             files      checks
```

---

## 2. What is wrong today

**Shape**
- `bake()` is one function of about 5,400 lines. Some 28 passes write street heights, about 20 write the fine ground.
- Ground and streets form a loop: streets are levelled from the ground, the ground is carved to the streets, the streets are lifted again.
- The rest is scattered: `postbake.py`, about 40 bake, pack and table-making scripts in `runtime/tools`, `tools/river.ts` by hand, jobs on ml1 and the builder. Nothing knows the order between them. The game reads the output of all of them.
- About 90 environment variables can change the result; none is recorded.

**Faults found while reading** (each disappears in the new design; none is fixed now)

| Fault | Where |
|---|---|
| About 20 failed downloads only warn, or say nothing, and the city ships with less in it | TODAY-1 §3a, TODAY-2 §3 |
| A failed page of San Francisco's parcel records is cached as the end of the list, for good | `tools/sf-parcels.ts` 38-55 |
| Baking a Paris test area overwrites `public/landmarks/paris.where.json`, in Git, with that small area | `tools/landmark-where.ts` |
| Two cities baked in one run: the second can get the first one's tunnel lids | 64-66, `tools/tunnels.ts` 692 |
| A crash at the wrong moment leaves a new package beside old tiles, and the freshness check accepts it | 5836 |
| The last check runs after the good files are replaced | 5880 |
| `river.json` is not made again by a bake | `tools/river.ts` |
| San Francisco's zero height is the ground at its start point, so a terrain tweak there moves the whole city | 2474 |
| Edge numbers are a counter: one new OSM way renumbers every later edge | 869 |
| Building styling exists twice and the copies differ (ways, relations) | 1155, 1488 |

**Assets**
- 1,916 binary files are in Git, 432 MB (194 MB are reference photos in `docs/landmarks/refs`).
- `cache` holds irreplaceable downloads, paid AI answers, bake backups and scratch in one folder.
- Generated lists sit among hand-written ones: `places/foot-low.json` and `places/building-labels.json` are written by tools.

---

## 3. The parts

### 3.1 Where things live

| What | Where | In Git? |
|---|---|---|
| Runner, step code, product types | `bakery/runner/`, `bakery/steps/<name>/`, `bakery/types/` | yes |
| Recipes, for cities and test areas | `bakery/recipes/<map>.json` | yes |
| City, region and language data, zones, fixes | `runtime/data/...` (as now) | yes |
| Source list (URL, licence, date, hash) | `bakery/sources/*.json` | yes, text only |
| Made-asset lists | assetmgr indexes, `indexes/` | yes, text only |
| Release list | `bakery/releases.jsonl` | yes |
| **The store**: all file contents, by hash | `~/city-store/`, outside every worktree, path in one setting | no |

The store is outside the checkout so that worktrees share it on purpose, and deleting one loses nothing.

### 3.2 A step

A folder with a `step.json` and the code, in any language:

```json
{
  "name": "ground-ign-lidar",
  "does": "Lays IGN's lidar ground over the coarse ground, where there is lidar.",
  "refines": "ground/survey",
  "reads": {"lidar": "source:ign-mnt"},
  "params": {"blendMetres": {"type": "number", "default": 12}},
  "per": "cell", "margin": 40,
  "run": ["node", "main.ts"],
  "code": ["main.ts", "../../lib/grid.ts"],
  "needs": {"memoryGB": 2, "cores": 1}
}
```

- **The contract is one JSON file.** The runner writes `job.json` (paths of the inputs, values of the parameters, paths for the outputs) and starts the program. That is all a step sees, so Python, TypeScript and C++ are equal.
- **Clean room.** Empty environment, no network, a fresh output folder. An error means the step failed: there is no "warn and carry on". A step may say `optional` for an input; absence is then visible in the plan before the bake starts.
- **Undeclared reads are errors.** A strict mode (macOS `sandbox-exec`, Linux `bwrap`) lets the step read only its inputs, its code and its tools. It runs whenever a step changes and before every release.
- **Tools are inputs too**: versions of Node, Python packages, osmium, the C++ compiler and Blender are part of the key. Fonts come from the store; today `letters-bake.py` uses the Mac's own.
- **Code hash**: for TypeScript the bundled file, for Python the modules it imports, for C++ the sources and headers the compiler lists. The runner works these out and complains if `code` disagrees.
- **C++ steps** link `runtime/geo`, for work that needs the game's own rules. A game change reruns such a step only if a file it includes changed, and what follows only if its output changed.

### 3.3 A recipe

```json
{
  "extends": "standard",
  "products": {
    "ground/survey":     ["ground-terrain-tiles", "ground-ign-lidar"],
    "buildings/records": ["records-apur"],
    "buildings/plan":    ["+", "buildings-missing-from-osm"],
    "levels":            ["+", "levels-seine-band"],
    "park-fences":       ["park-fences"]
  },
  "params": {"levels": {"mergeBridgeLanes": true, "tunnelLids": true}}
}
```

- `standard` works for any city with only OSM and world-wide ground data. `"+"` means "the standard chain here", and steps can go before or after it.
- A product no recipe names is not made. A reader must have declared it optional, or the plan fails at once.
- A test area (`cite-mini`) is `{"extends": "paris-centre", "box": ...}`. It gets its city's data, zones and zero height; today it silently misses some.

**How the 37 city tests go.** Three answers, tried in this order:

| Answer | When | From BAKE-CHOICES |
|---|---|---|
| **Right everywhere**: drop the test | the rule is general | eaves of lean-to roofs (1660). To try, falling back to a parameter: room under decks (3914), houses under decks (5462), foot ways on tracks (5102), roads meet decks only upwards (4175, 5053) |
| **A step in the recipe** | other data, or a piece of work of its own | APUR and San Francisco records (995, 999, 1075, 1268, 1599, 5170), IGN lidar (1928), BD TOPO decks (3874), La Défense (2479, 3891), lower quays (2709), laid bridge ends (3136), bridge plates (3618, 3765, 3864), own rail levels (1735, 3867, 4478), park fences (5567), traced gardens (5622), houses inside a river bridge's outline (5682) |
| **A parameter** | the same work, another number or a switch | disused rails (629), cobbles (904), storey height (1055), parking lanes (1292), fine ground by rails (2684), straight funicular (3211), merged lanes (3591), deck stairs (3900), foot-bridge ramps (4034, 6581), lids (4092), tree cap (5711, 6632), garden paths (7114) |

**The gate:** steps get no city or region name in `job.json`, and `city-names.py` is extended to `bakery/` with an empty allowlist. Street-name patterns such as `Quai ` count as city names.

### 3.4 Zones

A zone is a ring with properties, as now (`data/zones`), and becomes the only way to say "different here".

- **Parameters by place.** Every step parameter marked `byZone` can be set in a zone: `{"ref": "chinatown", "props": {"signs.language": "zh-Hant"}}`, `{"ref": "buttes-chaumont", "props": {"ground.smoothing": "none", "ground.step": 1}}`.
- **Steps by place.** A chain entry may be `{"step": "ground-fine-lidar", "in": "zone:presidio"}`. The runner checks that nothing changed outside the zone and its margin.
- **A list of all properties** says which step reads each. An unknown one is an error. A step's key holds only the properties it reads, so new trees in a zone do not touch the terrain.
- **Order**: the higher priority wins, then the city's over the region's. Equal and overlapping is an error.
- **Fixes** (one house's height, one survey mistake, one clay court) are small records in `cities/<city>/fixes/`, each with a reason and a date. They replace tables in code such as `HEIGHT_FIXES`, `CLAY_PITCHES`, `SURVEY_MISTAKES`, `REGION_WAYS`, `PARIS_STANDS`. A fix whose target is gone is reported.

### 3.5 The four kinds of file

| Kind | Examples | Kept |
|---|---|---|
| **Source**: downloaded, unchanged | OSM extract, lidar, BD TOPO, tree and shop registers | always; also in R2, because "latest" changes and cannot be fetched again |
| **Made asset**: made once by AI or by hand | statues, facade labels, FLUX pictures, people, sounds, shop rooms | always; in R2 through assetmgr |
| **Intermediate**: a step's output that is no game file | clean OSM, ground grids, street heights | may be deleted at any time; the bake makes the same again |
| **Release**: what the game reads, manifest, credits, check report | tiles, ride graphs, packs | every published or pinned one; older local ones go |

- The runner records the kind. Nobody guesses from names.
- `bake clean` lists what would go and how much that frees, deletes intermediates that the current bake of each city does not use (`--all`: every intermediate), and never touches the other kinds or a file it does not know.
- Anything still referenced by a kept release or pin stays.

---

## 4. When something runs

**Key** = hash of (step code + tool versions + parameters it reads + content of its inputs). The store keeps "key → output hashes".

- *Changed step*: only it and what follows. *Changed input*: the same. *Changed comment*: nothing in TypeScript, where the bundle is hashed without comments; elsewhere the step runs, but its output is the same, so nothing after it does.
- **By cell.** Steps marked `per: cell` run for each 1 km square, reading `margin` metres of the neighbours. Only squares whose input changed run again. Others are `per: city`.
- **Stable names** make this work. A street is named by its OSM nodes (`s<a>-<b>`, already in MAP-FORMAT §9), an APUR building by the register's own number or a hash of its outline, an invented thing by step and place. No counters.
- **The zero height is written down** in `city.json`. San Francisco's is frozen at today's value.
- **Safe to stop.** Steps write to a temporary folder; a result counts only when complete. A new bake never overwrites the old one: "current" moves at the end, if the checks passed.
- **`bake plan`** says what would run and why, before anything does.

### What small tweaks cost

| Tweak | Runs again |
|---|---|
| Add or edit a landmark | claims, the tiles it stands in, its files, manifest |
| A building's look | building list, its tiles |
| Trees or furniture in a zone | that step in those squares, their tiles |
| **Terrain in a park** | natural ground in those squares, then the levels step, then only the squares whose ground or streets really changed. Trees, gardens, furniture and shops do not run: today's code for planting and gardens reads no heights |
| A new OSM extract | nearly everything |

Aims, not measurements (a full Paris bake took 34 to 87 minutes in our notes): landmark under 1 minute, terrain tweak under 10, San Francisco terrain under 5. Phase 1 measures each phase. The levels step is the slow part of a terrain tweak until it is split by area (phase 5).

**Saved results, carefully** (decided: this replaces the rule of 30 October against saving computed values). What keeps old results from slipping in:
1. A result is found only by the hash of everything that went in, never by a name or a date.
2. The strict mode (§3.2) fails a step that reads something it did not declare, so the hash cannot miss an input.
3. The store checks a file's hash when it is read; a damaged or edited one counts as missing.
4. Stored files are read-only, and no step ever patches an old result.
5. `bake CITY --fresh` ignores the store and must give identical files. It runs before every published release.
6. Deleting all intermediates is always safe.

If rule 5 ever fails, the step at fault is marked "never stored" until it is mended.

---

## 5. Products and steps

First list. "Today" shows where the work is now. *Italics* = only in some recipes.

### Plan: the flat map, no heights
| Product | Steps | Today |
|---|---|---|
| `osm/raw` | cut the pinned extract to the box, in one go | 493-550 and the Overpass queries scattered after it (13 different ones in all) |
| `osm/clean` | stairways, authored ways, near misses joined, bad tags mended | 513-616 |
| `buildings/claims` | which outlines and parts are one building (§6) | 670-862 |
| `buildings/records` | *records-apur*, *records-sf-rolls* | 986-1013 |
| `buildings/plan` | height, use, style, attributes, in one path for ways and relations; *missing from OSM* | 1014-1283, 1484-1661, 5162-5244 |
| `areas` | parks, squares, courts, water, sea; zone ground covers | 1294-1483, 3525-3581 |
| `roads/plan` | split at junctions, surface, width, paint, fitted between houses, passages, park rules | 864-974, 1284-1292, 1680, 4920 |
| `rails/plan` | tracks and what became of them | 617, 1725 |

There is no loop between roads and buildings: widths need only building outlines, which come first.

### Ground and levels
| Product | Steps | Today |
|---|---|---|
| `ground/survey` | terrain tiles, *IGN lidar*, *San Francisco lidar*, survey mistakes | 1773-1956, 2158, 5839 |
| `ground/natural` | houses and bridges taken off, smoothing by zone, levelled grounds, pond, river and sea beds | 1957-2636 |
| `levels` | one height for each point of a street, path and rail; what is a deck, tunnel, lid or cut; bridge ends. *Seine band*, *BD TOPO decks*, *own rail levels* | 3130-4694, 5009-5500 |
| `ground/shaped` | the ground fitted to the streets, cuts carved | mixed into the same lines |
| `surfaces` | decks, plazas and tunnels as polygons and ribbons with heights | `postbake/surfaces.py` |
| `walls` | quay, retaining and trench walls | 2696-3128, 5422-5614 |

**This is what breaks the loop**: the streets' *plan* comes first, then *natural ground*, then *levels*, then *shaped ground*. Each is written once and never changed by a later product.

### Dressing
`furniture` (4832-5007) · `gardens` (5615) · `trees` (5703) · `bridges` (5641) · `far-buildings` (4759) · `shops` (4695 and `tools/poi/build.py`) · `building-use` (`building-use.py`) · `name-plates` (4730)

### Game files
| Product | Today |
|---|---|
| `tiles`, `terrain` (map format v3, unchanged) | 7027, `v3-writer.ts` |
| `ride-graph` | 7110, `rides.ts` |
| `far-city`, `landmark-where`, `river`, `city-list` | four child or manual tools |
| `profile`, `words`, `places` | `postbake.py` |
| `upper-ground`, `land`, `ad-plan`, `foot-low` | C++ on ml1 or the builder; their results are committed or lie in `runtime/build/live` |
| `pictures`, `models`, `people`, `cars`, `sounds`, `signs`, `surfaces-scanned`, `shaders` | pack scripts in `runtime/tools` and `tools` |
| `packs`, `web` | `build-packs.py`, `web-pack.py`, `files.py` |

The game's declared files (`runtime/data/files/*.json`) stay the list of what a release must hold: a declared file that no step makes is an error, and so is a made file that nobody declares.

### Product types
Each has a short written format and a checker in `bakery/types/`. Two basic forms, readable from all three languages without a library: **records**, one JSON object a line, sorted by name; and **grids**, raw little-endian numbers with a small JSON header. Measures are rounded (1 cm for positions and heights) where they leave a step, so that a last-digit difference between machines does not travel.

---

## 6. Buildings

**One building, one record, one owner.** `buildings/claims` gives every OSM outline and part to exactly one record.

```json
{"id": "b72055805", "claims": ["w72055805", "w72055806"], "outline": "osm",
 "how": "generic", "style": "postwar", "levels": 6, "height": 19.5,
 "attributes": {"wall.colour": "#cfc6b4", "balconies": "iron", "ground.use": "shops"},
 "from": {"height": "records-apur", "wall.colour": "label:paris-looks"}}
```

- `claims` may name one outline, a part, or several of both. Two owners for one is an error, with both names. A claim that no longer exists in OSM is an error.
- `outline` is `osm` by default, so no renderer needs to know the shape. In the rare wrong case it is a hand-drawn ring from `fixes/`.
- `how` picks the renderer:

| `how` | Plan |
|---|---|
| `generic` | OSM plus attributes; most of the city |
| `look` | not a kind of its own any more: a generic whose attributes come from a table |
| `simple` | kept readable, retired city by city; the report counts them |
| `kit` | retired: single-facade specs become attributes or styles; the few real ones become landmarks or BML |
| `bml` | reserved for the modelling language; the record then names a spec file |
| `landmark` | names a C++ builder |

- **Attributes** replace Paris's "dress", San Francisco's appearance answers and hand looks with one vocabulary, `runtime/data/attributes/building.json`: name, type, allowed values, what it means. Order of who wins: hand, landmark file, label from a photo, city record, OSM tag, zone, region. `from` keeps the answer, so `bake why b72055805` can say it.
- The labels are **made assets** (Haiku read photos: 10,605 Paris buildings). The guesses for the other buildings (`tools/appearance/impute.py`, a trained model with seeded draws) can differ between library versions: treat them as a made asset too.
- **Landmarks come last.** Today their files are read while base buildings are made, so adding one can change that layer. In the new order `buildings/plan` ignores them; claims are laid over it when tiles are written. That is what makes them cheap.
- **Landmarks and the game version.** A step lists the builders in the C++ sources. The manifest says which the bake needs. A missing one fails the check; the game can also say "this map needs a newer app".
- **Shops stay separate**: a shop is a point with a trade and a name, joined to a building's street front late.

---

## 7. Sources, made assets, credits

### Sources
`bakery/sources/<name>.json`, one entry a snapshot:

```json
{"name": "osm-ile-de-france", "snapshot": "2026-10-29", "accessed": "2026-10-29",
 "url": "https://download.geofabrik.de/europe/france/ile-de-france-latest.osm.pbf",
 "sha256": "...", "bytes": 339880000, "maker": "OpenStreetMap contributors", "license": "ODbL-1.0",
 "credit": "© OpenStreetMap contributors", "redistribute": true}
```

- `bake fetch` is the only thing that uses the network, and only when asked. A partial download is an error. A refresh is a new snapshot, and the diff of the source list shows it in Git.
- **One OSM vintage for a city.** The hundreds of cached Overpass answers go; every query becomes a cut of one pinned extract.
- Small tiles (lidar, terrain) are bundled by area: assetmgr advises a few thousand assets an index at most.
- **Every source in use has its own copy in R2** (decided), so a provider changing or removing a file cannot change our bake. The bake reads our copy, never the provider's.
- **Every input file has a stored hash** (decided): sources, made assets and hand-written data alike. It is checked before a bake uses the file; a mismatch stops the bake. The manifest lists them all, so two bakes can be compared input by input.
- `redistribute: false` keeps a file out of the public bucket; it then needs a private place in R2.

### Made assets
Everything an AI model, a person in Blender, or a long render made. The maker scripts move to `workshop/` and are never called by the bake. They end in `assetmgr add`, with tool, model, prompt, seed, and the source photos' own maker, licence and URL.

To move there: statues (Modly, Tripo), facade labels and guesses, murals, posters, magazine covers, truck sides and food (FLUX), buskers and voices, shop rooms (Blender render), 3D sign lettering (Blender, run *inside* today's bake at 984), people and cars.

Shrinking, recompressing and packing them **is** the bake's work: raw GLB (made asset) → `models` step → the file the game reads.

### Credits
- Required for every source and asset: **maker, licence, date accessed, URL**; for AI work also the tool and its input pictures. A release with a gap fails.
- `bake credits <bake ID>` walks from each file back to its sources and writes `CREDITS.json` and the page. `bake inputs <bake ID>` gives the full list of inputs. Both read records only and take seconds.
- A step that picks a few items from a large set says which, so we credit what is in the game, not the whole library.
- I read "CC-BY-NA" as all Creative Commons licences that ask for credit (BY, BY-SA, BY-NC and so on). ODbL, Licence Ouverte and the others are listed as well.
- It replaces the hand-written table in `credits-page.py`.

---

## 8. Releases, names, R2

**Bake ID**: `paris-centre-43-7f3a9c21`. A running number for people, then eight characters from the manifest's hash, so two machines cannot make the same ID for different bakes. A bake that changes nothing gets no new ID. No date or ID goes *into* tiles, or every tile would change every time; dates stand in the manifest.

**Record** (owner: "what steps, and what versions, and what input files with their hashes"). For each bake: the content hash of each file; for each step its key, the hashes of all its code files, the version of its program, its parameters, and every input file with its hash; test results; Git commit, and whether there were uncommitted changes. The code and the hand-written data are kept in the store too, so the record can be opened even if they never were committed. `bake trace ID` shows it, `bake trace ID FILE` for one file of the game, back to the sources. Records are never cleaned away. Later it also names sources, assets and the landmark builders needed. A bake from uncommitted code can be ridden but not published.

**Names**
- In R2 a file is `o/<first 2>/<32 hex>.<ext>`, served as "keep for ever". The same content is stored once, also between bakes and cities.
- Only `index.html` and one small `current.json` keep their names, served "always ask". The browser cannot show an old file under a new bake.
- Today one stamp covers the whole version, so any change makes a browser fetch everything again. With content names it fetches only what changed.
- The game asks for a path and `datafs` looks it up in the manifest: one change in the C++ code, in phase 6. Paris has 12,901 files in its basic pack; at 16 bytes a hash the table is about 200 KB.
- On the Mac `bake use <ID>` lays the files out at today's paths as copies that take no space (APFS clones), so game and tools work unchanged.

**Buckets**
| Bucket | Holds | Through |
|---|---|---|
| `assets` | sources, made assets | assetmgr indexes |
| dash | release files, manifests, packs, the program | assetmgr's upload code, with the manifest as the index |

assetmgr needs three additions: a type for plain data (today 2d, 3d, audio, movie), date and licence *required* for our indexes, and upload from a manifest to a second bucket. Publishing order: contents, manifest, then `current.json`. Going back is pointing `current.json` at an older manifest.

**No binaries in Git**: a check in `check.sh` and a commit hook refuse them (by content, not only by ending), and text files over 1 MB without an exception.

---

## 9. Tests, without the game

**Tests are first-class steps** (owner, 29 December 2026: "this really is a lot like CI/CD, but for assets, not code").

- A test stands in the recipe under the product it looks at, or under `bake` for the whole. It has inputs, parameters, a version and a stored result like any step, so it runs again only when what it tests, or the test, has changed.
- It runs **before anything reads the product**. If it fails, what depends on the product is not made, the bake gets no ID and the current one stays. What does not depend on it is still made and tested, so one run shows every fault.
- Results stand in the record of the bake.
- A new step comes with a test. A fault found by riding becomes a test before it is mended.

What they look at:

- **Form**: every product fits its type; every declared file is there; sizes within limits.
- **Sense**: streets meet at one height; no slope over the limit without stairs; room under decks; tiles agree along their edges; the ride graph hangs together; no water uphill; no building owned twice; every landmark found its building.
- **Against the last release**: counts and sizes per square. More than a set change must be accepted by name (`--accept trees`). This is what catches "a download failed and the trees are gone".
- **Pictures**: a flat map of each product as a small PNG (from `level-map.ts` and the devmaps), and the difference between two bakes.
- **Repeat**: a sample of steps runs twice, and once on Linux; the files must be equal.

`bake all` bakes and tests every map. `bake diff A B` lists what changed, by product and square.

---

## 10. Commands

```
bake CITY                 what is needed, then checks            bake why CITY THING    who decided this, from what
bake plan CITY            what would run, and why                bake inputs ID         every input
bake CITY --to PRODUCT    stop there                             bake credits ID        credits as JSON and page
bake CITY --fresh         ignore stored results                  bake fetch SOURCE      the only command that downloads
bake tests ID             what was tested, what was found        bake use ID            put a bake in the game's folder
bake trace ID [FILE]      steps, versions, settings, input files
bake diff A B             two bakes compared                     bake clean             delete intermediates
bake publish ID           to R2, asks first
```

The runner is our own, in Python with the standard library only. I looked at the obvious alternatives by what they are made for: Make and Ninja go by dates; Snakemake and DVC know steps and files, but not chains, zones, squares or credits, so we would write those anyway; Bazel is a heavy guest in a small project. Ours should stay under about 1,500 lines; if it grows past that, look again.

**Other machines, later.** A step sees only its job file and files named by hash, so "run it elsewhere" is: send what is missing, run, fetch the results. The Mac has 24 GB: the runner starts steps by their stated memory. Before a step may run on both kinds of machine it must pass the repeat check on both; until then its key includes the machine type.

---

## 11. Decks, plazas, tunnels, bridges

The plan does not solve these, but makes room for it:

- `levels` and `surfaces` are products with written types, so a better method replaces a step, not 28 passes.
- Seine study §6 (`docs/archive/SEINE-MULTILEVEL.md`) already describes that method: the ground is only open ground and may have holes; all streets are solved together; decks, walls and lids follow from height over ground.
- `surfaces` becomes the one answer to "what can I stand on here". `runtime/SURFACES.md` counts three terrains and a street height kept in three places today.
- First, today's code goes in **as it is**, as one large step. Its middle (3599-4466) shares objects by identity and should not be cut before it is replaced.

### What the game needs from surfaces (from the runtime's side, 29 December 2026)
Measured in `runtime/SURFACES.md`; the game reads `post/surfaces.bin` (`runtime/geo/surfaces/file.hpp`). For the levels work, not for the refactor. The format does not change without telling the runtime's side first.
- **Plazas**: a street's edge and the plaza's plane agree at the kerb. Today carriageways stand up to 0.9 m over the squares they cross, and 867 large paved areas of Paris are no planes.
- **Holes**: ring, floor height, and whether closed for wheels but open to the eye (glass above). A hole is then no longer also a pit in `terrainTweaks`.
- **Decks and tunnels**: ribbons that meet the street at the same height at both ends, clear height for tunnels (a bus needs 4.5 m), and explicit mouths.

### Later: an acid test city
Wanted by the owner (29 December 2026), who leans towards making it **after** the new tile format. An invented map of about 500 x 500 m that has every feature at once, so that one bake of a minute and one short ride show what a change broke.
- A hand-written map file and invented ground (hill, river, cliff, flat). It is a map like any other: a place file, a recipe, and a source of its own.
- One block a subject: two-level bridge, tunnel, lid over an underpass, raised deck, stairs, funicular, bike ramp, tram and rails, river with quays and boats, sea, market, park and garden plan, each kind of building, roof, shop, tree and sign, a few landmarks.
- The same city in several dresses: French, North American, later Japanese with left-hand traffic.
- A list that the bake checks itself: every pass and every kind of object occurs at least once. A new feature without a place in the city fails the test.
- The game's half: a fixed ride and fixed pictures.
- It does not replace the real small maps: invented data is never as untidy as real data.
- **Inputs**: height tiles; one OSM file; a list that puts a few real landmarks at invented places; one or two entries in each hand-written list of a city; a few lines of a shop register; a profile (language, traffic side, styles). All written by one short script from one description ("street from here to there, 12 m wide, under this one"), so that they agree, or disagree on purpose. An ordinary city to the bake, with sources of its own.
- **No invented national survey.** BD TOPO exists for France only (owner), so its passes are tested on real small areas of Paris. The acid city has terrain and OSM alone, as most cities will, with the passes for bridges, lids, sunk mouths and stacked roads that can do without a survey switched on. The question it answers: are these good from OSM's `bridge`, `tunnel` and `layer` alone? Tokyo depends on that. Several of these passes are in the Paris recipe only today; which of them need the survey is to be sorted out first.
- A better source somewhere (PLATEAU in Japan, lidar in Canada) gets its own pass and its own small real area.

### Later: tiles, bake and game redesigned together
The owner wants this for a clearer split of concerns, but **only after both the bake and the game are modular**. Until then no format change, and placement rules stay where they are. Study: [LATER-TILES.md](../../todo/TILES-LATER.md) (one "structure" object per bridge, deck or tunnel; places of kiosks, benches and the like baked as kind, x, z, yaw, seed; four tile fields that no C++ reads).

The owner's reasons to decide something while the game runs, as passed on by the runtime session (its notes in brackets):
1. There are very many of them, or it equals the ground, like most heights.
2. It moves. [Routes and home spots can still be baked.]
3. It is tuned often while developing, like landmark places. [As an override then; a release has it baked.]
4. It crosses tile edges, like routing. [Open: the bake sees the whole city, so only routing need stay.]
5. It is seen from everywhere, like the skyline. [Open: one file a city from the bake.]
6. [Not from the owner: it depends on the device or the moment, such as quality, time of day, weather.]

4 to 6 are not decided. Known oddity: `ad-plan`, `foot-low` and the like compile the game's own rules in the bake. Better to bake doors and shop fronts as facts first than to add more such steps.

### Later: how heights could be solved (an idea, not part of the refactor)
The owner's problem: roads should flatten terrain, terrain should guide roads, plazas are flat by order, tunnels and bridges change the ground at their ends, lidar is bad round bridgeheads, some areas need finer ground, and paths follow the ground except where they do not. Untested proposal:

1. **Order first, from the map**: what crosses over what, and what joins what. These are yes/no facts; hand data settles the doubtful ones.
2. **Then one least-squares solve for streets, rails, plazas and decks together.** A street has a height along its line and a small sideways tilt, so it cannot dip across. A plaza is a plane, a junction a small one. Lidar pulls with a **trust** value: high in the open, low under bridges, roofs and trees and near quays. Joints share a height; crossings keep their clearance. Steepness is a soft wish, or San Francisco's real hills would be flattened.
3. **Then the ground**: lidar plus a smooth correction that is exact at streets and plazas and fades with distance. Two plazas side by side get a slope between them, or a wall or steps where a slope would be too steep.
4. **Structures follow from the result**: deck, wall, cut, portal, hole.
5. **A path has no height of its own.** It names the surface it is on (ground, plaza, deck, tunnel) and takes that height.

A bridgehead is then a place of low trust, not a special case. Fine ground is only a finer grid in step 3, because the correction is smooth. Large leftovers of the solve are a list of places where map and lidar disagree.

Hardest part: map lines a few metres off, which read the quay above instead of the road below. That is a choice between two levels, which least squares alone cannot make.

**What the refactor must do so that this stays possible**
- `ground/survey` is never altered by streets, and gets a trust grid beside it (`ground/trust`).
- Hand data states facts ("this plaza is flat at 34.2 m", "this joins that"), not edits to a grid.
- `levels` says for each piece of street or path which surface it is on.
- A set of hard places with known right heights (Pont Neuf, Alma, La Défense, Golden Gate Park, a steep San Francisco junction) becomes a check now, and judges any later method.

---

## 12. The next cities as tests

**Montréal is a small test area, not a city to ship** (decided): a challenge to show that the design is flexible enough. It stays out of the menu (`"map": false`) and gets no landmarks. It tests mixing: French words, North American roads, Québec's own signs. It should need **no new code outside `bakery/steps/`**: a recipe, a box, the existing `quebec` region and `fr-CA` words, and at most two steps (its lidar ground, its building records).
The city publishes [aerial lidar (2015)](https://www.donneesquebec.ca/recherche/fr/dataset/vmtl-lidar-aerien-2015), [3D buildings (2020)](https://www.donneesquebec.ca/recherche/dataset/vmtl-batiments-3d-2020-maquette-lod2-avec-textures) and [property units](https://www.donneesquebec.ca/recherche/dataset/vmtl-unites-evaluation-fonciere), listed as CC BY 4.0. I found storeys among the property fields, but could not confirm a construction year, which decides how well styles by age will work.

**Tokyo** tests everything else: own sources for ground, heights and rails, decks everywhere, shops above shops, driving on the left, and a map too big to hold at once. It must not start before levels are done by area (phase 5).
Two licence questions to settle first:
- PLATEAU's 3D buildings: the [Japanese government catalogue](https://data.e-gov.go.jp/data/en/dataset/mlit_20211007_0032/resource/e59f6f91-fd87-4bc3-bd71-c168749e93cf) and the [OpenStreetMap wiki](https://wiki.openstreetmap.org/wiki/MLIT_PLATEAU) name different licences.
- The national ground model: [the survey office's rules](https://www.gsi.go.jp/LAW/2930-index.html) ask for approval for some uses and only a credit for others; publishing derived ground needs a check.

---

## 13. The order of work

Each phase leaves a bake that works. **Rule for phases 1 to 4: same files as before.** We compare every tile byte for byte on six test areas (`cite`, `bercy`, `porte-versailles`, `versailles`, `sf`, `sausalito`) after each cut, and on both cities, with `world-snap`, at the end of a phase. An intended difference gets its own commit and note.

| Phase | Work | Done when |
|---|---|---|
| **0. Before the old bake goes in** | **Join the two lines of work** (the runner and the post-bake steps do not wait for it): the main checkout has bake commits that port-traced lacks and 161 changed lines of `bake.ts` not committed; today's maps came from there. Save the current maps as the yardstick. | one branch; its bake of `cite-mini` equals the map we ride |
| **1. Runner, old bake inside** | Runner, store, kinds, `plan`, `clean`, `use`. Pin sources. Take date and random ID out of the files. **The whole old bake is one step** without network, `postbake.py`'s four are the next, then river, far city and where. Manifest, bake ID, first credits, first checks. Time every phase. | a second bake runs nothing; `--fresh` gives equal files; no network |
| **2. Assets in order** | Made assets into assetmgr with full credits; maker scripts to `workshop/`; binaries out of Git, with the gate; pack scripts become steps. | no binary in Git; a fresh clone bakes; credits have no gaps |
| **3. Cut the tail** | From the "package complete" line (5823): tiles, rides. Then shops, furniture, fringe, bridges, gardens, trees, walls. Landmarks come last. Stable names, split by square. | a landmark reruns only its tiles; the first tweak aims measured |
| **4. Cut the head** | OSM from one extract, survey, claims, records, buildings in one path, roads, natural ground. The 37 tests go. Recipes, zones, fixes. | the name gate is empty for `bakery/`; **a small Montréal test area bakes from a recipe and can be ridden** |
| **5. Levels** | Split "natural ground → levels → shaped ground"; the solver and surfaces, by area. **Output changes on purpose**, judged by checks and by riding. | terrain tweak under 10 minutes; decks and tunnels in one list |
| **6. Publishing** | Content names in R2, manifest in `datafs`, `publish`, going back. | a one-tile change uploads and downloads one tile |
| **7. After** | One attribute vocabulary, `simple` and `kit` retired, BML; other machines; Tokyo; then the compact tile format. | |

**Where it stands**: [STATUS.md](STATUS.md).

- Phases 2 and 6 touch other files than 3 and 4 and can run beside them.
- The old commands work until phase 4 ends, then `tools/bake.ts` is deleted.
- Two cuts need care: `quayDetail.at` is a chain of functions, not data, and must be sampled to a 1 m grid; and the survey-mistake edit (5839) must move before the package, which changes files on purpose.

**Main risks**

| Risk | Answer |
|---|---|
| Old results cannot be repeated, since caches come from different days | freeze today's cache as the first snapshot; move to one extract later, as its own change |
| The runner becomes a project of its own | size limit; phase 1 with a single big step |
| Mac and Linux differ in last digits | rounding; no fused multiply-add in C++ steps; the repeat check |
| Steps too small, so files cost more than work | cut only where little passes over (TODAY-1 §5, TODAY-2 §5); Paris's whole package is 246 MB of JSON |
| Phase 5 never ends | it is behind a recipe line: each city switches when better |

---

## 14. Decided by the owner, 29 December 2026

1. **Intermediates are saved between runs**, if we are careful: the six rules in §4.
2. **The two lines of work must be joined.** The unfinished work in the main checkout is committed on its branch first, then its bake commits come into port-traced. This is the first job of phase 0.
3. **Reference photos** leave Git. Free ones go to the assets bucket, the rest stay on the owner's disk. They may never be used again, so this is a plain move: no sorting or captioning beyond maker, licence and URL. Those without a known licence are not uploaded.
4. **Git history stays as it is.**
5. **Sources are copied to R2, and every input file has a stored hash** (§7).
6. **Montréal is a small test area** at the end of phase 4, not planned for shipping (§12).
7. **The work is done in `bakery/` on `master`**, beside the C++ game, with no branch or worktree of its own (see the top).

Still open: the licences for Tokyo's data (§12).
