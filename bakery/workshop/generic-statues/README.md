# Generic statues (gs-*)

Made: `gs-*.lod0..2.glb` in the asset kit, `runtime/assets/statue-models-generic.json`, 25 December 2026. Counts: `table.txt`.

1. FLUX.2 klein: `flux.txt` / `flux.jsonl` and `flux2.*` (prompts), run by `runtime/tools/flux.py`.
2. ml1: Hunyuan3D 2.1 and closed skins with the scripts of `../props`.
3. `fit1.txt`, `fit2.sh`: `genfit.py` thins, bakes crevices in neutral grey (Blender 4.5.15) and writes the table. `mk/`: its settings for each.
4. `count.py`, `places.json`: where statues without a model stand; `runtime/tools/generic-statues.py` (in git) writes the lists.

`all.json` (1.0 MB, from OpenStreetMap) is in the source `cityengine-generic-statues-made`. The OSM extracts it came from (767 MB, `genstat/osm`) are not kept here: they are cuts of the regional files.
Missing here: raw meshes.
