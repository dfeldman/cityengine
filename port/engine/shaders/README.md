# engine/shaders: what is compiled, and what it costs
`variants/<key>.gdshader` are the shaders the game's materials ask for (key: FNV-1a 64 of the text; `ENGINE_COLLECT=1` writes new ones).
`tools/bake_shaders.py` turns them into `build/shaders/<slang>.json`. The key does not change when an included file does.

- Bake: 4 jobs (`J=`). A shader whose text with all includes is unchanged is taken from `build/shaders/cache`: 47 s for all, 1.3 s when nothing changed.
- Mac: then `tools/metal_libs.py` (needs Xcode, 3 min the first time) writes `metal_macos.libs`, the programs compiled ahead.
  Without that file, or for a text it does not know, the game compiles the text itself, as before.
- Web: then `tools/lite_shaders.py`. `first.txt`, `warm.txt`: what the first bundle holds and what is begun early. `draw-ms.txt`, `cut-ms.txt`: what texts cost.

## Measured (Mac, 60 s ride by day, seed 1, 1280x800, desktop preset, first start)
| | Paris before | Paris now | San Francisco before | San Francisco now |
|---|---|---|---|---|
| programs made | 142 | 115 | 140 | 117 |
| their compile time | 81.5 s | 0.05 s | 76.5 s | 0.02 s |
| the same without `.libs` | | 43 to 50 s | | not measured |
| pipelines, time the game waits | 59.7 s | 0.002 s | 58.6 s | 0.002 s |
| ready to ride after | 130 s | 5.6 s | not noted | 4.7 s |
| worst picture in the ride | 7454 ms | 39 ms | 3870 ms | 53 ms |

"Before" was forced cold with `ENGINE_COLD`; "now" is a copy of the program under a new name, as that switch does not reach ready-made programs.
Pipelines are still made, by Metal's own threads; what needs one is left out of the picture until it is there. Films and test pictures wait instead
(`ENGINE_ASIDE=0|1`).

GPU time, warm, old and new in turn: San Francisco day 14.2 and 13.8 ms. Paris day 26.8 and 26.6, Paris night 26.4 and 26.0, San Francisco night 14.3 and 14.9
(one run each by night). An earlier set, new always first after a Paris ride, gave San Francisco day 14.0 and 15.3; runs differ by about 1 ms.

| | before | now |
|---|---|---|
| variants | 1208 | 1065 |
| different programs among them | 574 (after the shadows' cut) | 536 |
| `glsl300es.json`, all variants baked | 138 MB | 93 MB |
| `glsl300es-first.json`, gzip | 6.1 MB | 2.3 MB |
| browser, compiled aside, 80 s ride, one run: Paris, San Francisco | 4.4 s, 3.0 s | 1.2 s, 0.5 s |

The browser runs were headless on this Mac and their Paris routes differed: a hint, not a measure. Phones were not measured.

Ten dearest before (ms, KB of fragment text): cartoon-static 4953/479, whole 3930/469, shadow 3429/478; facade ground whole 2811/312, plain 2733/316;
road paving 1726/198; another facade 1636/278; road paving whole 1626/197; facade shop 1512/329; goods 1492/95.

## What was done
- Shadow shaders end at `ENGINE_SHAPE_DONE;` (put it after the last `discard`) and light nothing: cartoon-static 478 to 16 KB, facade 329 to 5, road trail 190 to 2.
- Equal texts share one program and its pipelines (`src/programs.inl`); natively a program is made when first drawn.
- 143 variants that the code cannot ask for are gone.

## What multiplies the variants
Two thirds are `road-material`: KERB, COBBLE, ASPHALT, PAVE, TRAIL (kind of road) x SETTS, GRASS_DETAIL, ROAD_DETAIL, LITTER (preset) x LITTER_SITE x LAYER_PULL,
each plain, whole (`ENGINE_WHOLE`, no discards), as a shadow, and both. A ride uses about 13 of them.

`LAYER_PULL_K/C` has two values here. `ground_port.h` says 0.04/0.6 since 24 Dec, but `tune/city.conf` still says 0.02/0.2 and wins where it is read.
Both sets are therefore needed: do not delete either until the two agree.

## Left
- Programs a ride makes fell by a fifth, not by half. LITTER_SITE as a uniform would save 2 or 3 a ride; about 35 of the rest are shadows of 1 to 5 KB.
- `tools/try-build.sh` and the iOS app do not carry the `.libs` yet: copy `metal_macos.libs` beside the `.json`; for iOS run `metal_libs.py --slang metal_ios`
  and add the file in `CMakeLists.txt` beside `metal_ios.json`. `--strip FILE` makes the bundle without those texts (6 MB instead of about 100).
- signs (109 KB) and furniture (109 KB) still have long shadow texts.
- Browser, Paris: some trees are white. They were before this work too.

`ENGINE_SHADERLOG=FILE` and `tools/shader_report.py FILE` give these tables for a ride.
