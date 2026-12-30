# Food in the delivery basket

Made: `public/food/*.glb` (50 models, 48 used), 24 December 2026. Note: `food.md`.

Order, on ml1 in `/scratch/bh/food`:
1. `food.sh pictures` runs `pictures.py`: FLUX.2 klein draws each line of `list.txt` on white; seeds are fixed in the script. `pics.py`, `common.py`: cut-out and tests.
2. `food.sh models` runs `models.py` (Trellis 2 through Modly; Hunyuan3D 2.1 for a few plain shapes) and `skins.py` / `skin.py` (one closed skin).
3. `look.py` coloured views; `finish.py` in Blender 4.5: welded, 4,000 triangles, one 512 px WebP.
4. `sheet.py` the judging sheet; `runtime/tools/food-index.py` (in git) the index. `orders.txt`: order name to model.

Missing here: the FLUX pictures, the raw meshes (deleted after thinning), and a record of which engine made which model. The pictures may still be on ml1.
