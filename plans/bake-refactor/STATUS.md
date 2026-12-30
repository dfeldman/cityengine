# BAKE-REFACTOR: where it stands

Kept up to date after every commit of weight. The plan: PLAN.md. How the old bake is cut: SPLIT.md. The goal set by the owner on 29 December 2026: finish the refactor of the existing system, not better steps.

| Part | State |
|---|---|
| Join of versailles-detail-regions | done, 0d2af041 |
| Runner: store, clean room, IDs, trace, tests, sources, assets, credits, use, Python/Node/C++/browser steps | done |
| Originals pinned, in assetmgr | done: 4,863 files uploaded and checked from outside; map downloads (`cityengine-src-data`) after San Francisco is pinned |
| The bake cut into steps, recipes switched | done, 35085a2f: 85 passes, none asks which city it is in; small maps equal byte for byte |
| Places as data, Montréal test area | done, fc610dc1; NEW-MAP.md is the way for a new city |
| paris-centre against the old bake | done, 29 December 2026 (code 2d20d2ec): of 12,783 files only tile 5_-26 differs (building b550934869, whose height was not a number in the old bake), with its size in index.json and farmass.bin; river.json is new. Bake it again from the data of the day before it goes into use |
| san-francisco against the old bake | done, 29 December 2026: of 9,215 files only bake and baked in index.json differ, and farmass.bin, which the old tool wrote in random order (equal with one worker) |
| Bakes for use | in use since 30 December 2026, 07:51: san-francisco-3-f28a8cdf and paris-centre-3-e4b6c8df. The runtime session's full test is through and found the maps good. The way back: `bake use --back MAP --through-links` |
| No code from src/ | done, 1565123e: both cities the same to the byte with the copy in bakery/lib/city-model. Six tables stay in src/city until they get a home (RETIRE.md) |
| Only its own city's data | done, 0ad2fcf5: input kind `hand:`; both cities baked with it on 30 December 2026. Different are three theatres in the Paris shops (they had been matched with San Francisco's signs) and the field `driver` of the profile, which is new data |
| Packs and web files by content | done in bakery/; the game's side is with the runtime session |
| Planners in C++, shops, lists | in the recipes |
| Pictures, letters, sounds, statues, browser sheets | steps in `shared`; what differs from today is not in use. MADE-ASSETS.md: what is no step |
| Pictures, textures, shaders, sounds: first full bakes | done, 30 December 2026, the last three in use since 08:20: shared-1-1497bdb4 (4 min), shared-textures-2-23e5327b (1 min), shared-shaders-1-a21836b9 (6 min; since then shared-shaders-2-482ebdcd: clothes without made-up folds) in ~/city-store; shared-sounds-1-88d70a03 on ml1, ~/bake-sounds (29 s; the Mac's ffmpeg has no libvorbis). See "The shared bakes against today's files". Posters and sign letters stay as they are |
| Old bake's modules into bakery/ | done |
| Binaries out of Git | done: 384016a2, 1,969 files; BINARIES.md |
| Old bake deleted | done, 89b6531a: 12,756 lines |

## The shared bakes against today's files, 30 December 2026
- Pictures: 73 of the changed files have the same pixels; others are kiosk covers, truck sides and litter (the owner chose the new ones), fr.png of the road signs (one step of colour here and there, 12 at most) and the list of the statues.
- Textures (the bc half was compared): by their old names all equal but 31 small ones of people's clothes, skin and hair; each new one is as near to its picture as the old or nearer. The 480 shop rooms are all new: their sheets were remade on 29 December, after the packing. 240 MB less, as nothing lies there twice and nothing old is left. In the browser the game takes them by index.txt (47 and 111 textures in two short rides; one, 52fff24ef6007f79, was in no list: the eyes of avatarkit, nine pictures; added, shared-textures-2-23e5327b).
- Shaders: 247 of 263 files equal. Five car shaders differ (2fae8060883a7ab4, 42e9a12401c25d11, 7033fbdeb59e5acc, 7b1d8968c2a11c6d, cb77c5635008adda), and in the web's a sixth, d9545f3517c8669d, not looked into. In runtime/build/shaders at least cb77c5635008adda is old: the game sets `grey_dust`, the compiled one still has `wear_paris`. The iOS list there lacks 20 shaders.
- Sounds: all 115 clips decode to the same samples; the new shared.bank has 8 more (car.pass, car.away, horn: the change of 25 December), which public/sound lacks.

## Old or new, chosen by the owner from side-by-side sheets, 29 December 2026
- New: the 24 statues whose picture differs (the old ones have shade baked in as spots), litter tags, truck sides, kiosk covers.
- Old: the 9 statues that were trimmed by hand or made anew (Mercure, duc d'Orléans, Bordeaux, Chèvre et Enfants, Rhinocéros, Pierre de Wissant ...): the step `statues-webp` must take the corrected models as its input before it is used. Posters stay old until their fonts agree.
- San Francisco, 33 statues: 30 get their own colours, three (The Ball Player, The Doughboy, Dancing Sprites) the material bronze. To do together with putting `statues-webp` in use: take `shader` out of the 30 in public/landmarks/san-francisco-statues.json, set it to `bronze` in the three. (Agreed by the owner.)
- Broken statues: todo/STATUES-BROKEN.md.
- Shop interiors, as rendered, stay made assets.

## What stays in a checkout after the binaries (198 MB)
The owner keeps `data/appearance/dataset` (46 MB) and `plans/restyle` (21 MB) as they are: they will likely be used. `public/appearance` (8.5 MB) goes with the old browser game. The rest is code, data of cities, indexes, expected results of tests and notes.

## With the runtime session
Agreed with the runtime session: it changes `town.hpp` to read post/town-heat.json; foot-low.json moves to post/places at the switch (tell it the commit); `runtime/tools/upper` is deleted (29 December 2026; the step `upper` replaces it). foot-low, checked: no row was ever corrected by hand; San Francisco takes the new table (the test is no worse); Paris keeps the old one until `RISE` in `runtime/tests/foot_low_make.cpp` lets a group of 11 ways pass that would rise 0.31 m (limit 0.30).

## Answered by the owner, 29 December 2026
- Tripo: a paid account with full rights. Lettering from macOS fonts is fine for signs. Packs are fetched from dash.dfeldman.org.

- **All assets live in assetmgr, originals too**, in the one assets bucket: no bucket of our own. What the game does not use gets a tag that says so. What must not be public is `sealed`: encrypted by assetmgr with a key only the owner has.

## To do from that
- Indexes for every source in `bakery/sources`, tagged `not-in-game`; one asset per picture or model, one archive per downloaded data set. Sealed: `statue-photos-guided` (about 40 photos without a noted licence), `datasf-businesses` (hashes of owners' names), and whatever has no known licence. CC BY models are public, with credit.
- `bake source fetch NAME`: brings back what the store lacks from assetmgr, by hash.
- Upload runs since 29 December, all but `cityengine-src-data` (map downloads: after both cities are pinned). 175 files that the bucket held sealed stay sealed.
- Undecided: 24 files of `cityengine-statues-own` (12 statues) are public there, but sealed in the bucket by an earlier session; that index is not uploaded.

## Later: found by the runtime session, 30 December 2026

- **Roofs over shopping streets are left out.** `canopy` in bakery/lib/bake/city/building-outlines.ts drops every `building=roof` with layer 1 or more, because of the roofs over raised railway platforms. Wanted: drop it only where a raised railway runs under or through it (rail-levels.ts looks for that), keep the others. Matters for Tokyo's covered streets. Test case: acidcity2 case 9, x,z 15,180. The game already draws such roofs, on posts.
- Such a roof gets a guessed shape from the style around it (109 in Paris are `mansard`): it should be flat. The game draws them flat whatever the bake says.
- A tunnel that is no bore keeps the heights of the hill over it: way 274187 (Chaussée Basse, Paris) climbs to 10 m inside; way 274573 at La Défense is 124 % steep.
- In use since 30 December, 11:00: paris-centre-6-24b64f1d (pass `tunnel-room`); the way back is paris-centre-3-e4b6c8df. San Francisco stays san-francisco-3-f28a8cdf.
- The bake's own checks did not see streets under the ground or roads made too steep; a comparison by hand did. Wanted: a test step that compares both with the map in use.
