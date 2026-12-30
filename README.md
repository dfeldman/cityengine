# cityengine (Street Runner / Cycle Dash)

CityEngine is a system for rendering maximally realistic cities, including terrain, streets, and buildings. It currently includes San Francisco (flagship), Paris (works but more cartoon-style rendering), New York (early stages) and Chicago (even earlier stages). The purpose is to use as a world for games, although it's also fun to just zoom around. 

It's a lot like Google Earth. Unlike Google Earth, it is built only with CC0 or CC-BY-NA base data, so it is copyright-clean. 

There are basically four types of rendering. Generic rendering is for the vast majority of buildings in a city and just guesses a style based on building properties and in some cases custom colors. Bigger or more interesting buildings are called "custom." Custom buildings can use either a building kit, a simple language for building design, OR be entirely hand-coded from images for more complex or important buildings. Finally, objects that are difficult to model like trees, rocks, or statues are rendered from GLB mesh files from AssetKit, which are generated in advance. AssetKit also includes dedicated rendering systems for people (including people on bicycles) and cars. (No buildings come from AssetKit, meaning no buildings are rendered in advance as GLB files. Every building is rendered procedurally within CityEngine. There is one exception: stationary museum ships which are listed as buildings on OSM are actually rendered with GLB files, since they have curved shapes that are exceptionally difficult to render procedurally.)

Data sources include OpenStreetMaps, USGS LIDAR data, Amazon's global smoothed terrain data (which is satellite-derived), city-specific things like San Francisco's database of trees, Mapillary street views, and Wikimedia Commons images. GLBs for statues are generated automatically using Tripo3D, an image-to-3D VLM. 

> [!WARNING]
> This is entirely vibecoded. Use at your own risk.
>

> [!WARNING]
> Images and models are not in Git at all. They are in my own "assets" R2 bucket, with metadata stored here.
> If you want to use this outside my ecosystem of games, please make a copy of those assets. 


> [!WARNING]
> During the build process, this makes thousands of OpenStreetMaps queries.
> If you attempt to run it on the public query server (Overpass), you'll get blocked.
> To build, you'll have to set up Osmium as a local server on your own machine, with the
> tiles for whichever area you want to model.
>

## What is where

| Folder | What it holds |
|---|---|
| `runtime/` | the game, in C++, for the Mac, the web and the iPhone ([README](runtime/README.md)). `runtime/data/` is the one place for the small config files that the game and the bake share |
| `bakery/` | the bake: makes a city's files from map data ([README](bakery/README.md)) |
| `tools/` | one-off tools; the bake runs some of them |
| `data/` | hand-made tables for the bake, and records of how statues, sounds and labels were made |
| `public/` | what the game loads: baked cities, models, pictures. Mostly not in Git |
| `indexes/` | assetmgr's lists of all assets: where each came from, its licence, where it goes. In Git |
| `assets/` | the asset files that assetmgr fetched. Not in Git |
| `cache/` | downloads and results that take long to get again (125 GB; Mapillary alone 79). Not in Git; do not delete |
| `local/` | what lies only on this machine: models and pictures sent in, research, recordings. Not in Git |
| `docs/` | how things work now. `docs/archive/`: old docs, until somebody has gone through them |
| `plans/` | designs that are being worked on |
| `todo/` | open work, one file for each subproject ([how](todo/README.md)) |

`runtime` and `bakery` lean on each other in places, and that is intended. Where: [docs/DEPENDENCIES.md](docs/DEPENDENCIES.md), written by `python3 tools/links.py`.

Shared libraries are planned; there are none yet, and no folder for them.

The old browser game (TypeScript) is `src/`, `tests/`, `native/`, `godot-spike/`, `views/`, `worker/`, and the pages and config files at the top. Nobody keeps it
running; it goes soon ([todo/RETIRE-OLD-GAME.md](todo/RETIRE-OLD-GAME.md)).

## Start

No submodules. Where another repository is needed, a script makes an explicit symlink to it.

Beside this repository belong `assetmgr`, `assetkit` (trees, plants, rocks, statues) and `avatarkit` (bodies): the game reads files of the last two.

The game's binaries are not in Git. Put assetmgr beside this repository, then, before the first build: `node ../assetmgr/src/cli.ts restore --only cityengine-atlases,cityengine-cars,cityengine-city-tables,cityengine-food,cityengine-greens,cityengine-kiosks-posters,cityengine-murals,cityengine-people,cityengine-props,cityengine-shop-rooms,cityengine-sound-banks,cityengine-splash,cityengine-statues-own,cityengine-surfaces` (982 files, 241 MB, no key needed). Pictures for reference: the same with `cityengine-leftovers,cityengine-ref-docs,cityengine-ref-benchmark,cityengine-ref-plans`; it ends with 1 and lists the sealed ones as failed, which is right without the key.

    cmake -S runtime/engine -B runtime/build/engine && cmake --build runtime/build/engine -j 8
    runtime/build/engine/cityride --city=paris-centre      # more: runtime/SOKOL.md
    bakery/bake cite-mini && bakery/bake use cite-mini     # bake a small map and put it into the game

Baked cities are not in Git and not in the asset bucket: they are made from sources, so they are published with the game (`runtime/ASSETS.md`).
