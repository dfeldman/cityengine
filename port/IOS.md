# The game on an iPhone (rewritten 23 December 2026)

Our own C++ engine (sokol, Metal), the new traced renderer, no Godot. Target: iPhone 15 (A16, 6 GB, iOS 27). Everything goes through `tools/phone.sh`; each step stands alone.
**State (23 Dec, evening): compiles for the phone (566 shaders, 0 failed), 101 MB, signed locally. The three presets, the measured ride and the ladder have not run anywhere yet, not even on the Mac or in the simulator; `STREET_SKY` is a guess.**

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

`--cap=30|60` caps the frames (the measured rides use 60).

## Thin bodies far off

LOW and MIDDLE draw cars and people much farther than before, as thin bodies made at load from the simplest model (`geo/far_form.hpp`: a car 380 triangles with its own paint, glass and round wheels; a person 240 with bones and clothes; no shadow). `carNear` / `folkNear` end the full bodies sooner, and whoever is behind the eye is left out (`godot/src/far_view.h`): that pays for it.
No new shader. HIGH has none yet (its fields are 0: as before). `carThin = 0`, `folkThin = 0` switch it off. State, numbers and what is open (the fences round tree beds too): `build/live/notes/far-forms.md`.

## Measuring

`--measure=40 --measure-skip=10 --label=NAME`: hands-off on one fixed route in real time, no settings read, a line a second to stdout and `Documents/ride-NAME.log`, a picture, the end (`engine/app/measure.cpp`).
- `PHONE-START`: pixels, the memory limit (`limit` = footprint + what is left), the card, ASTC. `PHONE`: frame mean and worst, `gpu` (whole frames, from the command buffers), `step` + `draw` (CPU), `mem` (phys_footprint),
  `left` (os_proc_available_memory), `heat` (thermalState), `stalls` and `hold` (waits for tiles), `noshader` (must be 0). `PHONE-SUM`: the whole ride. No `PHONE-SUM`: the system ended it, the last line says at what memory.
- GPU ms compare features; frame ms sit at 16.7 as long as the phone keeps up. The first ride after an install packs textures and compiles shaders: `ladder` throws one ride away.
- LOW stands first, in the middle and last in the ladder: what those differ by is heat and chance.

## Traps

- A phone cannot bake shaders: a new shader text must be in `engine/shaders/variants` (a ride on the Mac with the same `--phone=` writes it), then `build`.
- `shader.*` lines of `tune/shaders.conf` are baked in; `quality.*` and plain numbers are read from the pack.
- The simulator needs its own app (`SIM=<udid> tools/phone.sh build keep`, `install`, `data`, `run`): its frame times are the Mac's.
- The pack holds whole folders plus what one logged ride read (`build/ios/files.log`, GP_FILELOG=1): without that log it lacks the kits and `src/` files and the app ends at once. A file only another place or person needs may still be missing.
- Stack: the main thread has 8 MB (`-stack_size` in CMakeLists); a phone gives 1 MB otherwise.
