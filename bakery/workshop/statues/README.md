# Statues made in this repo, statues cut from others, bridge masks

Made: the files of `indexes/asset-index-cityengine-statues-own.json`, the WebP copies in `asset-index-cityengine-statues-webp.json`, and `heads.json`, from which `runtime/tools/masks-bin.py` packs `runtime/assets/bridges/masks.bin`. 22 to 25 December 2026. Note: `statues.md`. Blender 4.5.15 on ml1.

- **WebP copies**: `ktx2webp.mjs` (also `runtime/tools/ktx2webp.mjs`): the same GLB with one WebP picture; geometry untouched.
- **42 statues from second photographs**: `second-photos/tools` found free photographs on Commons, `credits.json` has licence and author of each; `cutg.py`, `cutm.py`, `cutbase.py` cut them out; `gen.py` / `second-photos/photo-batch.sh` ran Trellis 2 on ml1; `solid-all.sh` and `solid.py` close the skin; `feet.py` measures the feet; `finish.py look`, `make`, `place`; then `runtime/tools/statue-index.py` and `statue-credits.py`. Rejected ones are in BAD of `finish.py`.
- **Pieces of indexed models**: `pav.py` with `pav.json` (bodies, seats, reliefs cut off), `trim.py` with `trim*.json` (stray pieces cut off).
- **Pont Neuf masks**: `mask.py`, `mask_fr.py`, `heads_spec.json`, `heads.py`.
- `live/`: start scripts and `statue-makers.tsv`, which engine made shape and paint of each of 1,130 models, collected by `runtime/tools/statue-makers.py`; `statues-without-model.tsv`: what still had none.

Missing here: the raw meshes (`/scratch/bh/raw` on ml1). The Saint-Michel figures were judged and not used.
