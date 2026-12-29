# BAKE-REFACTOR: where it stands

Kept up to date after every commit of weight. The plan: PLAN.md. How the old bake is cut: SPLIT.md. The goal set by the owner on 29 December 2026: finish the refactor of the existing system, not better steps.

| Part | State |
|---|---|
| Join of versailles-detail-regions | done, 0d2af041 |
| Runner: store, clean room, IDs, trace, tests, sources, assets, credits, use, Python/Node/C++/browser steps | done |
| Originals pinned, in assetmgr | done: 4,863 files uploaded and checked from outside; map downloads (`cityengine-src-data`) after San Francisco is pinned |
| The bake cut into steps, recipes switched | done, 35085a2f: 85 passes, none asks which city it is in; small maps equal byte for byte |
| Places as data, Montréal test area | done, fc610dc1; NEW-MAP.md is the way for a new city |
| paris-centre and san-francisco against the old bake | under way: Paris reference bake runs, then the new bake, then the comparison; San Francisco after it |
| Packs and web files by content | done in bakery/; the game's side is with the runtime session |
| Planners in C++, shops, lists | in the recipes |
| Pictures, letters, sounds, statues, browser sheets | steps in `shared`; what differs from today is not in use. MADE-ASSETS.md: what is no step |
| Web textures, shaders, posters | under way |
| Old bake's modules into bakery/, RETIRE.md | under way |
| Old bake deleted | after the two cities agree |
| Binaries out of Git | to do: needs the index files uploaded and the game's checkout step |

## Old or new, chosen by the owner from side-by-side sheets, 29 December 2026
- New: the 24 statues whose picture differs (the old ones have shade baked in as spots), litter tags, truck sides, kiosk covers.
- Old: the 9 statues that were trimmed by hand or made anew (Mercure, duc d'Orléans, Bordeaux, Chèvre et Enfants, Rhinocéros, Pierre de Wissant ...): the step `statues-webp` must take the corrected models as its input before it is used. Posters stay old until their fonts agree.
- Seen on the sheets, wrong in old and new alike: Luís de Camões is in shreds; Ronsard has a loose shard at its foot.
- Shop interiors, as rendered, stay made assets.

## A checkout with code only (owner, 29 December 2026)
After the binaries 198 MB are left, half of them old working data. To move into assetmgr as archives, tagged `not-in-game`, in a commit of their own after the binaries:
- `data/appearance/dataset` (46 MB) and `plans/restyle` (21 MB): answers of AI models about photographs, October and November; read only by the scripts that made them.
- To check first, as the old browser game reads them: `public/appearance` (8.5 MB). It goes with that game.
- Stay: code (about 70 MB with third-party code), landmark and city data, indexes (8 MB), expected results of tests (4 MB), notes (7 MB).

## With the runtime session
Agreed with the runtime session: it changes `town.hpp` to read post/town-heat.json; foot-low.json moves to post/places at the switch (tell it the commit); `port/tools/upper` is deleted by us then. foot-low, checked: no row was ever corrected by hand; San Francisco takes the new table (the test is no worse); Paris keeps the old one until `RISE` in `port/tests/foot_low_make.cpp` lets a group of 11 ways pass that would rise 0.31 m (limit 0.30).

## Answered by the owner, 29 December 2026
- Tripo: a paid account with full rights. Lettering from macOS fonts is fine for signs. Packs are fetched from dash.dfeldman.org.

- **All assets live in assetmgr, originals too**, in the one assets bucket: no bucket of our own. What the game does not use gets a tag that says so. What must not be public is `sealed`: encrypted by assetmgr with a key only the owner has.

## To do from that
- Indexes for every source in `bakery/sources`, tagged `not-in-game`; one asset per picture or model, one archive per downloaded data set. Sealed: `statue-photos-guided` (about 40 photos without a noted licence), `datasf-businesses` (hashes of owners' names), and whatever has no known licence. CC BY models are public, with credit.
- `bake source fetch NAME`: brings back what the store lacks from assetmgr, by hash.
- Upload runs since 29 December, all but `cityengine-src-data` (map downloads: after both cities are pinned). 175 files that the bucket held sealed stay sealed.
- Undecided: 24 files of `cityengine-statues-own` (12 statues) are public there, but sealed in the bucket by an earlier session; that index is not uploaded.
