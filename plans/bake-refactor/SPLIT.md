# How the old bake is cut into steps

For whoever does a cut. The why: PLAN.md. What each line of the old `bake()` does and shares: TODAY-1.md, TODAY-2.md; what it reads, fetches and writes: TODAY-3.md. **The rule of the whole job: the same files come out, byte for byte**, unless a commit says what changes and why.

## Order

| Cut | What moves | Proof |
|---|---|---|
| A | The old bake runs as **one step**, closed off: its downloads are a pinned source, no network, no clock, no random ID, no environment variables. A download it does not find is an error, never "less data". | tiles equal those of the old command; twice the same |
| B | **The tail**: from the finished package on (5823): tiles, ride graphs, far city, landmark places, river, city list. | equal |
| C | **The leaves**: shops, name plates, fringe, furniture, walls, gardens, bridge outlines, trees (4695-5007, 5543-5791). | equal |
| D | **The head**: OSM (488-669), claims and records, buildings, areas, roads, rails (670-1771); survey (1773-1956); natural ground (1957-2695). | equal |
| E | **Levels**, what is left in the middle (2696-4694, 5009-5542), stays ONE step made of passes (below). | equal |
| F | City checks go: a step in a recipe, a pass in a list, or a parameter. | equal; the name gate finds nothing |

After every cut `tools/bake.ts` is not touched: the code is **copied into `bakery/`** and changed there. The old command keeps working until F is proven on both cities; then it is deleted.

**Known differences between two runs of the old bake**, to be fixed in A: the bake ID and dates in `index.json`; `farmass.bin`, where `tools/far-massing.ts` keeps the order in which its 16 workers finish (with one worker it is the same every time: sort by tile instead). The old bake also rewrites `src/cities.json` and `public/landmarks/<region>.where.json`, which are in Git: in `bakery/` they are outputs like any other.

**The edge of the step in A**: `bake()` for one city, without audit and far city. The far city, the audits, `where.json` and the city list are steps of their own; Blender's signs are made assets. The bake ID and date are not known inside a step: they are written by the runner's record, and the step puts fixed values. Every switch from the environment keeps its default as a named constant or parameter. A missing download, also one that is "less data" or silent today, is an error unless the recipe says the map has none. The two city-data fetchers for San Francisco keep a short answer for good after failed requests: check those two downloads for completeness before they are pinned.

**B as it stands**: `city` writes the finished city in parts (`bakery/lib/bake/parts.ts` lists them), and `named-places` (the first leaf of C), `tiles`, `ride-graphs` and `river` read only the parts they need. A list that becomes a leaf's own moves from `city` to `LEAVES` in parts.ts, and what the leaf needs is handed on as candidates, before any choice is made (`HANDED`).

**C as it stands**: `ground-measured` (elevation tiles, lidar where the recipe adds it) comes before `city`; `plants`, `walls`, `furniture`, `name-plates` and `sports-grounds` after it, `tiles` reads them all. Each is a list of passes like `city`, with its own table (`bakery/lib/bake/<step>/passes.ts`) and its own `pass-changes`: a change for a pass that moved goes to the step that has it now. The name of the map stands only at `ground-measured`; the others get it from their files. A new source of heights is a step that writes the same four files (`ground-measured/files.ts`).

What the leaves choose from is `HANDED` in parts.ts. Furniture and name plates stand by the streets as they were in mid-bake (`laid-streets.json`), not as they ship: later passes move streets under and over the ground. `furniture` narrows the roads of parks on its own copy, with the same pass `park-roads` that `city` has.

Still in `city`, and why:
- `bridge-outlines`: the level of a lid comes from the streets on it, and `bridges-cleared` then takes buildings away and lifts footways: it is in the middle of streets and buildings, not after them.
- `fringe`: needs `withLevels`, a function over the records, the neighbours' storeys and the rules for styles. It can go when buildings are a step (cut D).
- `start`: builds the ride graph of the streets in mid-bake, with every field they have. It can go when it may use the streets that ship: another start on some maps, so a change to be agreed.
- finding the quay walls (`package`): the walls are asked from functions (`quayWallsOf`, the deck zones). Only the openings where a road goes through are in `walls`.

One order is different: a map of a city with bike ramps but without the river's band laid the ramps after the trees; now trees see them. No test area has such a ramp.

## Where code goes

- `bakery/steps/<name>/main.ts`: reads its inputs, calls functions, writes its outputs. Under 100 lines.
- `bakery/lib/bake/<subject>.ts`: the work, one subject a file, aim under 400 lines, a comment on top. No reading of files, no environment, no city: everything comes in as an argument.
- `src/city/`, `src/map/`: shared with the old browser game; steps import them where they are (`imports:`), and only the parts they need.
- A table of single places in code (height fixes, clay courts, closed bridges, authored ways, garden plans, deck profiles) becomes a data file under `port/data/cities/<city>/fixes/` or `places/`, with its reasons.

## What passes between steps

JSON files, one per kind of thing: `edges.json`, `buildings.json`, `areas.json`, `rails.json`... JavaScript writes and reads a number back exactly, so nothing is lost, but mind:
- `undefined`, `NaN`, `-0`, `Map`, `Set` and typed arrays do not survive: turn them into plain lists on purpose.
- Two lists that share the same objects are two copies after a read. Refer by ID.
- Large grids go as raw little-endian files with a small JSON header (`bakery/lib/bake/grid.ts`).
- The order of a list is part of its meaning (paint order, first wins, counters). Keep it.
- Functions (`quayDetail.at`, `quayWallsOf`) cannot pass. That is why levels stay one step.

## Levels: one step, a list of passes

Its passes share too much to pass through files: sets of edge objects, a ground that is a chain of functions. So the step holds them in one `State`, each pass is a file `bakery/lib/bake/levels/<pass>.ts` with one function `(state, params) => void` and a comment on what it changes, and **the recipe lists the passes in order**:

    "params": {"city": {"pass-changes": {"1-city": [{"after": "bridges", "add": ["listed-walkways"]}, ...]}}}

As it stands (cut F): the whole of `city` is passes (`bakery/lib/bake/city/`, table in its `passes.ts`, rules in `bakery/lib/bake/passes.ts`). The standard list is what every city needs. A city's recipe adds, drops or replaces under the name `1-city`, a small map of it under `2-map`; lists are applied in the order of their names, and recipes merge by name, so a map keeps what its city has. What a city's pass fills is there from the start, empty (`startState` in `state.ts`): any such pass can be left out. No pass asks where it is; what differs is a pass, a parameter (`step.json`) or data (`port/data/cities/<city>/fixes/`).

Left for later: tables of single places in `tools/` (authored ways, closed bridges, bike ramps, deck profiles, garden plans) that are looked up by the region's name, landmarks and zones by region, and `bakery/lib/bake/old-tools.ts`, which gives modules with a city in their names other names.

## Test areas

`cite-mini`, `sf-mini` and `sausalito-mini` for every cut; `bercy-mini`, `porte-versailles-mini`, `versailles-mini` before a cut is called done; both cities at the end of B, D and F. Each test area gets a recipe that extends its city's; the last three have none yet.

## The switch

Done: the recipes `standard`, `paris-centre`, `san-francisco` and the test areas are the split ones, the closed step of cut A is gone. Comparisons with the old bake go against `tools/bake.ts` itself. `plain-mini` is the test that the standard passes alone make a city. How a map is made, the list of steps and how a city adds a pass: `bakery/README.md`.

Open: `index.json` carries a stamp over the tiles, `index.json` and `terrain.bin` only, as in cut B. The old browser game puts it into the addresses of `ride-*`, `farmass.bin` and `river.json`, so a change in one of these alone is not fetched anew by a browser that has the old one. A last step cannot simply set it: `far-city` and all later steps read `index.json` and would run again or go in a circle; and `index.json` would no longer be the same file as before.

## Everything that is not a city's tiles

What there is: TODAY-4.md. In this order, beside the cuts above:

1. **Pin** what cannot be made again and is in no index: today's outputs, the raw pictures and models in ignored folders and in Downloads, and the scripts that stand in ignored folders (into `bakery/workshop/`).
2. **Packs and publishing by content**: today a zip has the same name whatever is in it, and the upload to the web compares sizes only, so a changed file of the same size stays old.
3. Steps for what a script makes from inputs we have: statues for the web, shops and uses of buildings, plans that follow the tiles (posters, low feet, upper storeys, land), pictures packed by PIL, painted sheets, sounds, web textures, sheets drawn in the browser, shaders.
4. Then the binaries leave Git (978 files the game reads, about 217 MB), once every one of them comes out of the store and the game's side has been told.

Made assets stay made assets: everything from an image or model generator, people, shop room renders, the zoo. Tables turned into C++ from the old TypeScript are source now; their generators are not steps.
