# BAKE-REFACTOR: where it stands

Kept up to date after every commit of weight. The plan: PLAN.md. How the old bake is cut: SPLIT.md. The goal set by the owner on 29 December 2026: finish the refactor of the existing system, not better steps.

| Part | State |
|---|---|
| Join of versailles-detail-regions | done, 0d2af041; bake results unchanged for cite-mini and sf-mini |
| Runner: store, clean room, IDs, trace, tests, sources, assets, credits, use | done |
| Originals pinned, recipes of ignored folders saved | done (30 sources, 15 indexes); only on the owner's Mac, no copy in R2 yet |
| Cut A, the old bake as one closed step | small areas equal byte for byte; paris-centre and san-francisco being pinned and compared |
| Cut B, tiles and rides | under way |
| Cuts C to F | to do |
| Packs and web files by content | done in bakery/; the game's side is with the runtime session |
| Shops, uses, courts, setts, labels, herds | steps stand, in no recipe yet |
| C++ steps: ad plan, low feet, upper storeys, land, town heat | under way |
| Script letters, generic statues, web statues, pictures, painted sheets, sounds, browser sheets, web textures, shaders | to do |
| Binaries out of Git | to do, after the steps above |
| Montréal test area | to do |
| Old bake deleted | last |

## To swap or tidy when the city runs end
- Recipes take the split steps; `old-bake` goes.
- `shops-mapped`, `shops`, `building-use`, `courts`, `setts`, `building-labels`, `zoo-herds` into the recipes, and `places` reads them as products (lines: commit 786c0648 and its helper's report, kept below).

Recipe lines: products of the same names in `standard` (all but `setts`, `building-labels`: paris-centre only); game: `"shops": "port/assets/poi", "building-use": "port/assets/poi"`. san-francisco params: `"courts": {"box": [-122.54, 37.70, -122.35, 37.88]}`. paris-centre params: `"courts": {"box": [2.215, 48.785, 2.445, 48.936]}, "building-labels": {"old_town": "paris"}, "setts": {"box": [2.07, 48.78, 2.42, 48.92], "lat": 48.86, "honour_west_of": 2.2, "kinds": {"Cour d'Honneur": 4, "Cour Royale": 4, "Place d'Armes": 4, "Esplanade du Grand Trianon": 4, "Place du Musée du Louvre": 2, "Cour Carrée": 2, "Place de la Concorde": 0, "Place Vendôme": 3, "Place du Tertre": 1, "Place Georges Pompidou": 0, "Place de la Sorbonne": 2, "Place Dauphine": 1}}`. zoo-herds: the hand-written input then drops its keepOut.

## Answered by the owner, 29 December 2026
- Tripo: a paid account with full rights. Lettering from macOS fonts is fine for signs. Packs are fetched from dash.dfeldman.org.

## Open
- A copy of `~/city-store/kept` in R2 (sources: PLAN.md §14.5). Nearly all of it may be public. To stay private: `statue-photos-guided` (about 40 of its photos have no licence noted) and, to be careful, `datasf-businesses` (open data, but with hashes of owners' names). The car packs and outfits are CC BY and may be public with credit.
