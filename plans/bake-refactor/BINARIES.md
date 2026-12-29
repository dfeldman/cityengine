# The binaries leave Git

Prepared 29 December 2026. Nothing is uploaded and nothing is removed yet. 1,969 tracked files, 464 MB, can go: each is in an index with its sha256 and its path, and `assetmgr restore` puts it back. After that a checkout holds 198 MB of tracked files instead of 662. (The history keeps the old ones: `.git` does not shrink.)

Two binaries stay: `port/engine/third_party/fonts/OpenSans-*.ttf` (0.3 MB, OFL), part of third-party code that is compiled in.

| Group | Indexes (`cityengine-…`) | Without a key |
|---|---|---|
| Needed to build and play | atlases, cars, city-tables, food, greens, kiosks-posters, murals, people, props, shop-rooms, sound-banks, splash, statues-own, surfaces | all of it |
| For reference, read by no game | leftovers, ref-docs, ref-benchmark, ref-plans | the public ones; sealed ones need `ASSETMGR_SEAL_KEY` |

`statues-own` belongs to the first group for one file, `port/assets/bridges/masks.bin`. Its statues, `statues-webp` and `nature-copies` lie in the assetkit checkout, were never tracked here and have no `localPath`: `restore` does not bring them, only `download`.

## 1. Upload (first, and only with the owner's yes)

    cd /Users/dfeldman/cityengine/.claude/worktrees/port-traced
    python3 bakery/tools/binaries.py lay        # clones into assets/, where `upload` looks; no extra disk space
    ASSETMGR_ENV_FILE=/Users/dfeldman/assetmgr/.env node /Users/dfeldman/assetmgr/src/cli.ts upload --only cityengine-atlases,cityengine-cars,cityengine-city-tables,cityengine-food,cityengine-greens,cityengine-kiosks-posters,cityengine-murals,cityengine-people,cityengine-props,cityengine-shop-rooms,cityengine-sound-banks,cityengine-splash,cityengine-statues-own,cityengine-surfaces,cityengine-leftovers,cityengine-ref-docs,cityengine-ref-benchmark,cityengine-ref-plans,cityengine-nature-copies,cityengine-statues-webp

Then `check` with the same `--only`. Do not go on before it is clean: after step 2 the bucket is what a new clone lives on.

## 2. The commit

    python3 bakery/tools/binaries.py leaving -0 > /tmp/leaving && git rm -q --cached --pathspec-from-file=/tmp/leaving --pathspec-file-nul

`leaving` ends with 1 and names the file if a tracked binary is in no index or has other contents than its index says: then update the index and upload first. `--cached` leaves the files on disk in this checkout.

Take the line `!godot/app_icon_1024.png` out of `port/.gitignore` and add to `.gitignore`:

```
# ---- the game's binaries, in the shared bucket (indexes/asset-index-cityengine-*.json), put back by `assetmgr restore`
# plans/bake-refactor/BINARIES.md. Text beside them (.json, .txt, .csv) stays in Git
/port/assets/**/*.bin
/port/assets/**/*.jpg
/port/assets/**/*.png
/port/assets/**/*.webp
/public/affiches/
/public/fonts/
/public/food/*.glb
/public/murals/
/public/props/*.glb
/public/props/*.jpg
/public/shop-interiors/*.webp
/public/sound/*.bank
/public/splash/
/public/traced/**/*.jpg
# ---- reference pictures: no game reads them; sealed where the licence is unknown
/docs/landmarks/refs/**/*.jpg
/docs/landmarks/refs/**/*.JPG
/docs/landmarks/refs/**/*.png
/docs/landmarks/refs/**/*.tif
/docs/landmarks/refs/**/*.webp
/docs/landmarks/refs/citeu/armeniens/Paris__Maison_des_Etudiants_Armniens_*
/docs/landmarks/refs/citeu/gardens/photo-MaisonInternationaleCitUniversitairePari*
/docs/versailles/*.png
/plans/bridgeheads/*.png
/plans/structure-audit/*/thumbs/
/tools/benchmark/modeling/runs/**/*.jpg
/out.glb
```

Tried in a scratch clone: 1,969 deletions, no file left untracked, no tracked file ignored. In the same commit: the change to `tools/link-assets.js` (section 5) and the text of section 4.

## 3. The other checkouts lose the files at the merge

Git deletes in a checkout what a merged commit no longer tracks (tried: `public/food` went from 52 files to 2). This holds for port-b, port-c, port-d, port-e, the main checkout and every scratch worktree, and again each time a checkout goes from a commit before to one after (bisect, switching branches). In each, after the merge, one of these:

    # from the bucket
    node /Users/dfeldman/assetmgr/src/cli.ts restore --only cityengine-atlases,cityengine-cars,cityengine-city-tables,cityengine-food,cityengine-greens,cityengine-kiosks-posters,cityengine-murals,cityengine-people,cityengine-props,cityengine-shop-rooms,cityengine-sound-banks,cityengine-splash,cityengine-statues-own,cityengine-surfaces
    # or from port-traced's disk, all of them, also the sealed ones
    rsync -a --from0 --files-from=/tmp/leaving /Users/dfeldman/cityengine/.claude/worktrees/port-traced/ ./

- Not while a build, a test or a ride runs there.
- A branch that changed one of these files gets a conflict (modify/delete). Take the deletion, keep the new file on disk, update its index.
- Name the indexes with `--only`. A plain `restore` also takes index `streetrunner`, whose files lie behind links (`public/facades/walls`, `palms`, `roads`, `models`) in the main checkout. Of the indexes here only `public/trailer.mp4` is behind a link; `restore` leaves it alone while its hash is right.
- `git clean -X` now deletes the binaries, and `git status` no longer shows when one changes. `python3 bakery/tools/binaries.py lay --to DIR` names each file that differs from its index.

## 4. For a fresh clone

README.md and docs/ASSETS.md (step 0), port/NEW-CITY.md in one line with a link:

> The game's binaries are not in Git. Put assetmgr beside this repository, then, before the first build: `node ../assetmgr/src/cli.ts restore --only cityengine-atlases,cityengine-cars,cityengine-city-tables,cityengine-food,cityengine-greens,cityengine-kiosks-posters,cityengine-murals,cityengine-people,cityengine-props,cityengine-shop-rooms,cityengine-sound-banks,cityengine-splash,cityengine-statues-own,cityengine-surfaces` (982 files, 241 MB, no key needed). Pictures for reference: the same with `cityengine-leftovers,cityengine-ref-docs,cityengine-ref-benchmark,cityengine-ref-plans`; it ends with 1 and lists the sealed ones as failed, which is right without the key.

A new or changed binary: into its index (hash, size, `localPath`), `lay`, `upload`, then commit the index. docs/ASSETS.md says in "what is committed" that nothing binary is; that becomes true.

## 5. What breaks

- **`tools/link-assets.js` (`npm run build`) stops.** It lets only tracked files and those with `extra.streetrunner.path` into a build: 819 files of `public/` would be "unmanaged". Where it fills `indexed`, add: for each file of the asset with a `localPath` that starts with `public/`, that path without `public/`. With it, none is left over (checked).
- **`port/tools/phone.sh build` stops.** It builds from `git archive`, which no longer holds `port/assets/ui/food.png`; `port/engine/CMakeLists.txt` compiles that in. Copy `port/assets/ui` in after the `tar`, or restore there.
- **A build in a fresh clone** stops for the same file until `restore` ran.
- `tools/asset-audit.ts` lists unused files by `git ls-files public` and would see few; same change as above.
- Tests that open these files (props, people, signs, poi and others in `port/tests`) need `restore` first. `port/tools/files.py check` looks on disk: passes here, fails in a clone without the files (and without the cities, as today).
- No change needed: `try-build.sh`, `world-snap-far.sh` and `check-far.sh` copy from disk. `phone-pack.py` and `loose-loops.py` ask Git only for text.
- Bake steps that write one of these files (ad-plan, upper, murals, …): Git no longer shows that the result changed; the index's hash does.

## 6. Proof

Scratch clone of the commit above, a folder as bucket, a throwaway key. A second checkout merged it and lost the files. Then `restore`: the first group without a key 982 files, exit 0; the rest with the key 988 files, exit 0. All 1,969 have the sha256 they had here. Without the key, 459 sealed ones are missing and named.

## 7. To decide, or unsure

- **440 photographs under `docs/landmarks/refs` are sealed**: maker and licence are not noted. For 38 the Commons title is known (`commons.csv`, `trinite/sources.txt`) and stands in `fileNote`; Commons refused the look-up of their licences today (429). They can be opened later, one asset each.
- Public with a mixed licence: the benchmark's sheets show the first Commons photograph of each building beside our renders; titles, makers and licences come from `buildings.json`.
- Sealed for lack of a licence: `public/fonts/metropolitain.ttf` ("All rights reserved"), `out.glb`, `public/traced/m0`–`m7`.
- `statues-webp/droits-group` and `droits-toga` are now sealed (licence "unrecorded"). The models they are copies of are public in the bucket, in `assetkit-models-paris`: seal those too, or open these.
- Public as before, not checked: letters and posters drawn with macOS fonts.
- `port/assets/poi/*.bin` is a database under ODbL: public is what that licence asks for.
