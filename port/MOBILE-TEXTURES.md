# Mobile textures: audit, VRAM compression, measurements (2026-12-13)

Code: `godot/src/tex_compress.h` (`tc::load(path, flipY)`), wired into the five raw-file load sites. Nothing else in C++ changed
except a stats block in `ride_port.cpp` and two print lines in `main.gd` (`RIDE-TEXMEM`, `RIDE-TEX`).

## 1. Audit: every texture the port loads at runtime

| Texture | Loaded by | Files | On disk (PNG/JPG) | In memory, RGBA8 + mips | ASTC 4x4 (8 bit/px) | ASTC 8x8 (2 bit/px) |
|---|---|---|---|---|---|---|
| Facade element atlas `public/facades/atlas.png` (2048x5376) | `ride_port.cpp`, `city_port.cpp` (`atlasTex`) | 1 | 4.9 MB | 58.7 MB | 14.7 MB | 3.7 MB |
| Wall pages `public/facades/walls/*.png` (512 and 256 `-far`) | `ride_port.cpp` worker, per style, on demand; `city_port.cpp` | 48 | 5.7 MB | 41.9 MB | 10.5 MB | 2.6 MB |
| Road surfaces `public/roads/*.png` (512; `sheet.png` unused) | `ground_port.h need()` | 9 | 2.8 MB | 12.6 MB | 3.1 MB | 0.8 MB |
| Palm textures `public/palms/*.png` (fronds 1024x512) | `veg_port.h texture()` | 14 | 1.7 MB | 29.3 MB | 7.3 MB | 1.8 MB |
| Rock diffuse `public/rocks/textures/*.jpg` (only `rock_grey_diff` is loaded, flipped) | `ground_port.h need("rock")` | 3 (1 used) | 0.2 MB | 4.2 MB (1.4 used) | 1.0 MB | 0.3 MB |
| Tree/plant material textures, asset kit `trees/textures` (57) and `plants/textures` (51), 512 px bark/leaf/ARM/normal, jpg | `veg_port.h texture()` (albedo only; the `_arm_` and `_nor_` files are NOT loaded: "bark normal / ARM maps left out on mobile") | 108 (about half are albedo, 35 loaded in a 2-minute ride) | 60.8 MB (all) | 390 MB (all) | 97.6 MB (all) | 24.4 MB (all) |
| Tree GLBs (`VEG_GLB=1` path only) | external `uri` textures, same `texture()` | same files | | | | |
| Landmark models, cars, lamps, sky, shadows | no texture files (procedural geometry/colour; sky and shadow shaders are procedural) | 0 | | | | |

Runtime-generated, left uncompressed on purpose (not routed through `tc::`):

| Texture | Where | Format and size | Why uncompressed |
|---|---|---|---|
| Grass mask | `layers_port.cpp` | R8, `GM::window`^2, rewritten every frame (`update`) | data, updated each frame; compressed formats cannot be partially updated |
| Grass height | `layers_port.cpp` | RF, `GM::heightCells`^2, rewritten | float data, precision matters |
| Grass blade | `layers_port.cpp bladeImage()` | RGBA8, small, soft alpha ramp | tiny; the shaded alpha ramp bands badly in block formats |
| Crowd / bone / animation textures | `crowd_*` (another agent's code, not touched) | float matrices | float data must stay raw |
| Normal maps | none are loaded today | | If added: ASTC 4x4 with `COMPRESS_SOURCE_NORMAL` (Godot stores RG), or ETC2 RG; never ASTC 8x8 (blocky lighting) |

Measured on the 2-minute ride (`--ride-smoke=120`, cite-mini area): 51 files loaded, 208.9 MB raw with mips, 53.8 MB as ASTC 4x4.
The facade pages are used as per-style shader inputs (RGBA, alpha is read as data), so they stay RGBA ASTC.

## 2. Compression

* `tc::load()` replaces `Image::load_from_file` + `flip_y` + `generate_mipmaps` at all five load sites
  (`ride_port.cpp` atlas and wall pages, `city_port.cpp` atlas and pages, `ground_port.h` roads/rock, `veg_port.h` palm and tree textures).
  These textures are loaded by C++ from raw files, not through Godot's resource importer, so `.import` settings do not apply to them.
  (If assets later move under `res://` and are loaded by `load()`, the equivalent is `rendering/textures/vram_compression/import_etc2_astc=true`
  in `project.godot` plus per-file `compress/mode=2` with mipmaps on; the C++ path was chosen because every source is an external PNG/JPG.)
* The first load encodes and writes `<repo>/port/build/texcache/<fmt>/<hash>.tex` (header + the packed mip chain). Key: path, mtime, size,
  flip, format. Later loads memcpy the blocks into an `Image` with no decode and no encode: 51 files in 23 ms.
  The cache is a one-time offline conversion of downloaded sources (the exported game would ship these packed files instead of the PNGs),
  not a computed bake stage. `port/build/` is not in `.gitignore` at the moment: add `port/build/texcache/` before committing.
* Formats: default `astc4` (ASTC 4x4, 8 bit/px, what Apple GPUs and modern Android want). `GP_TEXFMT=etc2` writes ETC2 (Godot picks RGB8 or RGBA8; untested here) for older Android; `GP_TEXFMT=astc8` is 2 bit/px (see quality). `GP_NOTEXCOMPRESS=1` is the old raw path (RGBA8 + mips).
  Godot 4.8's image compressor offers only ASTC 4x4 and 8x8 (no 6x6).
* Source mode is GENERIC (not sRGB): the port's shaders sample these as plain unorm and do their own decoding.
* Cold cost: 49 files took 24.2 s to encode (the 2048x5376 atlas dominates) and starved the tile worker (24 tiles in 120 s instead of 63).
  The cache must be warmed once, offline, before a device build; an ASTC encode is not a runtime step. (A `--texcache` warm-up flag
  that only calls `tc::load` over `public/facades|roads|palms|rocks` and the kit textures would be the next small change.)

## 3. Measurements (macOS, Apple Silicon, windowed, `--ride-smoke=120`, 640x400, warm cache; both modes PASS)

| | raw (`GP_NOTEXCOMPRESS=1`) | ASTC 4x4 |
|---|---|---|
| `RENDER_TEXTURE_MEM_USED` | 228.9 MB | 67.7 MB (-70%) |
| `RENDER_VIDEO_MEM_USED` | 1558 MB | 1398 to 1430 MB |
| texture bytes loaded (CPU side, mips included) | 208.9 MB | 53.8 MB |
| texture load time on the tile worker | 511 ms | 23 ms (cache hit) |
| GPU ms/frame avg (4 interleaved runs each: raw 8.8, 9.7, 6.6, 8.2; ASTC 8.5, 10.1, 8.8, 8.9) | about 8.3 | about 9.1 |

GPU time is within run-to-run noise (about +/-1.5 ms between identical runs): the scene is vertex bound (about 2.9 M primitives per frame,
4 M road and 4 M tree triangles in the tris list), so texture bandwidth is not the limiter on this machine. The win is memory (-161 MB of the
1.5 GB video total) and, on a phone, bandwidth and working set; ASTC decode is free on Apple GPUs. No GPU ms win is claimed.

Visual check: `port/godot/tex-raw.png` and `tex-astc.png`, same `--shot` camera (default overview, 640x400). PSNR between them 46.2 dB, RMS 1.2 of 255;
the largest local differences are tree and tile-edge pixels (tree placement noise between runs), not texture blocks. A 3x crop of the highest-diff block
(Haussmann facades) is indistinguishable at that size. Not yet checked at street level: palm/frond and tree-leaf cut-out edges under ASTC 4x4
(alpha is stored with the same 4x4 blocks, so edges should be fine; ASTC 8x8 would soften them) and the facade atlas window panes up close.
ASTC 8x8 is not recommended for the atlas (hard pane edges) or any alpha-tested foliage; it is a candidate only for the `-far` wall pages
and road surfaces seen at a distance (saves about 20 MB on disk).

## 4. Exported-size estimate

Fixed assets the game ships (atlas, wall pages, road surfaces, palms, rock): about 15.3 MB as PNG/JPG today, **36.7 MB as ASTC 4x4 with
mip chains** (14.7 atlas, 10.5 walls, 3.1 roads, 7.3 palms, 1.0 rocks), 9.2 MB as ASTC 8x8. ASTC is bigger on disk than PNG but
mmap-ready and 4x smaller in memory; a zstd or deflate pass on the packed file (the .pck / app bundle compresses) typically takes ASTC 4x4
to about 50 to 60 percent. Tree and plant material textures from the asset kit add 97.6 MB as ASTC 4x4 (60.8 MB of jpg today), of which only
the albedo files (about half) are loaded; dropping the unused `_arm_`/`_nor_` files leaves about 48 MB. Practical mobile total with the full tree set:
about 85 MB at ASTC 4x4, about 21 MB with ASTC 8x8 on the far/ground set and 4x4 on atlas, foliage and trees. Peak texture memory in a ride
is about 68 MB at ASTC 4x4 against 229 MB raw.

## 5. Open items

* Warm-up tool for the cache (above); `.gitignore` for `port/build/texcache`.
* Street-level alpha edge and atlas check; a second pair of shots through the rider camera.
* Wall pages as one Texture2DArray (the translated shader has `pageTex`) would let ASTC arrays share one allocation.
* If `GP_TEXFMT=etc2` is wanted on a device, confirm Godot's mobile export picks ETC2 when ASTC is absent (on desktop GPUs without ASTC, Godot decompresses on upload).
