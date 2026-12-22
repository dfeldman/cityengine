# Owner's list, 2026-12-22 (x: done and seen, native and web; n: seen native, web still to check)

Aim: feature parity with the TypeScript game (without Grand Theft Bicycle), then judge the browser build with everything on. If it is fast enough, C++ becomes the primary version.

- [n] Rider's face; first person (H); simple faces (brows, lips) for the crowd
- [x] Ground near the camera changes shape and texture as the ride moves
- [n] Map search box: arrow keys and clicking move the cursor
- [n] Paste coordinates with cmd-V / ctrl-V, everywhere
- [n] Highlighted lines on the road for the coming turn
- [n] Up / down arrows change the power (+ and - already do)
- [n] Cars: glass is flat shaded; too little traffic compared with the TS game
- [n] Graphics options, on/off, to experiment; resolution setting
- [n] Shift with WASD (paused look round) faster
- [n] Decline a delivery; free ride
- [n] Tours (final checks left, see TODO.md)
- [n] Statues not loading?  Posters?  3D signs?  Critters and birds?  Planes and other things in the air?
- [n] Transit: board trains, trams, funicular, cable car, ferris wheel, tethered balloons
- [n] Observation points on tall buildings
- [n] Loading screen: first load and jumps (matters most in the browser)
- [n] RIDE-DOGS / RIDE-ENTERTAINERS lines out of an ordinary run
- [ ] Saves on the web, pack downloader, iOS build
- [ ] Parity audit: PARITY.md
- [n] HUD: a portrait layout for phones; nicer, with different font sizes; small pictures for the order
- [n] km/h or mph as a setting; elapsed time (for real trainers)
- [n] A covered window must keep loading and riding (macOS gives it no drawables)
- [n] A quick look tool (`port/tools/look.py`): change a building, road or terrain, build, small picture of that place, as the TS edition had
- [ ] Trailers, as the TS edition shoots them (captions, transitions; reuse its code); needs tours
- [ ] Dev tools: port the few used often (look, ride photo sheet, soak); list the rest for archiving, ask before moving any
- [n] Settings screen with groups: graphics, performance, world (people, traffic, animals, boats, aircraft...), weather and time of day, HUD layout (owner, 2026-12-22)
- [n] Traffic lights light up; rain; litter, leaves, graffiti; FXAA; private cars kept off Market Street
- [n] Sound cues; gamepad (keys and effort trigger); speed streaks and widening view; landmark notes (I); boulders on the cliffs; coast (Z), clear the route (N)
- [n] Buildings a few hundred metres off: windows smear over the facade (automatic detail reduction), found with the look tool 2026-12-22
