# Data packs (owner's design, 2026-12-16)

**Native only.** The web game keeps loading any asset it wants straight over HTTP from `public/`, as today.
Nothing here changes `src/` or the web build. Packs are copies of those same files, so the two never drift apart.

The app ships without city data and downloads **data packs** itself, not through the App Store. Packs are zip files
the game reads assets from directly. A city can then be improved, or a new one released, without an app update.

## Packs

| Pack | Contents | Aim |
|---|---|---|
| `shared` | Assets every city uses: facade atlases, road textures, palms, flags, road and shop signs, avatar and car kits, appearance data | Required |
| `sf-basic`, `paris-basic` | What the game needs to function: tiles, ride graph, terrain, roads, landmark builder data, region config | Function and size |
| `sf-advanced`, `paris-advanced` | Detail: statue GLBs, shop interiors, mosaics, extra models | Optional |

The player picks which packs to download.

**Advanced is an add-on.** Its manifest says `requires: ["paris-basic"]`, and it holds no copies of basic files. This
was confirmed by the owner on 2026-12-18.

**Custom 3D (extruded) signs.** `node port/tools/sign-extruded.mjs` bakes every `model: 'signs/<name>.glb'` a landmark builder
names into `port/assets/signs/ext-<name>.bin` and writes `ext-index.json` ({name: city}, from the builder's folder).
`pack-lists.py` puts each one in its city's basic pack (a sign both cities use goes in shared), whether or not a logged ride
loaded its tile. A new sign needs only its GLB (tools/signgen) and a builder naming it, then a rerun of the baker.

## Pack format

A pack is a standard zip.
- JSON and text entries are deflated.
- PNG, GLB, ASTC and other already-compressed files are stored.
- No zip64: a pack must stay under 4 GB and 65,535 entries. The builder refuses anything larger.

`manifest.json` at the zip root:

```json
{
  "format": 1,
  "id": "paris-basic",
  "kind": "basic",
  "city": "paris-centre",
  "name": "Paris",
  "bbox": {"lat0": 48.81, "lon0": 2.22, "lat1": 48.91, "lon1": 2.42},
  "requires": ["shared"],
  "created": "2026-12-16T12:00:00Z",
  "version": "2026.12.16-1",
  "files": 0,
  "bytes": 0
}
```

Entry paths are relative to the repo root, the same paths the game uses today, e.g.
`public/cities/paris-centre/v3/3_-2.json`. The game asks for a file by that relative path. Mounted packs are searched
newest-mounted first, so advanced overrides basic overrides shared. The loose repo files are the development fallback.

## Index on R2

`index.json` lists the available packs:

```json
{"format": 1, "updated": "...", "packs": [
  {"id": "paris-basic", "city": "paris-centre", "kind": "basic", "version": "...", "url": "...", "bytes": 0,
   "sha256": "...", "requires": ["shared"], "name": "Paris", "bbox": {}}
]}
```

## Download (in the game)

1. Fetch `index.json`.
2. Download each chosen pack to `user://packs/<id>.zip.part`.
3. Check its size and sha256 against the index, then rename it to `<id>.zip`.
4. Mount the packs at start.

An older pack is replaced only after the new one has been verified. Packs are never written to `res://`.

## Plan and status

1. `geo/datafs.hpp`: header-only zip reader (central directory, raw inflate with zlib) and mount table. It is safe on
   worker threads (pread, no shared seek). With `GP_FILELOG=1` it logs every path read.
2. `tools/build-packs.py`: builds a pack from a file list and writes the manifest; builds `index.json` from the packs.
3. A test: every pack entry is byte-equal to its source file.
4. Route the roughly 20 direct opens (geo/ and godot/src) through datafs, done between agent rounds. Also:
   - Godot image and GLB loads read bytes from datafs (`load_png_from_buffer`);
   - remove the hard-coded `/Users/dfeldman/cityengine` default root;
   - caches (tex_compress) write under `user://`.
5. Inventory: `GP_FILELOG` soak runs per city and quality give the real file lists. Basic is what a mobile ride
   reads; advanced is the rest of the desktop list.
6. Proof: smoke rides with `--repo` pointing at an empty folder, packs only. Run shared+basic (statues and interiors
   missing must degrade quietly), then shared+basic+advanced.
7. Downloader, tested against a local HTTP server and a local index.

Nothing is uploaded to R2 without the owner's OK.

Packs repackage existing files as they are. Converting tiles to a binary format is a separate decision.

## Status 2026-12-16

Done:
- **Reader:** `geo/datafs.hpp`, with `datafs_test` in check.sh (24 checks).
  - All file reads in geo/ and godot/src go through it: `cityReadFile`, the tile reader, prepare, facade styles,
    avatarkit, deliveries, ridebin, treekit, images (`gp::dfImage`), statue GLBs (`append_from_buffer`), vegetation,
    skyline, far massing and flags.
  - The texture cache moves to `user://texcache` on mobile.
- **Kit files:** files outside the repo, from the avatar and asset kits, become `kits/avatarkit/...` and
  `kits/assetkit/...` through aliases in datafs. The aliases cover the hard-coded kit roots for now; make those roots
  relative later.
- **Godot:** class `DataPacks`. main.gd takes `--packs=a.zip:b.zip` and `--packs-only`. On a phone it mounts every
  pack in user://packs (shared, then basic, then advanced), with the loose-file fallback off.
- **Inventory:** `GP_FILELOG=1` rides (90 s, mobile and desktop, empty `GP_TEXCACHE`), then `tools/pack-lists.py`
  writes the lists, then `tools/build-packs.py` builds the packs. All packs verified byte-equal.

  | Pack | Files | Zip |
  |---|---|---|
  | shared | 1,187 (the whole plant catalogue) | 118 MB |
  | paris-basic | 12,846 | 151 MB |
  | sf-basic | 9,359 | 58 MB |
  | sf-advanced | 37 | 31 MB |
  | paris-advanced | 1,439 (statue models, both LODs) | 1.0 GB |

- **Proof:** with `--repo` pointing at an empty folder and `--packs-only`, rides pass for paris shared+basic,
  sf shared+basic, and sf shared+basic+advanced.

- **bbox:** `build-packs.py` computes it from the city's index.json `box` when `--bbox` is not given.
- **Downloader:** `godot/packs.gd`; test it with `main.gd --download=sf-advanced [--pack-index=URL]`, which downloads
  and then quits.
  - Order: index, then each `requires` first, then `<id>.zip.part`, then a size and sha256 check, then rename to
    `user://packs/<id>.zip`.
  - Packs already at the index version are skipped.
  - Tested against `python3 -m http.server` serving port/build/packs:
    - shared, sf-basic and sf-advanced installed;
    - a second run skips all three;
    - a tampered sha256 fails, keeps the installed pack and leaves no .part.

To do:
- **Statue manifests (2026-12-16 audit):** `statue_models()` reads every manifest, as `statues_port.cpp` and TS `modelInfo` do;
  the guided `sf-*` models sit in the Paris manifest, so SF had been dropping 33 placed models. A placed key in no
  manifest stops the build. Paris: 966 models, 718 placed and shipped, 248 never placed (145 isolated img2glb
  outputs, 47 near-duplicates, 11 outside the box, versioned guided retries). SF: 109 placed, 51 have files, 58
  have no model yet (`path: null`, procedural stand-in). Report: scratchpad statue-unused-report.md.
- **Paris advanced:** the owner (2026-12-16) said 1.3 GB is fine, but only for statues that are really used.
  - `pack-lists.py` ships a statue model only if a placement uses it: an entry in the city's
    `*-statues.json`/`-img2glb.json`/vases inside the city's box, or a statue attached to a landmark (no lat/lon of
    its own).
  - Result: 1.0 GB (1,439 files), down from 1.3 GB (966 models, every one in the manifest).
  - Proof: a pack-only ride started by the Louvre loads 23 statue models, 0 failed, the same as from loose files.
- Downloader (Godot HTTPRequest, index -> .part -> sha256 -> rename), tested against a local server.
- 10-minute pack-only rides (Paris mobile 2.9 km, SF desktop 2.2 km) both pass.
  - The SF ride needed 4 plant models the short rides never read, so `pack-lists.py` now ships the whole plant
    catalogue.
  - The only misses left are optional landmark JSONs that do not exist on disk either.
