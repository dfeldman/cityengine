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

1. `base/datafs.hpp`: header-only zip reader (central directory, raw inflate with zlib) and mount table. It is safe on
   worker threads (pread, no shared seek). With `GP_FILELOG=1` it logs every path read.
2. `tools/build-packs.py`: builds a pack from a file list and writes the manifest; builds `index.json` from the packs.
3. A test: every pack entry is byte-equal to its source file.
4. Route the roughly 20 direct opens (geo/ and godot/src) through datafs, done between agent rounds. Also:
   - Godot image and GLB loads read bytes from datafs (`load_png_from_buffer`);
   - remove the hard-coded `/Users/dfeldman/cityengine` default root;
   - caches (tex_compress) write under `user://`.
5. Inventory: the pack sweep (every tile, per city and quality) plus catalogue rules give the file lists; see
   Inventory below. Basic is what mobile reads; advanced is the rest of the desktop list.
6. Proof: smoke rides with `--repo` pointing at an empty folder, packs only. Run shared+basic (statues and interiors
   missing must degrade quietly), then shared+basic+advanced.
7. Downloader, tested against a local HTTP server and a local index.

Nothing is uploaded to R2 without the owner's OK.

Packs repackage existing files as they are. Converting tiles to a binary format is a separate decision.

## Inventory (2026-12-18)

The pack lists come from a sweep of every tile plus rules, not from whatever a short ride happens to touch.

**Pipeline.** Each script takes the gp lock per Godot run. Nothing is uploaded.
```
bash port/tools/pack-sweep.sh      # sweeps -> port/build/packs/logs, then pack-lists.py, then build-packs.py -> port/build/packs
bash port/tools/pack-verify.sh     # static check + pack-only sweep + soaks per city and quality; exit 1 on a file missing from the packs
```
- `SKIP_SWEEP=1 pack-sweep.sh` rebuilds the lists and packs from the existing logs, in about 30 s.
- `NO_SWEEP=1 SEEDS=" " pack-verify.sh` runs only the static check.

**Sweep.** `main.gd --pack-sweep --city=C --quality=Q` is the ordinary ride with one change: the streaming focus walks
the city on a grid instead of following the rider.
- It sets `DataPacks.sweep_focus`, which `geo::datafs::focusOr` reads. That is the one marked line in `ride_port.cpp`.
- The grid stride is `2 view_ring + 1`, in serpentine order.
- Every tile goes through the ride's own pipeline: ingest, `buildingsStep`, fringe, ground, landmarks, signs, veg,
  shadows and adoption.
- Start-up loads run too, and the ride's cars, crowd and rider keep riding throughout.
- At each stop it waits until streaming has been idle for 10 frames, then records the adopted tile roots.
- Tiles adopted and dropped between two looks get one retry stop each. The run fails (exit 1) unless every tile in the
  index was built.
- Run with `GP_FILELOG=1` and an empty `GP_TEXCACHE`.

| Sweep | Tiles | Stops | Wall | Peak footprint | Files logged |
|---|---|---|---|---|---|
| paris-centre mobile | 12,774 | 1,521 | 27 min | 1.3 GB | 13,367 |
| paris-centre desktop | 12,774 | 327 | 27 min | 3.0 GB | 13,348 |
| san-francisco mobile | 9,206 | 1,104 | 8 min | 0.7 GB | 10,028 |
| san-francisco desktop | 9,206 | 216 | 6 min | 1.3 GB | 10,030 |

The whole `pack-sweep.sh` run takes 68 min.

**Reads the sweep cannot be sure of.** These are picked at random or lazily, or depend on where the rider or camera
is. Each is covered by a rule in `pack-lists.py`; a catalogue rule's files go to the cities that read the index's
entries.
- **Crowd bodies** (random clothes, hair and macros). The avatarkit `mh/index.json` brings every asset's
  `proxy/<kind>/<id>.bin` and the hair textures. `mh/modifiers.json` brings every target. Shared.
- **Plants** (`kits/assetkit/public/plants/index.json`), **rocks** (`public/rocks/index.json`, the kit's GLBs) and
  **treekit species** (`tools/*/library.json` -> `species/<name>.json`): every file listed. Shared, because both cities
  read entries.
- **Statue GLBs**, which load near the rider: placed models only (the 2026-12-16 rule). Always the city's advanced
  pack, even when a mobile sweep read them.
  - New: an entry with a hand-made `model` and no `asset` brings `public/models/<model>`. That adds 12 Paris models,
    10 of which no log had ever read and no pack had held.
- **Static rules**, unchanged:
  - the whole `public/cities/<city>` folder;
  - shop interiors by city tag;
  - `ext-index.json` signs.
  - New: `public/models/<tag>/` belongs to that city.
- **Mobile against desktop sweep:** the only non-tile differences are statues, crowd clothes and shop interiors, all
  covered by rules. Everything else reads the same at both qualities.
- **Listed on purpose as pulling nothing:**
  - the tree GLB libraries (`trees/index.json`, `public/sftrees/index.json`), because the device generates trees, and
    the few GLB fallbacks are read per tile, so the sweep logs them;
  - the statue manifests;
  - the city tile indexes.
  - A new `*/index.json` with no rule stops `pack-lists.py`.

**Result, against the 90 s-ride method run on fresh ride logs of today's code (same rules otherwise).**
- No file a 90 s ride read is missing from the sweep logs.
- The sweeps read 22,206 more files. All but 416 are tiles, which the tile-folder rule already shipped.
- The packs gain 1,127 files and lose none. Every file in the 2026-12-16 lists and logs is still listed.
  - 116 are reads only the sweep saw: rock GLBs, plant textures, tree fallback GLBs, facade wall pages, road textures
    and two Paris models;
  - 1,001 come from catalogue rules: 950 avatarkit files, rocks and treekit species;
  - 10 come from the hand-made statue rule.
- Shared grows from 1,216 to 2,331 files, and from 123 MB to 211 MB zipped:

| Pack | Shipped 2026-12-16 (zip) | 90 s rides, today's rules | After (sweep + rules) |
|---|---|---|---|
| shared | 117.5 MB | 1,216 files, 123.0 MB | 2,331 files, 211.1 MB |
| paris-basic | 151.2 MB | 12,846, 151.6 MB | 12,846, 151.6 MB |
| paris-advanced | 1,001.8 MB | 1,439, 1,001.8 MB | 1,451, 1,010.5 MB |
| sf-basic | 58.1 MB | 9,360, 58.7 MB | 9,360, 58.7 MB |
| sf-advanced | 25.2 MB | 100, 71.0 MB | 100, 71.0 MB |

sf-advanced grew between 2026-12-16 and today because of the statue-manifest fix (guided `sf-*` models), not because of
the sweep.

**Verify (2026-12-18): 0 missing in every run.**
- **Static:** every file the disk sweeps read is in the city's pack set (shared + basic for mobile, plus advanced for
  desktop).
  - Paris mobile reads 25 statue GLBs that are by design only in advanced.
- **Pack-only:** `--packs-only --repo=<empty dir>`, so nothing can come from loose files.
  - The sweep and two 120 s soaks (seeds 3, 11) for each city and quality all report `missing=0`, with no `outside` and
    no `corrupt`.
  - The only misses are optional landmark JSONs that are not on disk either (`paris-centre*.json`, `*-fountains.json`,
    `san-francisco-statues-img2glb.json`).
  - In mobile, statues are probed with `exists()`, so they quietly stay bare pedestals.
- **Paris desktop soaks:** both print the ride's FAIL (a 20 s start hold, `stalls=1`). A loose-file 90 s desktop ride
  does the same, so this is not a pack problem. The verdict counts files, so these runs no longer fail it.
- The whole verify took 72 min.
- After the hand-made statue rule, the packs were rebuilt and checked again with
  `NO_SWEEP=1 SEEDS=3 SECS=60 pack-verify.sh` (static check plus a 60 s pack-only soak each, 89 s): 0 missing.
- **Exit codes:** a non-zero exit fails the run, except exit 1 from a soak whose log has a `RIDE-SMOKE ... FAIL` line.

## Status 2026-12-16

Done:
- **Reader:** `base/datafs.hpp`, with `datafs_test` in check.sh (24 checks).
  - All file reads in geo/ and godot/src go through it: `cityReadFile`, the tile reader, prepare, facade styles,
    avatarkit, deliveries, ridebin, treekit, images (`gp::dfImage`), statue GLBs (`append_from_buffer`), vegetation,
    skyline, far massing and flags.
  - The texture cache moves to `user://texcache` on mobile.
- **Kit files:** files outside the repo, from the avatar and asset kits, become `kits/avatarkit/...` and
  `kits/assetkit/...` through aliases in datafs. The aliases cover the hard-coded kit roots for now; make those roots
  relative later.
- **Godot:** class `DataPacks`. main.gd takes `--packs=a.zip:b.zip` and `--packs-only`. On a phone it mounts every
  pack in user://packs (shared, then basic, then advanced), with the loose-file fallback off.
- **Inventory (superseded 2026-12-18, see Inventory):** `GP_FILELOG=1` rides (90 s, mobile and desktop, empty
  `GP_TEXCACHE`), then `tools/pack-lists.py` writes the lists, then `tools/build-packs.py` builds the packs. All packs
  verified byte-equal.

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

## Pictures on the delivery cards

`port/assets/ui/food.png` (59 pictures, 80 px each, one sheet) comes from Google's Noto Emoji, https://github.com/googlefonts/noto-emoji, folder `2D/png/128`, commit `3f09871afd5de7289104b2feb6192f5c196af32a`. `port/tools/ui-food.py` fetches only the emoji that the order lists use and makes the sheet and its index (`port/engine/app/ui/food_index.hpp`).

Licence: at that commit the repository's `LICENSE` file is the SIL Open Font License 1.1 (Copyright 2013 Google LLC), while its README says that the fonts are under the OFL 1.1 and "tools and most image resources" under the Apache License 2.0. The two do not agree about the pictures; both allow use and redistribution in a game with the notice kept. The menu's About page credits them.

## Real shops: `public/cities/<city>/pois.bin` (2026-12-22)

Made by `port/tools/poi-bake.py`, read by `port/geo/pois.hpp`; `geo/signs.hpp` hangs each place's name over a street-front bay. Paris 2.9 MB (113,585 places), San Francisco 0.65 MB (23,348). Each folder also gets `pois.LICENSE.txt`, which travels with the file into the data packs.

| Source | Licence | Records kept (Paris / SF) | What it asks |
|---|---|---|---|
| OpenStreetMap (the city's tiles; tags and streets from the Geofabrik extracts in `tools/cache/osm`) | ODbL 1.0 | 57,733 / 7,382 | Credit "© OpenStreetMap contributors"; the merged `pois.bin` is an ODbL database and must be offered under ODbL |
| Overture Maps places, release 2026-12-16.0: records from Meta, Microsoft and several sources together | CDLA-Permissive-2.0 | 21,688 / 5,897 | Ship or link the licence with the data |
| Overture places: BrightQuery alone | CDLA-Permissive-2.0 | 11,609 / 3,259 | as above |
| Overture places: Foursquare OS Places | Apache-2.0 | 20,395 / 6,698 | Ship or link the licence, keep the Foursquare notice, say the data was changed |
| Overture places: AllThePlaces | CC0-1.0 | 2,160 / 112 | nothing |

### With the public registers added: `port/assets/poi/<city>.bin` (2026-12-23)

Made by `tools/poi/build.py` (standard library; `--fetch` downloads again into `build/poi`) from the files above plus the sources below; same format; the game reads it first, `pois.bin` if it is missing. `geo/poi_bays.hpp` says what the bays nobody claimed show. `GP_NOPOI=1` turns all of it off. The files are ODbL databases (`assets/poi/LICENSE.txt`).

| Source | Licence | Use |
|---|---|---|
| BDCOM 2023, Apur / Ville de Paris / CCI Paris Île-de-France: every ground-floor shop, walked, with its sign and activity (empty shops are not in the published file) | ODbL 1.0 | new shops; the trade and address side of known ones; an Overture place of one source that the survey did not find is dropped |
| DataSF, Registered Business Locations | PDDL 1.0 | shops with a front's licence, or on a business corridor |
| DataSF, Taxable Commercial Spaces | PDDL 1.0 | fronts filed as vacant |
| INSEE, first names 1900-2022 | Licence Ouverte 2.0 | only to leave private names out |

Private names: a name that reads as a person's, or is a registered owner's, is dropped unless OpenStreetMap or a chain's own list has it, or it is at three places or more; the shop keeps its trade ("Coiffure"). Owners' names are compared while fetching and kept only as hashes in `build/poi`.

Not used: SIRENE (BDCOM has the sign itself), the terrace permits of opendata.paris.fr (company and family names), Foursquare's own download (Overture already carries it).

## People on foot (`assets/people/`, made by `tools/people/`)

52 dressed bodies: MakeHuman shapes and faces, dressed from the files below, cut to 11,000 / 4,000 / 1,300 triangles and packed. The colours of the clothes are changed in the game.

| Source | Maker | Licence | Credit |
|---|---|---|---|
| Outfits, "A deep grey-green loose hooded sweatshirt", "Beige Business Suit with Short Skirt", "Black Denim Overall Dress", "Black Drawstring Skirt", "Black Dress", "Black Floor-Length Wide-Leg Pants", "Black Leather Belted Skirt", "Black Loose-Fitting Patched Hoodie", "Black Sleeveless Cotton Dress With Chain", "Black and White Woven Bubble Sleeve Dress", "Black business suit set", "Black jacket coat", "Black simple outfit", "Brown jacket coat", "Chiffon Dress", "Color Block Zip-up Hoodie", "Cowboy Shirt", "Dark Blue Irregular Pleated Loose Midi Skirt", "Distressed Denim Suit", "Green and white hoodie", "Jacket Coat", "Khaki short-sleeved shorts sports suit", "Khaki woven symmetrical loose jacket", "Knitted Hooded Short Sweater/hoodie", "Long-Sleeved Jacket Paired with Shorts", "Man Black Business Suit", "Navy Blue Casual Suit With White Jeans", "Outwear- Look-3", "Patchwork floral dress", "Pink Short Leather Jacket", "Polka Dot Dress", "Purple Down Coat", "Sweatshirt and jacket and workwear pants", "White Suit Set", "White shirt black leather skirt outfit", "Wide-Shoulder Blazer and Skirt Ensemble", "Women's form-fitting waist dress", "brown outwear" (Sketchfab) | Style3D CG | CC BY 4.0 | name, maker and licence in the credits; changed (simplified, refitted, recoloured) |
| Winter coat, jeans, half boots, knee boots, tennis, running and comfortable sneakers (MakeHuman community) | punkduck | CC BY 4.0 | as above |
| Knitted sweaters 1 and 2, trousers 2, knitted hat, oxford and monk strap shoes (MakeHuman community) | Mindfront (Sweden) | CC BY 4.0 | as above |
| Sneakers (MakeHuman community) | culturalibre | CC BY 4.0 | as above |
| T-shirt, fisherman sweater, wool trousers, suits, shift dress, full skirt, ankle boots, ballet flats (MakeHuman community) | MRT / toigo | CC0 | nothing |
| Body shapes, hair, brows, eyes, fedora, casual and elegant suit | MakeHuman team | CC0 | nothing |
| Skins | MakeHuman team, toigo, onlytheghosts, mindfront, callharvey3d, cutoff3d, skalldyrssuppe, jartur69 | CC0 | nothing |
| Walks and stands: 100STYLE motion capture (Neutral, HandsInPockets, Rushed, Old) | Ian Mason, Sebastian Starke, Taku Komura | CC BY 4.0 | "100STYLE dataset, Mason, Starke and Komura, 2022"; changed (cut to loops, moved to another skeleton) |
| Talking, waiting, sitting, jogging: Universal Animation Library | Quaternius | CC0 | nothing |

Left out because no maker is recorded in the library: scailman_low-heeled_boots ("Unknown"), cortu_cargo_pants and namuhekam_male_polo_shirt (no author field). Left out because they came out badly: Black Acetate Loose-Fit Blouse, Red and black plaid Christmas suit, Black Casual Business Suit, Dark gray vest pleated long skirt suit (refused by the undressed check), Sheepskin Wool Patchwork Coat Set, Shirt sweater jeans suit, Red pleated sleeveless dress.

## Rooms behind the shop windows (`public/shop-interiors/`, made by `tools/shop-interiors/`)

138 rooms (Paris 78, San Francisco 60): `<city>.webp` (three layers a room), `<city>-depth.webp`, and the half-size `-m` pair for phones; `geo/shop_rooms.hpp` lists them. Paris 10.9 MB (phone 3.6), San Francisco 8.1 MB (phone 2.8).
All furniture, goods, lamps, pictures and labels are our own, modelled in Python and rendered with Blender Cycles; no brands, no readable names, no people, nothing downloaded for it.

| Source | Maker | Licence | Credit |
|---|---|---|---|
| Models, painted textures, layouts | this project | ours | nothing |
| Some wood, plaster, stone and brick surfaces: the scans already in `public/traced` | ambientCG | CC0 | nothing |

To make them again: `tools/shop-interiors/make.sh DIR` (render and tone; the notes in it say how on ml1), then `python3 tools/shop-interiors/pack.py DIR`; rebuild, since the header changes with the sheets. A sheet and a header that do not match are refused (plain rooms).

## Magazines and goods at San Francisco's kiosks (`public/affiches/kiosk-sf.webp`, `kiosk-sf-lo.webp`, made by `tools/kiosk/covers_sf.py`)
Pictures: FLUX.2 klein on the rented machine (71; prompts in `tools/kiosk/covers_sf.txt` and the note `build/live/notes/kiosk.md`), ours. 60 magazines, 8 papers, all titles invented; lettering as the Paris page. Places: list of the city's kiosks by San Francisco Public Works (18 June 2018, planning packet 2017-009220PTACOA-02), corners found in OpenStreetMap (ODbL).

## Magazines at the Paris news kiosks (`public/affiches/kiosk.webp`, `kiosk-lo.webp`, made by `tools/kiosk/`)

Pictures: FLUX.2 klein on ml1 (80; prompts in `tools/kiosk/covers.txt`, run by `flux.py`), ours. Titles, headlines, barcodes and layout: this project (`covers.py`), all invented. Lettering: Google Fonts under the OFL or Apache (Poppins, Playfair Display, Oswald, Abril Fatface, Bebas Neue, Cormorant Garamond, Josefin Sans, Alfa Slab One, Righteous, Lobster, Pacifico, Cinzel, Limelight, Poiret One, Permanent Marker, Caveat Brush, Great Vibes). Shape of the kiosk: looked at two free photographs on Wikimedia Commons (avenue Marceau, CC0; boulevard Saint-Michel, CC BY-SA 4.0), nothing copied from them.

## Street level over tunnels (`assets/upper/paris-centre.bin`)

Heights: IGN, terrain model (MNT) from lidar, data.geopf.fr, Licence Ouverte / Open Licence 2.0 (Etalab). Used to give the ground beside covered roads its true level; made by the scripts in build/live/upper/.
