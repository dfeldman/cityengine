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

**Custom 3D (extruded) signs.** `node runtime/tools/sign-extruded.mjs` bakes every `model: 'signs/<name>.glb'` a landmark builder
names into `runtime/assets/signs/ext-<name>.bin` and writes `ext-index.json` ({name: city}, from the builder's folder).
The rule `ext-signs` (Declared files) puts each one in its city's basic pack. A new sign needs only its GLB (tools/signgen) and a builder naming it, then a rerun of the baker.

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

`https://dash.dfeldman.org/packs/index.json` (`INDEX_URL`, engine/app/packs.cpp; `--pack-index=` another) lists the available
packs: from an id to the file that is named by its content, `<id>-<version>.zip`. `version` is the hash; the game fetches a
pack when it differs from the installed one's. Nothing is published yet: without an answer (20 s of silence at most) there are no packs. `bakery/bake publish` writes the
index (bakery/README.md, "Packs and the web"); `tools/packs.sh` writes one like it, with plain names, for tests here.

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

## Declared files (2026-12-29)

What the game reads is written down, one small file per feature: `runtime/data/files/<feature>.json`. Nobody runs the game to
find out. The packs, the page's start lists and the browser's lists are all made from it by `runtime/tools/files.py`.

An entry has
- `name`, and either `path` (one or several; `*`, `{city}`, `{region}`, `{profile:shops.rooms.set}`, `{words:pictures.boards}`),
  `first` (the first of these that exists), or `rule`: the names come from data. The rules are the functions of
  `tools/files_rules.py`: a catalogue, the landmark list with its includes, the placed statues, tree species, ...
- `pack`: `shared`, `city` (with `level`: basic, or `advanced` = desktop only), `web` (only the browser asks), `program`
  (comes with the program or is only for developers: in no pack), or `page` (the splash page round the browser game);
- `when`: `start` puts it in the start list of the city, which the page fetches before the first picture (`web-site/start-<city>.txt` shows it; a packed picture stands there as `PATH|WAY`);
- `by`: the sources that hold the path. `why`, where it is not obvious. `optional`: a city may lack it. `if`: a module of
  the profile. `not`, `only`: names left out or taken. `images`: also the pictures that its GLBs name. `made`: made by a
  build, so it may be absent.

**A new file or folder:** add an entry, or the source's name to `by` of an old one. `tools/check.sh` runs `files.py check`,
which fails when
- a declared file is not there;
- a path in the sources (base, geo, godot/src, engine) belongs to no declaration that names that source. For a path that
  the source writes otherwise, the entry has `literals`; what is no game data at all stands in `not-data.json`.
The check does not see a name that comes only from data (a profile that names a file: such entries have an empty `by`), nor
a literal that is only an ending (".png"). The guard is for those: with `GP_DECLARED=<list>` the game prints
`GP_UNDECLARED <file>` for a read that no declaration covers. `smoke.sh` sets it and fails on such a line, and so does
`pack-sweep.sh` (every tile of a city; a test only). Close a hole with a rule, never by adding the one file.

```
python3 runtime/tools/files.py check | start | lists | sizes | why <file>
bash runtime/tools/packs.sh [OUT]         # check, lists, zips; the game is not run, nothing is uploaded
bash runtime/tools/pack-verify.sh [OUT]   # test: rides from those packs alone (OUT, or FOLDER/packs of a publish)
bakery/bake packs; bakery/bake publish packs --to FOLDER   # the files of the web version and the packs, named by content
bash runtime/tools/web-version.sh FOLDER  # the program and the page beside them (web-pack.py); nothing is uploaded
node runtime/engine/tools/web-start.mjs --dir=FOLDER [--again] [--city=cite-mini]   # test: a ride in each city; what a second visit asks for
OUT=FOLDER zsh runtime/tools/web-upload.sh files | check | heads | pages   # only with the owner's yes; TO=<folder> to try it here
```

### The web version's files

A file of the game lies at `g/files/<hash>.<ending>`: one name, one content, kept by browsers for ever. So a changed file is
always fetched and nothing else is. Only the heads are asked for again at each visit: `g/manifest.json` and the pages.
- `ride.html` reads the manifest, then fetches at once what it names under `maps.<map>.start`, and the lists `all`, `paths`
  and (for a ride) `tiles`: lines `size name path`.
- The program takes `all` at its start and the map's two lists when its ride begins (`platformMap`, engine/src/platform_web.cpp).
  `base/datafs.hpp` keeps each as one text with the places of its paths. What no list has is not there, and no request is made.
- A picture packed ahead is looked up in `runtime/build/texweb/index.txt` (`NAME PATH|WAY`, made by the bake's step `web-textures`)
  without fetching the picture itself: `tc::packed(path, way)`, godot/src/tex_compress.h. A new way of reading a picture needs a rule in
  `engine/tools/tex-pack.py` or a line in that step. Without the index the old names (by path and size) are tried.
- The development server (`engine/tools/serve.mjs`) has no manifest: there each file is asked for by its path, and
  `runtime/build/web/index.txt` gives sizes and folders.

| Pack (files as they are, not zipped) | 18 December | Declared |
|---|---|---|
| shared | 2,331 files, 242 MB | 3,565 files, 456 MB |
| paris-basic | 12,846, 550 MB | 12,901, 456 MB |
| paris-advanced | 1,451, 995 MB | 1,685, 458 MB |
| sf-basic | 9,360, 189 MB | 9,411, 163 MB |
| sf-advanced | 100, 58 MB | 349, 154 MB |

Against the lists of 18 December, which came from a sweep:
- New in shared: scanned surfaces, walkers, zoo, murals, greens, food, props, cars, sound, tuning. The game of that day did
  not read them. Also new: the pictures of the rider's clothes (small ones shared, full ones advanced), which no log had.
- Broader than any ride read: the plant and rock catalogues, clothes and body shapes (picked at random), and 77 autumn
  trees (30 MB; a sweep saw 7): `tree:<species>` in a garden takes the first ones of any season but winter.
- Gone: `ride-*.json` (only the bake reads them; 84 MB in Paris), the old copies of the statues (`img2glb/paris`; the
  lists of models now name `img2glb/webp`), arm and snow textures of trees.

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
- **Inventory (superseded, see Declared files):** `GP_FILELOG=1` rides (90 s, mobile and desktop, empty
  `GP_TEXCACHE`), then a script wrote the lists, then `tools/build-packs.py` builds the packs. All packs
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
  - Tested against `python3 -m http.server` serving runtime/build/packs:
    - shared, sf-basic and sf-advanced installed;
    - a second run skips all three;
    - a tampered sha256 fails, keeps the installed pack and leaves no .part.

To do:
- **Statue manifests (2026-12-16 audit):** the rule `statues` reads every manifest, as `statues_port.cpp` and TS `modelInfo` do;
  the guided `sf-*` models sit in the Paris manifest, so SF had been dropping 33 placed models. A placed key in no
  manifest stops the build. Paris: 966 models, 718 placed and shipped, 248 never placed (145 isolated img2glb
  outputs, 47 near-duplicates, 11 outside the box, versioned guided retries). SF: 109 placed, 51 have files, 58
  have no model yet (`path: null`, procedural stand-in). Report: scratchpad statue-unused-report.md.
- **Paris advanced:** the owner (2026-12-16) said 1.3 GB is fine, but only for statues that are really used.
  - The rule `statues` ships a statue model only if a placement uses it: an entry in the city's
    `*-statues.json`/`-img2glb.json`/vases inside the city's box, or a statue attached to a landmark (no lat/lon of
    its own).
  - Result: 1.0 GB (1,439 files), down from 1.3 GB (966 models, every one in the manifest).
  - Proof: a pack-only ride started by the Louvre loads 23 statue models, 0 failed, the same as from loose files.
- Downloader (Godot HTTPRequest, index -> .part -> sha256 -> rename), tested against a local server.
- 10-minute pack-only rides (Paris mobile 2.9 km, SF desktop 2.2 km) both pass.
  - The SF ride needed 4 plant models the short rides never read, so the whole plant
    catalogue ships.
  - The only misses left are optional landmark JSONs that do not exist on disk either.

## Pictures on the delivery cards

`runtime/assets/ui/food.png` (59 pictures, 80 px each, one sheet) comes from Google's Noto Emoji, https://github.com/googlefonts/noto-emoji, folder `2D/png/128`, commit `3f09871afd5de7289104b2feb6192f5c196af32a`. `runtime/tools/ui-food.py` fetches only the emoji that the order lists use and makes the sheet and its index (`runtime/engine/app/ui/food_index.hpp`).

Licence: at that commit the repository's `LICENSE` file is the SIL Open Font License 1.1 (Copyright 2013 Google LLC), while its README says that the fonts are under the OFL 1.1 and "tools and most image resources" under the Apache License 2.0. The two do not agree about the pictures; both allow use and redistribution in a game with the notice kept. The menu's About page credits them.

## Real shops: `public/cities/<city>/pois.bin` (2026-12-22)

Made by `runtime/tools/poi-bake.py`, read by `runtime/geo/pois.hpp`; `geo/signs.hpp` hangs each place's name over a street-front bay. Paris 2.9 MB (113,585 places), San Francisco 0.65 MB (23,348). Each folder also gets `pois.LICENSE.txt`, which travels with the file into the data packs.

| Source | Licence | Records kept (Paris / SF) | What it asks |
|---|---|---|---|
| OpenStreetMap (the city's tiles; tags and streets from the Geofabrik extracts in `cache/osm`) | ODbL 1.0 | 57,733 / 7,382 | Credit "© OpenStreetMap contributors"; the merged `pois.bin` is an ODbL database and must be offered under ODbL |
| Overture Maps places, release 2026-12-16.0: records from Meta, Microsoft and several sources together | CDLA-Permissive-2.0 | 21,688 / 5,897 | Ship or link the licence with the data |
| Overture places: BrightQuery alone | CDLA-Permissive-2.0 | 11,609 / 3,259 | as above |
| Overture places: Foursquare OS Places | Apache-2.0 | 20,395 / 6,698 | Ship or link the licence, keep the Foursquare notice, say the data was changed |
| Overture places: AllThePlaces | CC0-1.0 | 2,160 / 112 | nothing |

### With the public registers added: `runtime/assets/poi/<city>.bin` (2026-12-23)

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
Pictures: FLUX.2 klein on the rented machine (71; prompts in `tools/kiosk/covers_sf.txt` and the note `local/helper-notes-2026-12.md, kiosk`), ours. 60 magazines, 8 papers, all titles invented; lettering as the Paris page. Places: list of the city's kiosks by San Francisco Public Works (18 June 2018, planning packet 2017-009220PTACOA-02), corners found in OpenStreetMap (ODbL).

## Magazines at the Paris news kiosks (`public/affiches/kiosk.webp`, `kiosk-lo.webp`, made by `tools/kiosk/`)

Pictures: FLUX.2 klein on ml1 (80; prompts in `tools/kiosk/covers.txt`, run by `flux.py`), ours. Titles, headlines, barcodes and layout: this project (`covers.py`), all invented. Lettering: Google Fonts under the OFL or Apache (Poppins, Playfair Display, Oswald, Abril Fatface, Bebas Neue, Cormorant Garamond, Josefin Sans, Alfa Slab One, Righteous, Lobster, Pacifico, Cinzel, Limelight, Poiret One, Permanent Marker, Caveat Brush, Great Vibes). Shape of the kiosk: looked at two free photographs on Wikimedia Commons (avenue Marceau, CC0; boulevard Saint-Michel, CC BY-SA 4.0), nothing copied from them.

## Street level over tunnels (`assets/upper/paris-centre.bin`)

Heights: IGN, terrain model (MNT) from lidar, data.geopf.fr, Licence Ouverte / Open Licence 2.0 (Etalab). Used to give the ground beside covered roads its true level; made by the scripts in build/live/upper/.
