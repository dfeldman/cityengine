# Park and street props

Made: `public/props/prop-*.glb` with their pictures and `index.json`, 24 December 2026. Note: `props.md`.

Order:
1. ml1, `/scratch/bh/props`: `props.sh` runs `pictures.py` (FLUX.2 klein, `list.txt`), then `models.py` (Hunyuan3D 2.1 **and** Trellis 2 for each, through Modly), then `skins.py` / `skin.py`. `depth.py`, `common.py` help; `sheet.py`, `sheet3.py` make the judging sheets.
2. A person or a model judged them; the choice stands in `set.txt`, `set2.txt`: name, engine (`huny` / `trel`), yaw, triangles.
3. Mac: `fitall.sh` runs `fit.py --dry` (one-material parts, colours from its table MAT) and `painted.py` in Blender on ml1 (coloured parts). `mk/`: what `fit.py` gave the bake of each.
4. `pack.py` writes the library: `python3 -I build/live/props/pack.py`. Its input is `out/`, kept as source `cityengine-props-fitted`.
5. `runtime/tools/stones.py` (in git) adds the eight stones afterwards.

`edit*.py` changed the game's code, not the models. `redo.txt`, `redo.sh`, `list-later.txt`: never run.

Missing here: the FLUX pictures and the closed skins (`/scratch/bh/raw`), last seen on ml1.
