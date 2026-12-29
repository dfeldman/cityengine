# BAKE-REFACTOR: where it stands

Kept up to date after every commit of weight. The plan: PLAN.md. How the old bake is cut: SPLIT.md. The goal set by the owner on 29 December 2026: finish the refactor of the existing system, not better steps.

| Part | State |
|---|---|
| Join of versailles-detail-regions | done, 0d2af041; bake results unchanged for cite-mini and sf-mini |
| Runner: store, clean room, IDs, trace, tests, sources, assets, credits, use | done |
| Originals pinned, recipes of ignored folders saved | done (30 sources, 15 indexes); only on the owner's Mac until they are uploaded through assetmgr |
| Cut A, the old bake as one closed step | small areas equal byte for byte. Not baked for the cities: the split version is compared with the old command directly |
| The two cities | Paris pinned; old command (reference), then the split bake, then the comparison; San Francisco after it |
| Cut B, tiles and rides | done, c342e1ed |
| Cut F, no pass asks which city it is in | done for `city`, 15a278ae: 53 passes for every map, 32 that a recipe adds. Left: single-place tables in `tools/`, French street words in lower-quays and sizes.ts |
| Cuts C and D, ground, plants, walls, furniture | under way |
| Packs and web files by content | done in bakery/; the game's side is with the runtime session |
| Shops, uses, courts, setts, labels, herds | steps stand, in no recipe yet |
| C++ steps: ad plan, low feet, upper storeys, land, town heat | steps stand, 9951bbe6, in no recipe yet; ad plan and low feet give newer tables than the tracked ones |
| Painted sheets, pictures, sounds, script letters, statues | under way |
| Browser sheets, web textures, shaders | to do |
| Binaries out of Git | to do, after the steps above |
| Montréal test area | to do |
| Old bake deleted | last |

## To swap or tidy when the city runs end
- Recipes take the split steps; `old-bake` goes.
- `shops-mapped`, `shops`, `building-use`, `courts`, `setts`, `building-labels`, `zoo-herds` into the recipes, and `places` reads them as products (lines: commit 786c0648 and its helper's report, kept below).

Recipe lines: products of the same names in `standard` (all but `setts`, `building-labels`: paris-centre only); game: `"shops": "port/assets/poi", "building-use": "port/assets/poi"`. san-francisco params: `"courts": {"box": [-122.54, 37.70, -122.35, 37.88]}`. paris-centre params: `"courts": {"box": [2.215, 48.785, 2.445, 48.936]}, "building-labels": {"old_town": "paris"}, "setts": {"box": [2.07, 48.78, 2.42, 48.92], "lat": 48.86, "honour_west_of": 2.2, "kinds": {"Cour d'Honneur": 4, "Cour Royale": 4, "Place d'Armes": 4, "Esplanade du Grand Trianon": 4, "Place du Musée du Louvre": 2, "Cour Carrée": 2, "Place de la Concorde": 0, "Place Vendôme": 3, "Place du Tertre": 1, "Place Georges Pompidou": 0, "Place de la Sorbonne": 2, "Place Dauphine": 1}}`. zoo-herds: the hand-written input then drops its keepOut.

Recipe lines of the C++ steps: products foot-low, town-heat, ad-plan, land in `standard`; paris-centre: `"upper": ["upper"]`, params `"upper": {"at": [[48.860621, 2.2912, 110]]}`. Game: ad-plan `port/assets`, land `port/assets/land`, upper `port/assets/upper`, foot-low `public/cities/{map}/post/places` (and out of port/data/cities), town-heat `public/cities/{map}/post`.

Agreed with the runtime session: it changes `town.hpp` to read post/town-heat.json; foot-low.json moves to post/places at the switch (tell it the commit); `port/tools/upper` is deleted by us then. foot-low, checked: no row was ever corrected by hand; San Francisco takes the new table (the test is no worse); Paris keeps the old one until `RISE` in `port/tests/foot_low_make.cpp` lets a group of 11 ways pass that would rise 0.31 m (limit 0.30).

## Answered by the owner, 29 December 2026
- Tripo: a paid account with full rights. Lettering from macOS fonts is fine for signs. Packs are fetched from dash.dfeldman.org.

- **All assets live in assetmgr, originals too**, in the one assets bucket: no bucket of our own. What the game does not use gets a tag that says so. What must not be public is `sealed`: encrypted by assetmgr with a key only the owner has.

## To do from that
- Indexes for every source in `bakery/sources`, tagged `not-in-game`; one asset per picture or model, one archive per downloaded data set. Sealed: `statue-photos-guided` (about 40 photos without a noted licence), `datasf-businesses` (hashes of owners' names), and whatever has no known licence. CC BY models are public, with credit.
- `bake source fetch NAME`: brings back what the store lacks from assetmgr, by hash.
- Upload runs since 29 December, all but `cityengine-src-data` (map downloads: after both cities are pinned). 175 files that the bucket held sealed stay sealed.
- Undecided: 24 files of `cityengine-statues-own` (12 statues) are public there, but sealed in the bucket by an earlier session; that index is not uploaded.
