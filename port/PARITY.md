# Feature parity: TypeScript game vs C++ port (2026-12-22)

How this was checked: code read on both sides, plus headless 20-60 s rides of `port/build/engine/cityride` in Paris and San Francisco.
Headless counts prove a layer is built or placed, not that it looks right: nothing here was checked on screen. Other agents were editing the
source during the audit, so line numbers can move by a few lines. Unqualified C++ files are in `port/godot/src`; `app/` is `port/engine/app`.
Sizes: S under 100 lines, M under 500, L more. Grand Theft Bicycle is left out throughout.

**In progress elsewhere (not counted as findings):** rider's face, first-person view, map text cursor, paste, steering cue lines, arrow keys for
power, near-ground glitch; settings persistence, pack downloader, iOS build, report lines.

## Missing or broken, most noticeable first

| # | Feature | TS source | Port state | Cause | Size |
|---|---|---|---|---|---|
| 1 | Car glass and paint shading | assetkit `carkit/src/render/material.ts:143-206` | Broken | `cars_port.cpp:186` flips the normal when `!FRONT_FACING`. The world root is mirrored (`ride_port.cpp:619`); `port/engine/src/render.cpp:117` swaps the cull side for mirrored nodes but not the winding, so every visible car pixel counts as back-facing. Normals point inward: glass reflection is stuck at its maximum at every angle, and paint is lit from the wrong side. Only this shader uses `FRONT_FACING`. Try deleting the line first | S |
| 2 | Main menu | `game.ts:3335`, `ui/menu.ts` | Missing | No menu in `app/`; Esc only leaves pause or the map | M |
| 3 | Settings screen: all 26 entries of `ui/settings.ts` | `ui/settings.ts:128-169` | Missing | Many have a switch in `quality.h` (`--q.x=`) or an environment variable (`GP_TIME`, `GP_WEATHER`, `GP_FOG`), read once at start; none can be reached in the game | M |
| 4 | Choice of mode: free ride, deliveries off, couch / trainer | `modes.ts`, `game.ts:2097` | Missing | `ride_port.cpp:1195-1199` always starts deliveries with trainer rules | S |
| 5 | Decline or accept an offer | `game.ts:2246`, `ui/delivery-card.ts` | Missing | `decline()` is ported (`geo/game/delivery.hpp:188`) but nothing calls it; offers are taken after 12 s (`ride_port.cpp:1197`) | S |
| 6 | Guided tours (picker, stops, stop card, end) | `game.ts:2462-2543`, `game/tour.ts`, `ui/tour.ts`, `city/*/tours.ts` | Done 2026-12-22 | `engine/app/tours.cpp`, `geo/game/tour.hpp`, data by `tools/tours-bake.mjs`. Sights on the way too, in a tour and in free ride; six Paris notes (four bridges, Palais-Royal, Rue de Rivoli) have no place baked and never come up. No landmark card with orders on (`ui/landmark-card.ts`) | - |
| 7 | Posters: Morris columns, bus shelters, billboards, wild posting, taped flyers | `render/city.ts:6805`, `render/affiches.ts`, `render/posters.ts` | Missing | The poster faces are computed (`geo/city_helpers.hpp:315-356`) but no drawing code reads them; `public/affiches/*.webp` is never loaded. The furniture stands with blank panels | M |
| 8 | Ride speed | `modes.ts` (couch x2, trainer x1.25), `game.ts:1972` | Wrong | `geo/ride/ride_model.hpp:54` speedup is 1 and nothing sets it: half the TS default speed | S |
| 9 | Hold-to-steer weaving | `game.ts:1954, 3607` | Missing | Port only has turn requests and lane nudges (`RidePort::steer`), as in TS trainer mode | M |
| 10 | Sound: pickup, bump, spoiled, chime, level up, rotors | `ui/sfx.ts` | Missing | No audio code in `port/engine` | M |
| 11 | Delivery target lit up (building glow, beam, street column) | `render/beacon.ts`, `game.ts:2183` | Done 2026-12-22 | `godot/src/beacon_port.h` | - |
| 12 | Traffic lights that light up | `render/lamps.ts`, `game.ts:1540` | Missing | The signal timing runs and cars obey it, but no lens is ever lit | M |
| 13 | Parked cars in the distance | `game.ts:4166` (260 m), `street-fleet.ts:385` | Reduced | `cars_port.cpp:706` stops at 90 m (`quality.h` parkedRange) with no box stand-ins beyond | S |
| 14 | Boarding trams, cable cars, the wheels, gondola, funicular, balloons (B) | `game.ts:2745`, `sim/transit.ts` | Done 2026-12-22 | `geo/game/transit.hpp`, `transit_loop.hpp`, `engine/app/transit.cpp`; the cable car's other passengers (`render/cable-riders.ts`) are not ported | - |
| 15 | Start screen: city, mode, warnings | `splash.ts` | Missing | City comes from `--city` or the last ride | M |
| 16 | Loading screen | `ui/loading.ts` | Missing | Nothing explains the wait before the ride | S |
| 17 | Pay, stars, receipt, cash total | `game.ts:2317`, `game/delivery.ts` `rate` | Missing | `rate` not ported (`geo/game/delivery.hpp:3`); HUD shows level and count only | M |
| 18 | Energy bar and eating the order (E) | `sim/energy.ts`, `game.ts:1978, 2331` | Done 2026-12-22 | `geo/sim/energy.hpp` (golden in `tour_test`), `RidePort::set_energy`, `eat`, `refill`; the bar in `engine/app/hud.cpp`. Couch mode only, as in the TS | - |
| 19 | Rain | `render/rain.ts`, `game.ts:1240` | Missing | `rain.gdshader` exists but nothing uses it; `GP_WEATHER=rain` changes only light and sky | S |
| 20 | Litter, leaves, graffiti | `game.ts:518`, `render/litter-glsl.ts` | Missing | Shader is ported, but `LITTER` defaults to 0 (`facade-material.gdshaderinc:19`) and nothing turns it on. TS desktop Auto has it on | S-M |
| 21 | SF traffic and crowd zones, car-free Market St, slow streets, closed ways, empty service lanes | `game.ts:1320, 1333, 1373, 1416` | Missing | `ride_port.cpp:1169` and `:881` pass none of these. Cars drive on Market St, Sunset Dunes, driveways and through passages; tourist areas lack their extra crowds (x1.2 to x7) | S |
| 22 | On-screen touch controls | `ui/touch.ts`, `main.ts:231` | Missing | Touch only works on the map and the paused camera (`port/engine/src/window.inl:32`) | M |
| 23 | Junction arrows and exit names in the HUD | `ui/hud.ts:90`, `game.ts:3646` | Missing | `app/hud.cpp` draws speed, job, level and bump banner only | M |
| 24 | Landmark facts card (I) | `ui/landmark-card.ts`, `game.ts:2346` | Missing | Not ported | M |
| 25 | Wheelchairs, prams, skaters | `render/crowd-baked.ts`, `wheelchair.ts`, `pram.ts`, `skateboard.ts` | Drawn as boxes | `crowd_port.cpp:521` sends all three to the plain box figure | M |
| 26 | Beach crowd | `render/beach-crowd.ts`, `game.ts:997` | Missing | Not ported | M |
| 27 | Buskers | `render/buskers.ts`, `game.ts:1020` | Missing | Not ported (street entertainers are) | L |
| 28 | Players on sports courts | `sim/players.ts`, `game.ts:1438` | Missing | Not ported; courts are drawn empty | L |
| 29 | Zoo animals, bison | `render/zoo.ts`, `game.ts:1162` | Missing | Not ported | L |
| 30 | Passengers on cable cars | `render/cable-riders.ts`, `game.ts:1844` | Missing | Not ported | M |
| 31 | End ride and summary | `ui/end-screen.ts`, `game.ts:2215` | Missing | Not ported | M |
| 32 | Ferry and Metro travel (T) | `game/stations.ts`, `ui/travel.ts`, `game.ts:2169` | Done 2026-12-22 | `engine/app/transit.cpp` | - |
| 33 | Going up to viewpoints, Camera Obscura, Three Gems (O) | `game.ts:3017-3112`, `render/obscura.ts` | Done 2026-12-22 | `geo/game/viewpoints.hpp`, `engine/app/viewpoints.cpp` | - |
| 34 | Corner map (off by default in TS) | `ui/minimap.ts`, `game.ts:2356` | Missing | Only the full-screen map exists | M |
| 35 | Ambient occlusion and sun shadow maps (TS High only) | `render/post.ts:171`, `render/depth.ts:48` | Missing | No AO pass; the engine's `set_shadow` is an empty stub (`port/engine/include/engine/gd.hpp`), so `GP_SHADOWS=1` does nothing | L |
| 36 | Speed streaks and widening view | `ui/speedlines.ts`, `game.ts:3185` | Missing | Not ported | S |
| 37 | FXAA and soft leaf edges | `render/post.ts:16` | Not working | The engine stores the FXAA setting and never uses it; `set_alpha_antialiasing` is an empty stub (`port/engine/include/engine/gd.hpp:437, 197`). `quality.h` has both on | M |
| 38 | Gamepad | `ui/gamepad.ts` | Missing | Not ported | S |
| 39 | Camera avoids tree crowns, walls behind | `game.ts:3440-3500` | Missing | Inputs left neutral (`ride_port.cpp:74`) | M |
| 40 | Shoreline boulders | `render/boulders.ts`, `game.ts:988` | Missing | Not ported | S |
| 41 | Keys: Z coast, N clear route, K fog, V copy view, ? help, Shift for big steps, Backspace turn round | `controls.ts`, `game.ts:2453, 3191` | Missing | Not in `app/tools.cpp` `rideKey` | S |
| 42 | Bug reporter (dev only) | `ui/bugs.ts`, `game.ts:2892` | Missing | Not ported | M |
| 43 | Crash guard that lowers graphics; VR (experimental) | `ui/crashguard.ts`, `render/vr.ts` | Missing | Not ported | M / L |

There are no time trials in the TS game, so none are missing.

## Partly there

- **Deliveries:** offers, pickup, drop-off, routing, spoiling, levels and forfeit on a jump all run. The stop is lit up (row 11). Player choice and pay: rows 5, 17.
- **Traffic:** same level (dense), density (80 per km) and range (230 m) as the TS game. See the suspicions below.
- **Statues:** load by distance, but the models come from `/Users/dfeldman/assetkit` (`statues_port.cpp:32`). On another machine they need a pack or
  `ASSETKIT_DIR`, or pedestals stand bare. Metal texture maps are ignored. One SF model, `skygate`, is not in the model index.
- **Time of day and weather:** the looks are ported but only reachable by environment variable.
- **Search:** landmarks, streets and pasted coordinates. The online address lookup (`ui/geocode.ts`) is not there.
- **Paused camera:** turn, slide, zoom and Q/E work. No Shift for faster movement.
- **Quality tiers:** two (desktop, mobile) against three in TS (High, Medium, Low), chosen at start.

| | TS desktop Auto | TS High | Port desktop | Port mobile |
|---|---|---|---|---|
| AO / sun shadow maps | off | on | not available | not available |
| Bloom | off | on | on | on, 2 levels |
| Baked shade from trees and buildings | off (`city.ts:7019`) | on | on | mostly off |
| Film colour, vignette, grain | on | on | on | on |
| Litter | on | on | missing | missing |
| Antialiasing | browser + FXAA | same | MSAA 4x (FXAA not working) | MSAA 2x (FXAA not working) |
| Shop interiors, near grass | on | on | on | off |

## At parity (wired and on by default; "count" = seen in a headless run)

- **Ride:** hands-off riding, route finding, turn requests, U-turn, collisions and tumbles, start hold, jump to a place, pause and look round, power with + and -.
- **City:** landmarks (every builder named in both cities' manifests has a port: 5,529 Paris and 1,807 SF entries; the `*-unported.txt` lists and
  `landmarks-status.csv` are out of date), buildings, roofs, Paris houses, arcades, bridges, tunnels, stairs, quays, cliffs, far city, skyline.
- **Signs:** shop fascias, blades, corner plaques (count: 334 boards, 102 blades in 8 Paris tiles), landmark signs, both extruded 3D signs, road signs (count: 56 posts), Guimard metro signs, street clocks.
- **Life:** birds, critters, dogs, aircraft (all counted), crowd bodies, cyclists, scooters with riders, cafe diners, street entertainers, trams and cable cars, river traffic (counted as moving; none came in range).
- **Dressing:** ivy, mosaics, cemeteries, terraces, fountains, shop interiors, lamp glow, trees, plants, grass, market stalls. Flags, the big wheels, balloons, moored boats, Versailles vases and roundabout monuments are wired, but the test rides did not pass any.
- **Cars:** carkit bodies, wheels, liveries, lettering, lights at night, box stand-ins past 70 m.
- **Picture:** road, facade, water, rock and grass shaders, fog, sky, grade, bloom.

Every layer has a `GP_NO...=1` off switch; none is set by default.

## The owner's six suspicions

1. **Statues not loading: they load.** 18 models at the Tuileries, 0 failures; 2 in SF. The Paris start point has none in range. The likely gap is a machine without `/Users/dfeldman/assetkit`.
2. **Posters missing: yes.** Row 7.
3. **3D signs missing: no.** Both extruded signs in the TS game (Galeries Lafayette, Ghirardelli) have assets and are wired (`signs_port.cpp:180`); neither was passed in a test ride.
4. **Critters and birds missing: no.** Same spawn chances as TS (`geo/birds.hpp:680`, `geo/critters.hpp:955`). They are sparse in both: 0-4 birds and 3-4 critters at a time in the test rides.
5. **Much less traffic: not in the simulation.** 120-190 moving cars, no pool full. SF should even have more than TS (row 21). What is proven to be less is parked cars past 90 m (row 13). After a jump on the map the streets nearby start almost empty and fill from 220 m away, but the TS code does the same.
6. **Glass flat shaded: yes.** Row 1.

## Left out on purpose

- Grand Theft Bicycle.
