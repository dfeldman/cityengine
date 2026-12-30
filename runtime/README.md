# runtime: the game

C++ on Sokol, for the Mac (Metal), the web (WASM and WebGL2) and the iPhone. It was called `port` until 30 December 2026, because it began as a port of the
TypeScript game. How to build and run it: [SOKOL.md](SOKOL.md); on the phone: [IOS.md](IOS.md); tests, machines and builds: [NOTES.md](NOTES.md).

| Folder | What it holds |
|---|---|
| `base/` | the lowest layer: files and packs, JSON, settings |
| `geo/` | the city's shapes and rules, without graphics: buildings, streets, landmarks, plants, people, traffic, the ride |
| `godot/` | the parts that draw. The name is from the Godot version; there is no Godot at run time |
| `engine/` | window, graphics, sound, menus; the CMake project |
| `shaders/` | the shaders' source. In shader texts the folder is called `res://shaders/port/`: leave it so, the baked shaders are named by a hash of these texts |
| `data/` | small config files: cities, regions, languages, posters, styles. **The bake reads them too**: `docs/DEPENDENCIES.md` |
| `assets/` | the game's packed pictures and models (from assetmgr or the bake; not in Git) |
| `tune/` | settings to try out without building |
| `tests/`, `golden/` | tests, and the tools that recorded what the old game did |
| `tools/` | tools that belong to the game: pictures, tests on other machines, packs, the web version |
| `web-site/` | the page of the web version |
| `build/` | everything built, and caches of shaders and textures (not in Git) |

How it works: [RENDERER.md](RENDERER.md), [SURFACES.md](SURFACES.md), [SOUND.md](SOUND.md), [ASSETS.md](ASSETS.md) (packs), [CITY-MODULES.md](CITY-MODULES.md)
(what is special about a city is data), [NEW-CITY.md](NEW-CITY.md). Open work: [../todo](../todo).

## The kits stay apart

Bodies, cars, animals, plants and rocks came from libraries of their own (avatarkit, carkit, dogkit, critterkit, birdkit, treekit). Their code is part of the game
now, but each stays a unit: its own folder in `geo/`, which does not know the city, the ride or the traffic. The city uses the kit, never the other way round. Small shared
helpers (numbers, meshes) are fine. Today `avatarkit`, `carkit`, `dogkit` and `treekit` have a folder; what does not yet: [../todo/KITS-APART.md](../todo/KITS-APART.md).
