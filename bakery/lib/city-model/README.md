# What the steps know of a city

Copied from the browser game on 30 December 2026, before it is retired: the modules both used, and of each only what the bake needs. The passes are in `lib/bake/`; here is what they share with each other and once shared with the game.

| | |
|---|---|
| `package.ts`, `region.ts`, `geo.ts`, `zones.ts` | what a city is made of, before it is cut into tiles; the character of a region; latitude and longitude to metres; zones drawn by hand |
| `ground/` | heights, their corrections, the ground under streets and at walls, water |
| `streets/` | the graph of the streets, the ride graph and its file, junctions, widths, decks of bridges |
| `buildings/` | which style a house gets (`btype-*`, `house-paris`), palettes, looks by hand, forms of rings, arcades; `streets-gl/` reads OSM's tags for buildings (MIT, its own licence beside it) |
| `plants/` | trees and beds: where, which, how many |
| `tiles/` | cutting into tiles, the file format v3, writing and reading it, patches |
| `places/` | landmarks, sports grounds |

- `...-paris.ts` and `...-sf.ts` are rules of one city. New rules of a city go into a recipe or into `port/data`, not here.
- Comments that name `render/...`, `game.ts` or `ui/...` mean files of the browser game.
- Tables still read from the browser game's folder: [RETIRE.md](../../../plans/bake-refactor/RETIRE.md).
