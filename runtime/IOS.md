# The game on an iPhone (rewritten 23 December 2026)

Our own C++ engine (sokol, Metal), the new traced renderer, no Godot. Target: iPhone 15 (A16, 6 GB, iOS 27). Everything goes through `tools/phone.sh`; each step stands alone.
**DEADLINE: the owner takes the iPhone back at about 07:25 on 24 Dec (Mac time): all phone work ends by 07:00, nothing running on it. Order: (1) memory cap, LOW's peak at or under 1.4 GB; (2) the tree fences' flashing with the new cure, once it is in the tree; (3) MIDDLE at 30 for 15 min (done once, see below); (4) landscape margin and a landscape ride, both ways; (5) the rest. The last one leaves the newest build that rode well installed, at LOW, 30 fps, game closed.**
**State (23 Dec, 23:30): an even 30 pictures a second on the iPhone 15, 15 minutes each, San Francisco by day, portrait: LOW stays "cool", MIDDLE "cool" to "fair". 30 is the only rate (the owner).**
**Limits for LOW (it must fit an iPhone 13: A15, 4 GB): at most 20 ms of real GPU work a frame, measured with the GPU kept busy (`still`); at most 1.4 GB, start included. MIDDLE at most 2.0 GB, only with 6 GB or more. What does not fit goes to MIDDLE. Memory does not meet this today.**

## Measured 23 December

GPU ms of a capped ride are NOT a load: the GPU seems to lower its clock until the work just fits (same LOW: 14.6 ms at 60, 31 at 30). Only `tools/phone.sh still` (engine/app/still.cpp: 4 pictures for each one shown, A B A B standing still) compares. One place only so far (ride start, 378 draws, 0.98 M triangles), stopped by hand after that; LOW at 0.5 = 12.4 ms:

| scale | 0.3 | 0.4 | 0.5 | 0.65 | 0.8 | 1.0 | msaa 2 at 0.5 |
|---|---|---|---|---|---|---|---|
| ms more or less | -4.3 | -2.3 | 0 | +4.4 | +9.3 | +18.0 | +0.5 (phone was "fair") |

About 6 ms do not depend on pixels, about 8.3 ms per million pixels do. By pass (vertex + fragment, they overlap): scene 4.7 + 9.0, sun shadow 4.9 + 1.8, display 0.6, out 0.6, eye 0.2, sky 0.2. First candidate to cut: the shadow rings' vertex work (coarser meshes there, or ring 0 every second frame). NOT measured: fxaa, shadows, bounce, mirrors, glass, scans, relief, glow, grass, plants, terraces, tile ring, MetalFX. Run:
`tools/phone.sh still NAME "noshadow:d5=1/0;shadow1:rayShadows=1/2;bounce:rayBounce=1/0;mirrors:rayMirrors=1/0;glass1:rayGlass=1/0;noscans:rayScans=0/1;glow:glow=1/0;up1:up=1/0;up2:up=2/0;shaders" --phone=low`
(up 1: graded at render size, then stretched; 2: MetalFX; neither has been looked at. "shaders": without each shader in turn. Relief, scan pixels, plants, terraces, tile ring need a restart.)

15 minute rides at 30 (`tools/phone-minutes.py NAME`, `tools/phone-pools.py NAME`): LOW 0.5: 30.0 fps every minute, peak 2016 MB. MIDDLE 0.65: 30.0 fps every minute, peak 2022 MB, 349 of 25914 pictures uneven. Single hitches to 100 ms in both.
Pace: a cap alone showed pictures for 1 and 3 refreshes by turns; `present()` in platform_apple.mm asks for two (LOW after it: 373 of 26311 uneven).

Memory, MB, MIDDLE:

| | load, 7 s | 1 min | 5 min | 10 min | 14 min |
|---|---|---|---|---|---|
| footprint | 1662 | 1750 | 1768 | 1768 | 1883 |
| heap in use | 1103 | 995 | 954 | 1001 | 964 |
| Metal, all | 449 | 696 | 814 | 811 | 896 |
| ... textures counted | 70 | 176 | 204 | 208 | 211 |
| ... mesh buffers counted | 11 | 136 | 222 | 210 | 291 |
| ... the rest (scans, grids, sky, targets?) | 368 | 384 | 388 | 393 | 394 |

What grows is the mesh buffers, mostly with 9 tiles loaded: not known whether districts differ or something is not let go. The heap does not grow, but about 1 GB is there from the first seconds: the first thing to cut for 1.4 GB; what holds it is NOT known.
Plan: (1) name the heap's owners (`heap` / `vmmap` on the Mac build with --phone=low, or counters by pool); drop CPU copies once a mesh or picture is on the card, if there are any. (2) buffers by kind and age; the same streets twice: does the second round stay flat? (3) one budget from os_proc_available_memory over textures, meshes, tiles, map data: least recently used out, textures halved, also at iOS's memory warning. (4) budget 1400 by hand, 15 minutes.

Governor (engine/app/governor.cpp; on in play, `--gov=1` in a measured ride, `--gov=0` off): goes by late frames (4 s on end) and heat, not by GPU ms; caps at 30, scale in steps of 0.03 down to 0.42, then glass, mirrors, msaa, bounce off. `TURN=left|right tools/phone.sh run ...` turns the picture on its side for a ride (compiled, never run).
Phone builds: from a frozen copy only; commits d5c64d43 and 138a8059 did not compile (half of other people's edits). The phone's build is named in build/ios/COMMIT (that file does not list the engine files copied in later: platform.hpp, platform_apple.mm, measure.cpp, governor.cpp, sokol_gfx.h).

## Tonight, in order (phone plugged in, unlocked)

```
cd port
tools/phone.sh build                 # only after a change: frozen copy of HEAD in build/ios/src, 5 jobs, 5 min the first time ("build keep": the copy as it stands)
tools/phone.sh pack                  # only after a data change: build/ios/sf-phone.zip
tools/phone.sh sign auto build/live/phone/dev.mobileprovision      # local only; done once already
tools/phone.sh install
tools/phone.sh data                  # the pack into the app's Documents; stays there when the app is installed again
tools/phone.sh run first 40 --phone=low
tools/phone.sh ladder                # tune/phone/ladder.txt, 40 s each, first 10 s thrown away, one table
tools/phone.sh play --phone=low      # free play, no measuring
```

`data` is `xcrun devicectl device copy to -d PHONE --source build/ios/sf-phone.zip --destination Documents/sf-phone.zip --domain-type appDataContainer --domain-identifier org.cityengine.cityride`.
If it fails: the phone in Finder, Files, City Ride, drop the zip in (file sharing is on). `PHONE=<udid>` when several devices are paired.
Two things may ask for the owner: trust the developer under Settings > General > VPN & Device Management, and "Trust this computer".
The signing holds a week (the date is printed by `sign`). It carries no entitlement for more memory.

## Presets: always the new renderer

`tune/phone/low.conf`, `middle.conf`, `high.conf`: fields of `godot/src/quality.h` over its mobile preset. An iPhone starts at LOW; the settings' Medium and High are the other two.
`--phone=low|middle|high`, and `--q.field=value` beats the file. Scanned surfaces, the walls' relief, colours and exposure stay in all three.
Without bounced light a street gets a fixed share of the open sky instead (`STREET_SKY`, `STREET_GROUND` in `engine/src/trace.inl`), so the picture keeps its brightness.

| Switch | What | LOW | MIDDLE | HIGH |
|---|---|---|---|---|
| scale3d | render scale, each side | 0.5 | 0.65 | 0.8 |
| msaa | edge samples | 0 | 2 | 2 |
| fxaa | edge filter | 0 | 1 | 1 |
| rayShadows | sun shadow rings: 13, 52 m | 2 | 2 | 2 |
| rayBounce | light between the houses | 0 | 0 | 1 |
| rayMirrors | reflections of the city | 0 | 0 | 1 |
| rayMirrorSteps | ... steps of a ray | - | - | 48 |
| rayMirrorReach | ... metres from the eye | - | - | 60 |
| rayGlass | glass walls | 0 | 0 | 1 |
| rayScanPx | scanned surfaces, pixels | 256 | 512 | 512 |
| raySkyPx | sky picture | 512 | 1024 | 1024 |
| glow | glow | 0 | 1 | 1 |
| viewRing | tiles round the rider | 1 | 1 | 2 |
| midRing | landmarks, tiles | 3 | 4 | 5 |
| lodThreshold | mesh error, pixels | 8 | 5 | 4 |
| crowdRange | people, m (thin from folkThin 22 / 32) | 110 | 115 | 80 |
| carFar | moving cars built by carkit, m | 30 | 45 | 60 |
| carThin, carReach | real cars: thin from, box from, m | 30, 170 | 42, 180 | - |
| parkedRange | parked cars, m | 150 | 160 | 90 |
| grass | lawns: tufts | 0 | 1 | 1 |
| plants | pots and shrubs | 0 | 1 | 1 |
| terraces | cafe terraces | 0 | 1 | 1 |
| murals | murals | 0 | 1 | 1 |
| affiches | posters | 0 | 0 | 1 |
| ivy | ivy | 0 | 0 | 1 |
| dogs | dogs | 0 | 1 | 1 |
| birds | birds | 0 | 1 | 1 |
| critters | small animals | 0 | 0 | 1 |

`--cap=N` caps the frames (measured rides: 30; `still`: 60).

## Thin bodies far off

LOW and MIDDLE draw cars and people much farther than before, as thin bodies made at load from the simplest model (`geo/far_form.hpp`: a car 380 triangles with its own paint, glass and round wheels; a person 240 with bones and clothes; no shadow). `carNear` / `folkNear` end the full bodies sooner, and whoever is behind the eye is left out (`godot/src/far_view.h`): that pays for it.
No new shader. HIGH has none yet (its fields are 0: as before). `carThin = 0`, `folkThin = 0` switch it off. State, numbers and what is open: `local/helper-notes-2026-12.md, far-forms`.

The flashing iron round street trees: bars of 5 to 9 mm under one pixel at half scale, and beyond 20 m a dot pattern fixed to the screen. LOW and MIDDLE now have rails and posts broad enough for a pixel (`bedBars bedFar fenceNear fencePlain`); garden fences and park rails get broad bars from `fenceNear` on. No shader changed. Pictures at `--phone=low` on the rented Linux card, not yet on the phone. State: `local/helper-notes-2026-12.md, tree-fences`.

## Measuring

`--measure=40 --measure-skip=10 --label=NAME`: hands-off on one fixed route in real time, no settings read, a line a second to stdout and `Documents/ride-NAME.log`, a picture, the end (`engine/app/measure.cpp`).
- `PHONE-START`: pixels, the memory limit (`limit` = footprint + what is left), the card, ASTC. `PHONE`: frame mean and worst, `gpu` (whole frames, from the command buffers), `step` + `draw` (CPU), `mem` (phys_footprint),
  `left` (os_proc_available_memory), `heat` (thermalState), `stalls` and `hold` (waits for tiles), `noshader` (must be 0). `PHONE-SUM`: the whole ride. No `PHONE-SUM`: the system ended it, the last line says at what memory.
- GPU ms of a ride do not compare features (see above). The first ride after an install packs textures and compiles shaders: `ladder` throws one ride away.
- LOW stands first, in the middle and last in the ladder: what those differ by is heat and chance.

## Traps

- A phone cannot bake shaders: a new shader text must be in `engine/shaders/variants` (a ride on the Mac with the same `--phone=` writes it), then `build`.
- `shader.*` lines of `tune/shaders.conf` are baked in; `quality.*` and plain numbers are read from the pack.
- The simulator needs its own app (`SIM=<udid> tools/phone.sh build keep`, `install`, `data`, `run`): its frame times are the Mac's.
- The pack holds whole folders plus what one logged ride read (`build/ios/files.log`, GP_FILELOG=1): without that log it lacks the kits and `src/` files and the app ends at once. A file only another place or person needs may still be missing.
- Stack: the main thread has 8 MB (`-stack_size` in CMakeLists); a phone gives 1 MB otherwise.
