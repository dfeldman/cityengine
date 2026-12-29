# The old bake, part 3: what it reads, fetches, writes and depends on

Read from the source of the merged checkout on 29 December 2026 by a helper; nothing was run for it, and its own list of what it did not follow stands at the end. Boundaries for cut A of SPLIT.md. B = `tools/bake.ts`.

AUDIT: what tools/bake.ts reads, fetches, writes and depends on. Read from source; nothing was run. B = tools/bake.ts at the join checkout. TODAY-1/2 line numbers are about 35-200 lines lower than here.

**Main findings**
1. With no network, most missing downloads do NOT stop the bake. They become "less data" plus a warning, and in six places no warning. The closed step needs "cache miss = error".
2. Sure differences between runs: bake number (clock + Math.random), `baked` date, `bake.json` time. Likely one: `farmass.bin`, because 16 async readers push into one list.
3. Every full bake, even of a test area, overwrites two tracked files: `src/cities.json` and `public/landmarks/<region>.where.json`. bake.log here shows the sf-mini run writing "0 cities".
4. About 80 env switches change the output, and none is recorded in it.
5. There are no Workers, and no python except Blender's gen.py.

**Process graph** (131 modules from bake.ts)
- B:475 vite-node bake-audit.ts, stages 1, 2, 3 (B:524, 1770, 6093). Pulls in audit-builders.ts, src/render/landmarks.ts and Babylon (about 1,280 modules). Skipped for `test` cities or with --no-audit.
- B:492 vite-node far-massing.ts (called at 6089). B:6970 node landmark-where.ts, once per city, after all bakes.
- osm-local.ts:63, 79, 222-226: osmium. signs.ts:45, 60: `which`, then blender with gen.py.
- vite-node loads vite.config.ts, which runs `git describe` (line 15; failure is tolerated).
- `--rides` and `--decks` only: node map-v3.ts (B:6866, 6914), which spawns far-massing again.

## 1. Files read
### a. Downloads, tools/cache (git-ignored). In this checkout most are symlinks into /Users/dfeldman/cityengine/tools/cache, so writes land in the main checkout.
| Path | Provider | Which files, by map | If missing (and no network) |
|---|---|---|---|
| overpass-<sha1 of query, 16 hex>.json (overpass.ts:477) | OSM: local extract, else Overpass | query text holds the box; fixed-grid chunks | see list below |
| osm/*.pbf (osm-local.ts:74) | Geofabrik (per .source.json) | smallest extract covering the box (:98) | falls to network |
| osm/cuts/cut-<hash>.osm.opl (:215) | cut by osmium | hash includes the extract's ABSOLUTE path, timestamp, box, key list | re-cut; needs osmium |
| tiles/<z>/<x>/<y>.png, z12 and z15 (terrarium.ts:114) | AWS Terrain Tiles | box + pad (B:1874) | ERROR after 5 tries |
| ign-mnt/<lat>_<lon>.tif and @1024.tif (ign-lidar.ts:62) | IGN lidar MNT | Paris: B:2022 (256 px), B:5566 and bdtopo-zones.ts:284 (1024) | warning; terrarium height kept in that square |
| ign-mns-grid/...@1024.tif | IGN lidar MNS | bdtopo-zones.ts:285 | warning, no veto there |
| bdtopo/t*_p*.json (paris-bdtopo.ts:37) | IGN BD TOPO buildings | Paris 0.01° tiles | B:1049 warning, all material records lost |
| bdtopo-roads, -lines, -rails, -water (bdtopo-zones.ts:81-87) | IGN BD TOPO | Paris: Seine band box, La Défense | ERROR at B:602 and 4271; SILENT at B:2575, 4065, 5575 |
| apur/emprise-paris.json, emprise-paris-rings.json | APUR | all Paris, any Paris map | B:1046, 1693 warning |
| sf-rolls-2025-<box>.json (sf-parcels.ts:28) | data.sf.gov | SF region, exact box | B:1041 warning; see bug |
| sf-trees-<box>.json (sf-trees.ts:24) | data.sfgov.org | `streetTrees: 'datasf'` | B:5927 warning; same bug |
| lidar/dtm-<spec.id>.json (B:2259) | USGS 3DEP, made BY HAND by tools/lidar/dtm.py | by city id, not region | log line only, smoother ground |

- Overpass, hard error: cityQuery B:533, wideQuery B:535.
- Overpass, warning only: steps 549, campus 567, part relations 768, squares 1359, islands 1364, sand 1391, fringe 4971 and 4985, furniture 5030, walls 5753, fences 5770, garden parts 5833, bridges 5854.
- Overpass, silent: bridges at B:597 and 5568.
- Bug: sf-parcels.ts:38-55 and sf-trees.ts:33-51 treat 4 HTTP failures as an empty page and cache the short list for good. A thrown network error does not do this; it reaches the catch in bake.ts.
- paris-bdtopo.ts:41: a cached page without the dwelling field triggers a refetch even though the file exists.

### b. Hand-written, in git
| Path | Map | Missing |
|---|---|---|
| public/landmarks/<region>.json + <region>/*.json (B:257, 294; deck-conform.ts:30, 58) | region | silent |
| the same plus files named by `include` (manifest.ts:27; bake-audit.ts:124) | city id, else region | missing include silent |
| data/zones/<region>.json then <id>.json (B:7291) | both | silent |
| data/zones/san-francisco.json, static import in sf/btype.ts | EVERY map loads it | error |
| data/islands/<region>.json (B:1380) | region | silent |
| data/water/<id>.json (B:1397), data/trees/<id>.json (B:90) | id only: test areas get none | silent |
| data/defense-walkways.json (B:4079) | Paris | silent |
| public/patches/<region>.json, <id>.json (far-massing via map/store.ts) | both; only san-francisco.json exists | silent |
| docs/bake-audit-baseline.json | keyed by city | silent = baseline 0 |
| JSON imports: src/city/{regions,park-roads,styles,paris-looks}.json, sf/districts.json, streets-gl/colors.json, signgen/signs.json | content by region | error |
| Audit only: data/appearance/{looks/haiku, research/menus-v11, specials}.json, src/city/affiches/*, sf/far/*, render/paris/square-benches.json | - | error |

City definitions (cities.ts, regions/*.ts), gardens and authored ways are code.

### c. Asset files
- public/models/signs/*.glb: existence check only (signs.ts:40).
- Fonts under /System/Library/Fonts, read by Blender (signs.json `fonts`). gen.py:59 tests `os.path.exists`, so a missing font is not an error.

### d. Outputs read back
- Own new files: v3 index (recordBake, bake-files.ts:63); v3 tiles (far-massing, landmark-where); v2 tiles (audit stage 3).
- **Older results, real loops:**
  - src/cities.json is built from every `live` city's old tools/cache/bake/<id>/package.json, bake.json and v3 index (B:6981). It reads OTHER cities.
  - signs GLB: present means never rebuilt, even if signs.json changed.
  - All download caches and osm/cuts.
  - Audit stage 1 lists tools/cache/bake/* (audit-builders.ts:168). As far as I followed it, that feeds the log.
  - landmark-where falls back to ../../../public/cities, outside the checkout, if v3 is absent (lines 28-29).
- `--rides`, `--decks`, `--replant`: these patch old package, tiles and decks-undo in place. Keep them out of the closed step.

## 2. Network (only on a cache miss; answers go to the cache in 1a)
| Host | Where | Retries |
|---|---|---|
| overpass-api.de, overpass.kumi.systems, overpass.private.coffee | overpass.ts:21, 492, 511 | all, 30 s wait, all again; then the chunk in quarters, 2 levels deep |
| s3.amazonaws.com/elevation-tiles-prod | terrarium.ts:124 | 5 |
| data.geopf.fr wms-r / wfs | ign-lidar.ts:71 / bdtopo-zones.ts:96, paris-bdtopo.ts:53 | 5 / 4, 5 |
| carto2.apur.org | paris-apur.ts:41, 90 | 5 |
| data.sf.gov / data.sfgov.org | sf-parcels.ts:40 / sf-trees.ts:35 | 4 |

far-massing replaces global fetch, so its file: URLs are disk reads. No other host found in reachable bake code.

## 3. Files written
| Path | By | In git? |
|---|---|---|
| public/cities/<id>/v3/<x>_<y>.json, index.json, terrain.bin | v3-writer.ts:67-96 (deletes old tiles first) | ignored |
| .../ride-{bike,run}.json, .bin, .side.json | B:7436, bake-files.ts:126 | ignored |
| .../farmass.bin | far-massing.ts:298 | ignored |
| tools/cache/bake/<id>/ package.json, index.json, terrain.bin, tiles/, bake.json, decks-undo.json | B:6046, 7348-7385, 6086; bake-files.ts:71 | ignored |
| DELETES the old layout: public/cities/<id>.json, <id>/tiles etc. | B:7410 | ignored |
| **src/cities.json** | B:6987 | **TRACKED** |
| **public/landmarks/<region>.where.json** (keyed by region, so a test area overwrites its city's; holds the bake number) | landmark-where.ts:86 | **TRACKED** |
| docs/<id>-archetypes.csv | B:5349 | ignored |
| docs/review/<city>-uncovered.txt | bake-audit.ts:526, failure swallowed | ignored |
| public/models/signs/*.glb | Blender | ignored |
| $TMPDIR/bake-ids-<id>.json | B:1768, also for test cities | - |
| tools/cache/bake.lock; caches of 1a; osm/cuts/tmp-*.pbf | bake-lock.ts, osm-local.ts:218 | ignored |
| node_modules/.vite-temp (Vite's config bundle) | vite-node; needs a writable node_modules or it writes beside the config | ignored |

## 4. argv and env
**argv:** city ids (none = every city in cities.ts). `--no-audit` B:470, `--no-farmass` B:490, `--rides` 6774, `--decks` 6880, `--replant` 6920 (exits unless `--replant-anyway`).

**env that changes output** (default when unset):
- bake.ts: BAND_BT_UNDER_FRAC, LID_RECUT, LID_WALL_REACH (62-75); PLATE_QUANTILE, PLATE_SEED_R, PLATE_SEED_SEG, PLATE_SEED_DH, PLATE_MOUTH_R, DECK_LOW_NAME, DECK_CLEAR_ROAD, PLATE_GRADE (180-207); BDTOPO_BAND 502 (default ON in Paris), BDTOPO_ZONES 608, QD_STEP 1919, QD_MODE 1928, SEABED_BAKE 2598, BRIDGE_ENDS 3324, BE_SLOPE 3326, PLATES 3806, PLATE_LOW_NAMES 3814, DECK_CLEAR 4102, DECK_LOW 4116, BAND_LIDS 4266, BAND_BT_UNDERPASS 4269, LIDS 4283, ARCADE_CUT 5443, DECK_ZONES 5459, SURVEY_PINS 5497, LEVEL_PLANS 5499, MULTILEVEL 5561-5563, STRUCT_MASK 7131.
- multilevel.ts:26-131: ML_SMOOTH, TRUST, TRUST_UP, W_KEEP, GRADE_MAX, GRADE_ITERS, DENSIFY, TRENCH_FLOOR_WINS, SKIRT, DECK_UNDER, TWIN_TIE, EASE, EASE_FULL, RIVER_FRINGE, BARGE_DH, UNDER_REACH, UNDER_MNT_DH, UNDER_MNT_RIVER, SEP, UNDER_LOW, STEPS_NO_SKIRT, SKIRT_DH, ON_CENTRE, ON_NARROW, RAISE, WALL_SNAP, WALL_READ, SIDE, STAIR_FOOT_DH, SIDE_REACH, SIDE_DH (all prefixed ML_); ML_GAP_UNDO 427, ML_TIE 871.
- tunnels.ts:409-702: UNDER_DECK_R and LID_ MAX, CLEAR, BESIDE, OPEN, EMBANK, GRADE, TWIN, CHAIN, SLAB_MARGIN, DIP_MIN, BANK_REACH.
- bridges.ts:132-150: CHAIN_THROUGH_NAMED, CAP_FLAT, ALIGN_DECK_ENDS, CLOSED_FOOT_BRIDGES. defense-decks.ts:17-291: BT_FREE_END_GRADE, BT_FOOT_DECKS, DALLE_BT, CAP_UNDER_DECKS, STAIRS_AT_DECKS, WALKWAYS. deck-zones.ts:41-77: DZ_WALL_MNT, DZ_WALL_RUNS, DZ_WALL_CHAIKIN, DZ_DETAIL_SEED.
- step-walls.ts:16, 29: SW_MIN_DROP, SW (off unless 1). wall-align.ts:10 WALL_ALIGN. seine-band.ts:32 BAND_EXCLUDE_PAD.
- ridegraph.ts:121-1999: RIDE_PATH_NEAR, RIDE_ALL_FOOTPATHS, RIDE_PATH_LINK, RIDE_CROSS, RIDE_STITCH, SIDE_LINK_MAX_GRADE.
- Data source: OVERPASS_URL, OVERPASS_NO_RETRY, SR_NO_LOCAL_OSM, TERRAIN_TILES_URL. The cache name does not include the URL.

**Control or log only:** BAKE_LOCK=0; TRACE_ONLY=1 (exits, though CSV and caches are already written); SEABED_DUMP=<path> (writes a file); TRACE, *_DEBUG, ML_LOG_UNDER_MNT, ML_CAP_LOG. Also PATH and TMPDIR. vite.config.ts reads AVATARKIT_DIR, ASSETKIT_DIR, DANDYHORSE_DIR, VITE_CACHE, HMR, and Vite reads any .env file in the root (only .env.example here).

## 5. Clock, random, order
| Where | Changes output? |
|---|---|
| bake-files.ts:41 bake number (clock + Math.random) | YES: v3 index.json, bake.json, where.json |
| B:5740 `baked` = today | YES: package, v2 index, v3 index |
| bake-files.ts:71 `at` | YES: bake.json |
| far-massing.ts:127-144: 16 async workers push into `blds` and `water` in completion order | YES, can: order of quads and chunks, and on equal tops the first building's colour wins (:157). Fix: sort tiles before use |
| ign-lidar.ts:94-105 (6 at once), terrarium.ts:98-107 (4) | No: maps read by key |
| B:610 Promise.all | log order only (BDTOPO_ZONES=1) |
| B:260, 297 unsorted readdir | No: used as sets or any-match |
| osm-local.ts:74 unsorted readdir | only if two extracts have equal area |
| landmark-where.ts:47 unsorted readdir | float sum order; could at most move a 6th decimal |
| bake-audit.ts:195 unsorted readdir | log only |
| B:7352 localeCompare | order of v2 tile list; same with the same Node/ICU |
| all other Date.now (B:590, 5458-5501, 5564; osm-local.ts:220; far-massing.ts:129) | log only |

- No other Math.random in reachable bake modules, and no time-limited loops.
- Not random but fragile: edge ids are counters and APUR ids are row numbers (TODAY-1 §3i).
- An audit failure calls process.exit(1). Stage 3 does so AFTER the city is written, so where.json and cities.json are then skipped.

## 6. Packages and programs
| What | Version | Pinned by |
|---|---|---|
| polygon-clipping (arcade-cut.ts), pngjs (terrarium.ts) | 0.15.7, 7.0.0 | package-lock.json |
| earcut (far-massing, audit) | 3.2.3 | lock |
| vite-node, vite, esbuild | 3.2.4, 7.3.6, 0.28.2 | lock, but vite-node is only transitive (via vitest), not in package.json |
| @babylonjs/core, loaders, ktx2decoder; avatarkit (audit only) | core 9.26.0; avatarkit from a sibling checkout | lock; avatarkit by the postinstall link |
| node | v26.13.0 here | NOT pinned (no engines, no .nvmrc); needs --experimental-strip-types and a 16 GB heap |
| osmium | 1.19.1 / libosmium 2.23.1, Homebrew | NOT pinned; if absent, silently goes to network |
| blender | on PATH, version not checked | NOT pinned; if absent, signs skipped |
| git, which | system | no |

polybooljs is in package.json, but the bake does not reach it. node_modules here links into the main checkout.

**Suggested boundary:** run `bake()` for one city with --no-audit --no-farmass. Make far-massing and the audits their own steps. Move where.json, cities.json and signs out. Pass in the bake number and date. Fill the caches in a separate fetch step.

**Not followed / unsure**
- Import graph found by regex, not a compiler. Bodies of the audit's roughly 1,280 render modules were only searched for env and file reads.
- bake.ts was read in parts plus searches, not end to end.
- I did not check whether today's cache is complete for each city, nor test the farmass difference by running it.
- Whether Node or CPU changes alter Math.sin and similar results: not checked.
- tools/lidar/dtm.py and osm-fetch.ts make inputs by hand; the bake does not spawn them.
