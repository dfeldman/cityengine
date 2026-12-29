# To do, new renderer (branch port-traced). Written 23 December 2026, evening, before the usage limit

Details per subject: build/live/notes/*.md (not in git, on the Mac). Everything decided and found: CHECKLIST.md. Differences to bikenyc: LOOK-NOTES.md.

**The owner's second list of 23 December: OWNER-LIST.md, first of all its part A.**

Landmarks that only the TypeScript game has: LANDMARKS-LEFT.md (written by tools/landmarks-left.py).

## 1. Collect the long jobs
- ml1, one after another (log /scratch/bh/evening.txt, "END" when over; while /scratch/ce/game/gpu-busy exists no game or studio starts there; if END is there and the file still is, delete it and run `mlmode off`):
  - statue and fountain models: /scratch/bh/photo-batch.txt, meshes /scratch/bh/raw; then notes/statues.md "Fit and check"
  - building parts test: /scratch/ce/spike/jobs/DONE and gpu.txt; then the buildings spike goes on
  - FLUX, 80 pictures: /scratch/bh/flux/out, log.txt; surface textures (notes/materials.md 3) and 48 posters and billboards without words (CHECKLIST: headlines in our fonts, atlas by tools/affiches, backlit at night)
- Rented machine (address: build/live/rent): 19 tour films, /scratch/ce/films-*.txt and /scratch/ce/game/soak/films/<city>-<tour>/f*.jpg with time and place on each. Fetch, make mp4 (ffmpeg on the Mac, 10 a second) and contact sheets, look through for faults, send the owner the films
- Mac: long rides build/live/me/soak.txt; all tests build/live/me/check.txt (worktree ../port-test, remove afterwards; landmarks_test did not compile there only because geo/wall_taken.hpp was not yet committed)

## 2. Helpers at work when this was written (each writes a note and reports)
facade parts (haus) | facade styles and detail (odds) | colonnades, thin arcades, flickering plazas and glass (arcades) | fountains, first 48.869214,2.309089 (fountains) | empty land (land) | torn clothes (clothes) | landmarks, Louvre, cemeteries (materials) | bridges, quay walls, tunnels, floating cars, no motorways (bridges) | plants and street furniture (greens) | people and animals pictures

## 3. Next helpers
1. Shops (notes/shops.md): Fisherman's Wharf doubled signs, old rooms in landmark models, streaks behind glass, pharmacy cross, Paris at night
2. Posters and billboards, once the pictures are there: Paris; keep San Francisco's funny ones
3. Ocean Beach (owner): around 37.763946,-122.511047 a big step with water in the middle of the beach, and odd things drawn there. Owner: "it's well inside the sand area though", so not the waterline: start with the ground heights inside the beach at that spot (terrain samples, tile edges, sea bed carved or seaClamp applied too far inland, coastline ring). Compare with the TypeScript cures of late December (main checkout, read only: src/render/beach-surf.ts seaClamp/seaShore SEABED_*, tools/seabed.ts carveSeabed); check the whole beach and other sands by calculation (ground against sea level, steps between tiles)
3. Roads (notes/roads.md): Powell St track and sunk car, skid marks and grates, Lombard's edge
4. Walls (notes/walls.md): bike stuck at a wall, landmarks whose walls differ from the map, park railings
5. Play test (notes/play.md): metro, tram, funicular, streetcar; Ferry Building camera
6. Colonnade system, boats, statues still without a model

## 4. Main
- A new ~/CityRide (tools/try-build.sh) once the tree compiles and Paris and San Francisco look right; tell the owner time and what to look for: C key, set-back windows, walls that stop the bike, tracks, ground resistance
- C key, menu bar, map jump buttons: try them; sign fix on a long ride
- Speed on the Mac (owner, 23 December: fine): facades detail, rain, rayScans
- V from first person now starts behind the rider: see it once in the new build
- Linux, iOS and web builds; dusk and night look-over; RENDERER.md; final test run

## 5. For the owner
- Statues by Landowski (Montaigne, Briand, Edward VII), before a public release
- Fonts for large 3D lettering; somebody who reads Chinese for the signs

---
# Older list

# To do: C++ port (paused by the owner 2026-12-22, about 17:30)

Aim: feature parity with the TypeScript game (no Grand Theft Bicycle), then measure the browser build with everything on; if it is fast enough, C++ becomes the primary version.
Owner's requests with ticks: `OWNER-LIST.md`. Row by row audit: `PARITY.md` (several rows still say Missing though done). Engine notes: `SOKOL.md`. Tools: `TOOLS.md`.

**State at the pause:** all of `port/` is committed to master. It builds natively, and a 60 s headless ride passes in both cities. The last browser build is OLDER than sound, boulders, gamepad, streaks, landmark notes, tours, film and all the people and animals below. `port/build/engine` (the owner's copy) is older too: `cmake -S port/engine -B port/build/engine && cmake --build port/build/engine -j 4`.
After any new source file, run the first of those two again (files are listed at configure time), or the link fails on missing symbols.

## 1. Half done: finish first
- **People and animals** (agent stopped midway; its code is in the tree, unreviewed): `godot/src/{people_port,zoo_port}.*`, `baked_people.h`, `tile_rays.h`, `geo/{people,zoo,zoo_herds,skinned_glb}.hpp`, `geo/sim/players.hpp`, tests `people`, `players`, `zoo`.
  - Wheelchairs: seen working. Prams, skaters: built, picture not judged.
  - Beach crowd, cable-car passengers, buskers, court players, zoo and bison: code written, NOT confirmed in a picture. In the 60 s smokes the zoo drew nothing (no zoo near the route), beach and cable counts were 0.
  - Left: pictures of each, run the new tests, frame cost before and after, option rows, PARITY rows 25-30.
- **Tours, delivery beacon, trailers** (agent stopped in its final checks; unreviewed): `engine/app/{tours,film}.cpp`, `geo/game/tour.hpp`, `tests/tour_test.cpp`.
  - By its notes: tours run and end, end card and energy pictures right, trailers rendered for both cities. Sample: `/private/tmp/claude-501/s/252194635435/scratchpad/tours/trailer-paris.mp4` (temporary folder).
  - Left: see the green drop-off beacon, final smokes, SF tour film with the display on, tours in the browser.
- **Facade smear at a few hundred metres:** fixed in `engine/src/scene.cpp` (sharp corners are kept when far meshes are reduced) and seen in one Paris view. It costs triangles: 3.73 M to 4.69 M there. Left: frame time, SF, and the browser.
- **Look tool** `port/tools/look.py`: works for landmarks in Paris. Left: `--ll`, `--at`, `from=` and SF not tried; small pictures exaggerate the mesh reduction (it goes by pixels), so pass a finer `--lod` for them; a load took 50-110 s on the busy machine.

## 2. Not started
- Camera keeps out of tree crowns and walls (PARITY 39)
- Corner map; touch map button; steering by holding (weaving)
- V: copy the view
- Ambient occlusion and sun shadow maps (TypeScript has them on High only)
- Crash guard; 3D signs check; SF rain at night looks very orange
- Rider textures in the pack lists and the browser's texture cache
- Development tools: `TOOLS.md` lists 92 that could be archived. **Ask the owner before moving any.**

## 3. Written, not tested
- Keys Z (coast), N (clear the route), Backspace, Shift with up/down, ? (key list): built, never pressed in a test
- Gamepad: only by a simulated pad (map button, right trigger), never a real one; nor in the browser
- Speed streaks and widening view: not seen in a picture
- iPhone build with the new interface; settings switched during a ride in the full cities; long hands-off rides

## 4. Before the verdict on the browser build
1. Shader sweeps for both cities (`ENGINE_COLLECT=1 cityride --headless --pack-sweep --city=...`; SF about 10 min, Paris about 40). The sweeps of 2026-12-22 finished but predate the newest shaders.
2. `J=4 bash port/engine/tools/build-web.sh`; ride both cities in the browser (`web-run.mjs "ride-smoke=90&city=..."`). Two missing shaders were reported on free rides: 85f8748b91036041, a8d15623a86ccf0e.
3. Frame rate in the browser with everything on, GPU time included (never measured there). Earlier figure: about 3 ms of CPU a frame.
4. `check.sh`, the native and web matrices, the Godot build, the iOS build, soaks: none run since the interface, transit and later work.
5. Bring `SOKOL.md`, `PARITY.md` and `OWNER-LIST.md` up to date; rebuild `port/build/engine`.

## Known open points
- `packs::INDEX_URL` is localhost: needs a real address before release (uploading to R2 needs the owner's yes)
- Paris packs untested; 20 people seen from packs against 118 from loose files
- Browser memory rose from 1526 to 1782 MB over restarts
- Noto Emoji licence files disagree with each other (noted in `ASSETS.md`)

## Steep hills in San Francisco (2026-12-23): what is left
Checks: `tests/hills_check.cpp` (layers, cars), `free_rider_test hills san-francisco` (rider, camera). Causes below are guesses unless they say otherwise.
- Rider still leaves the ground, or the camera goes under it, on the way down: Cable Roadway (x -6584, z 6436; camera 2.3 m under), South Street (-6126, 6011; 1.8 m under), Locust Street (-6783, 7140), Macalla Road (3679, 2147), Glendale Street. At Locust and South the street's own heights are 2 to 4 m off the terrain next to it; whether the bake or the runtime is wrong was not settled.
- Ground over the road by more than 0.6 m: 37.80357,-122.47080 (1.85), 37.87508,-122.53379 (1.36), Guerrero 37.75659,-122.42331, Market 37.75660,-122.44192, 37.76122,-122.39267, Crossover Drive 37.76919,-122.47844. Mostly ramps, cuts and tunnel mouths: look at them with part B and C.
- Taylor Street: the bike hops 0.39 m on the way down. Filbert at 37.80030,-122.41835: the pavement stairs stand clear of the ground at their lower end, with a shadow under them (seen in build/live/hills/slope.jpg).

## Tunnels, both cities (2026-12-23): what only a new bake can heal
Checks: `tests/tunnel_check.cpp` (rays against the drawn tubes), `free_rider_test tunnels CITY` (hands off, both ways), `tests/under_check.cpp` (every street under a deck).
- Only streets the bake marks `bore` get a tube (San Francisco 5 tubes, Paris 30). MacArthur Tunnel, Presidio Parkway, La Defense's roads, the Etoile underpass, Autoroute de Normandie and others come as plain or cut streets and lie open. Most are motor roads that nobody can ride; seen from beside they are missing roofs.
- Three Peripherique bore edges near x 4296, z -3708 fork, so they have no tube.
- Paris, two decks ending in one another, the rider stands on the higher drawn one: Avenue du Maine (-744, -2300), Robert de Flers (-3445, -1142), Longues Raies (-7405, 3555), (-6646, 3528), Division Leclerc (-6675, 3550), (-6685, 3730), Cour du Midi (4170, -3222: ground above the ride graph).
- The ride graph still holds stairs; `geo/ride/stairs.hpp` closes them when it is read. Baked anew without stairs, that list and `asMapped()` can go.
- Streets leaning more than 0.3 m edge to edge: service 37.80207,-122.41899 (2.0 m), Larkin 37.80349,-122.42162 (0.58).

## Paris: ground painted as a stone wall ("sand dune"), 2026-12-23
Cause: where the bare ground is steeper than about 39 degrees, `finishRoads` (geo/city_roads.hpp, CLIFF_GRADE_*) paints it as stone courses. Where no quay or retaining wall line stands in front, the terrain grid's own lumps show, with a torn upper edge. It is not the revetment and not city_retaining.hpp. Raising the limit would not help the near-vertical ones; they need a wall line (OSM, or BD TOPO construction_lineaire) or a runtime wall along the step.
- Seen in pictures: Tuileries terrace x -657, z 362 (teeth along the top); 48.86375,2.29467 (wavy wall); small heaps by the Concorde underpass ramp, x -950, z 518.
- `tests/wall_check.cpp` (FAR_OFF=4): 111 places of 25 m, about 16,000 m2, lie within 45 m of a quay wall and more than 4 m from it. By area, not looked at unless named above: x -5320..-5190, z 3576..3777; x -3033..-2973, z -57..25; x -2275..-2169, z 402..439; -2734,362 (seen); 1090,-424 (looks like a proper wall); -3324,-447; -4776,3681; -1350,415 (lumpy under the bridge); 754,-239; -5551,2875.
- The exact place in build/live/mv1.jpg was not found again, so the cause above is inferred for it. The new layer fit (ground_conform.hpp) is not to blame: the eight largest places round Concorde are the same with and without it.

## Tests left (23 Dec, 17:45): build/live/notes/tests.md
Street meshes with normals 2.46 long (city_street, lampglow); some 30 shop rooms no trade draws; garden_roses 1,1; city_furniture -3,2; Concorde statues; 149 landmark cases; a rule test for houses seated at their street front; one full round before the end.

## Transit follow-up (queued 23 Dec, start when a helper place is free; notes/trams.md has the steps)
- SF streetcar 1.37x -> 1.5x (people beside the track); a boarded ride in the game with seconds of missing tiles; the car drives on past what blocks it after 4 s: must not cut through people or cars (they step or pull aside); trams_test, sim_transit_test, traffic tests, long hands-off ride.

## Arcades follow-up (notes/arcades.md)
- One picture round: vault flap at 48.872143,2.301235, walk fronts 48.84053,2.31821 and 37.76895,-122.44960; then leftovers 48.84615,2.37629 (71 m), 48.83088,2.28928 (39 m), 37.78093,-122.47004 (22 m).
- Bofill Place de Catalogne: the TypeScript game's manifest on other branches has the same mix-up (montsud.json).

## Pots follow-up (notes/pots.md)
- Budget done 23 Dec late (pots about 350, plants about 400 near; cards and shader). Left: new places round terraces, courtyards, squares, stoop steps with a test (never at a door or on a ride path); triangles per tile and frame time with GP_OLDPOTS=1 against without; see balconies, a cafe terrace, the change-over at 8 and 20 m, night; seasons.

## Footbridges follow-up (notes/bridges.md)
- Low footbridges (notes/bridges.md, last part): not seen in the game yet; first D4 at 37.770248,-122.470155 (is a bridge still drawn?); ride graph still high at some (tests/foot_low_test.cpp); run free_rider_test; road lines of data/bridges-sf.txt unused.
- D4: which bridge floats at 37.770368,-122.470508 (edge 34470 or a tea garden model: deck_stack EDGES=40); grey block between two timber decks 37.766721,-122.468043 and steep green bank at the pond; see stone, steel, steps close by; ends test on the built mesh (128 of 1016 over 5 cm before); 31 with mapped outline; triangles.

## Invented walls at ground steps (notes/ground.md; off: geo/step_walls.hpp ON = false)
- Bercy 1,565 -> 871 steep triangles, holes stay; 13 ride edges cross. Close the gaps, move the line to the pavement's edge, 0 crossings, then pictures. San Francisco's spikes (posts 4 or 20 m apart) have another cause.

## Fences follow-up (notes/fences.md)
- Chain-link wire too faint at 10 m; see boards, tree-bed iron, terraces, hoops; crossing test for bed and terrace iron; frame-time average; a Tuileries spear stretch stands inside a hedge.
## Statues batch 2 (notes/statues.md "Fit and check, batch 2"): 11 subjects, 30 runs queued on ml1 (/scratch/bh/statue-queue.txt)
- Props (24 Dec): 144 of 150 pictures good; models run on ml1 until about 12:30-14:30 UTC. Then: judge sheets (haiku), fit.py, library rows, studio (props.md). Judge statues sm-v2-trel-7 and k-palissy-trel-1234 first. log-1, rock-serpentine, basin-tsukubai, statue-owl/-pelican/-eagle have no picture; 44 ideas in list-later.txt.
- Street furniture: litter beside San Francisco cans, wire bin film, level change while riding, night and shader cost not checked; Paris yellow wall letter box missing.
- Owner's builds: header edits during a build give a crashing game (CastFleet::begin); ride it, rebuild, only then try-build. Better: build from a frozen commit.
- Survey of San Francisco bridges (data/bridges-sf.txt): afterwards one helper looks at them in the game.
- Garden draws (93-175 for the kit at the pond, aim 60): plan in garden.md 'Fourth job', count first; low priority, the Mac is fast enough; needed for phones.
- Next FLUX batch, together with list-later props: more flyers (SF), more upright ads (Paris shelters, columns); then rerun tools/ad-plan.sh. Rerun it after every bake too.
- Posters seen in the game 23 Dec: plan file in use, no ad twice within 300 m among 9 spots looked at. Paris has too few upright ads: "Trois jours de pluie" three times within about 500 m. The outer/inner back of bus shelter ad panels is blank in both cities: hang a second ad there (different from the front), then rerun tools/ad-plan.sh.
- Transit: 3 cars (SF) and 7 people (Paris) an hour still run through; UNBUILT line unread; no picture of people making way (trams.md).
- Rocks/falls (rocks-3.jpg): pale torn sheets left of the Strawberry Hill falls; a hard-edged flat light-green triangle of lawn at the tea garden pond's near bank (tree in the falls' channel); library stones near the rider 1,280+ triangles: baked normal map plan in rocks.md.
- Gardens: Jardin des Plantes' ground .3-.7 m above its pond's water; Buttes-Chaumont 1001 draws, 3.1 Mtri in one view: trim.
- From the second look (LOOK-NOTES.md, last section), after the street-works helper: walls and kerb helper = items 1, 2, 7, 9, 13 (wall things every 5-8 m, wheeled bins + bags + cardboard, single bikes at poles, door lamps, furniture in groups); then 12 (standing poses), 15 (roof things). Captions from passers-by: for the owner to decide. Finds: parked by the owner (CHECKLIST.md).
- Furniture review: 24 kinds not found where looked, 9 placed but not judged (furniture-look.md): a second short look with ride-by places (sports grounds, playgrounds, parks).
- Lights (lights.md): park paths at night still nearly black between the path lights (wider pools or a little moonlight); a list of named squares always lit (Place des Vosges, Vendome, Union Square SF, Washington Square, Ghirardelli); cost on the Mac; shimmer in motion; cafe terrace garlands.

## Small old faults, what remains (23 December)
- F3 canal, 48.87836,2.37065: dark green sloping block about 14 m wide north-west of the crossing. Not a house, not in the tile's own meshes (buildTileFull), no named node (`who`), and it stays with GP_HIDE=fence,hedge,garden,wall,cartoon,street,decks: look among the parts made on the Godot side (sports, plants, landmarks without a name).
- F5 cameras in walls (Geary underpass, Palace of Fine Arts) and F3 Longchamp from the saddle: not judged. After a far jump (`ride`, rented machine) the rider stood on bare ground with no city after 110 to 120 s: slow machine or a fault of the jump, find out first.
- F6 Mount Sutro 37.75696,-122.45756: one dark opening beside the path, where the levelled path ends in a 1.4 m step within 0.3 m (StreetGrade has no shoulder): let the fill run out in a slope.
- F2: look at Alexander Avenue 37.84656,-122.47838 from the saddle once.
- Tests with stored results (grade_test, city_roads_test, city_ground_test) not run since these rules: wooden ramps, beach paths.
- Far jumps work on the Mac (three jumps, 23 Dec); the empty city after a jump was the slow rented machine (raise its wait). F5 (camera in walls) still to be judged: do it on the Mac.
- Look at the Bois de Boulogne's floor (wood-inside-park rule may have turned it green) and run grade_test, city_roads_test, city_ground_test.
- SF houses (odds.md): roof gear drawn at every distance (give it levels), building triangles +60 % in the Sunset, frame time unmeasured; roof colours from the air (pale flats, orange tiles); fillers seen close; H9 not ticked.
- One hands-off soak in both cities past everything new on the kerb (works, bins, pots, boards, fences): no stop longer than 15 s, no contact; then move the two pieces too near a lane (cone 48.881931,2.341205; bicycle near Mouffetard).
- Furniture rest (furniture-look.md, cameras there): Luxembourg grass through paths (second cure unseen), San Francisco pieces after the rust cure (terminal, stoop, basket, container), Morris domes, lamp bases, shelter panels, tree guards, sanisette door side.
- People's carried things (people.md): look at the colours after the winding fix (GP_LINEUP test row), then real walkers and cyclists in both cities; frame time with/without GP_NOCARRY=1; memory of the six runner bodies.
- GOAL (owner, 23 Dec 21:05, until 24 Dec 21:05): all outstanding projects done, and Mac, WASM/Chrome and iOS builds functional.
- Car wear (cars.md): close look 2-3 m, a moving car, buses/taxis/police; Paris has 11 % shabby instead of 5; Mac frame time.
- Bandshell: no distance levels for landmarks (32k triangles); golden lines of landmarks_test/transit_test for bandshell and Transit Center differ on purpose: renew them.
- iPhone: let the resolution (and a 30 cap) follow the heat and the frame time by itself (owner asked for lower resolution; LOW is at 0.5 already); look at MetalFX spatial upscaling on the A16.
- From the kerb look-over: backpack straps from the front, SF open lane still plain, mattress/tree guards/container/runners unseen, Tuileries lawns after the ground cure.
- Mapped sidewalks inside the carriageway (road too wide in our data; Mission Bay Blvd North 37.771304,-122.387314: 16 m, edge 0.4 m inside the wall): a pass over the road data with ride graph and lanes; needs care and perhaps a rebake.
- (owner: no better collision for now) Only for looks: bollards on the ridden line: steel one at 48.862568,2.310942 (27 passes) and 79 potelets; last cone and bicycle near a lane (works_test, kerb_test FAIL 1 in Paris).
- Player's outfits are down to 4 bodies in many colours since the arm-end cure (cowboy shirt and grey-green dropped: elbows puff up): more bodies with whole sleeves.
- HUD look-over for the distracted player (phone first): size of speed/time/next turn from 1 m away, prompts that pass by themselves, tap targets 60 pt or more, room for a picture-in-picture video in a corner.
- Fleet Week's two destroyers and the amphibious ship are still boxes (boats.md: reuse the carrier's hull and jets); gondola banner 'down to Salesforce Plaza' at the park.
- Sight card (Palais Garnier) draws over the delivery offer card when both show at once (seen in Paris, small window): stack them or hold one back.
- Flicker leftovers (notes/flicker.md): Isle House at 80 m; Salesforce Park ponds seen from the deck; Golden Gate: no walkers, not drawn with --view=1 from the saddle (test tool only?), Marin step lines; Longchamp; 20 metro mouths with the new low stone form not looked at.
- assetmgr: 727 sealed models uploaded and restored whole on 24 Dec (key: ~/assetmgr/.env and ml1:~/keys). Still to add: the later props of the batch, data/sound (other session). Branch sealed-files in ~/assetmgr not merged or pushed.
- Night lights leftovers (notes/lights.md): strings hanging in loops outside the crown (place des Vosges, Washington Square); Vosges lime rows dark; terrace shimmer 9.9 %; SF not seen after the last change; Union Square, Ferry Building, Embarcadero palms, Tertre not looked at; tile build 50 ms worst (was 35).
- Buses, Muni light rail (Metro) and the Paris metro cannot be boarded; only streetcars, cable cars, gondola, funicular and the like (trams.md).
- Shop doors not seen yet (notes/shops.md): San Francisco after the last fix, sliding doors, Paris at night; dark entrances in black fronts.
- Delivery times: with the busy downtown in, ride about 40 deliveries hands-off per city (builder, kerb_soak style, trainer mode, 100 to 200 W) and set DELIVERY_TIME so that a normal ride gets 4 to 5 stars, also downtown; maybe more time in busy zones.

**iPHONE: the owner needs it back at about 07:25 on 24 Dec 2026. Finish all phone work by 07:00; leave the newest good build installed (LOW, 30 fps), game closed.**

- Glass leftovers (build/live/glass.jpg, 23 Dec): 430 Bush St has a plain red box on the stone wall (sign or flag without a texture?); Les Miroirs (La Defense) lobby glass has speckled vertical lines and torn edges at the foot; Black arches left of 430 Bush are empty.

- NEXT HELPER (transit, when game places are free; notes/trams.md): ride in the real game one Ferris wheel, one balloon, one Embarcadero streetcar, one cable car, one Paris tram to its end, all with pictures/log of the seat's motion. Test a car parked on the track for good (pushing past, 1.2 m/s for 8 s, never yet exercised). Leftovers: cable car seat jump 1.8 m; one Paris tram end with no street near (view flips, rider put 1.46 km back); funicular sets down on a foot way.
- plain `fpv_test` fails since the new modelled hands (6 cut points: it measures the scanned arms); rewrite or drop.
- Paris 48.8790,2.3398: white strip and violet patch on the ground.
- Bike console: MPH/KM/H goes by city, not by the unit setting.
- WEB, next helper (after the memory helper's cuts are in; notes/web.md): first visit 18-45 s (pipelines one by one), memory Paris 1679 MB, Firefox and WebKit, tunnel light; downtown SF flat dark green ground at LOW where HIGH has paving (37.7922,-122.4014); new frozen copy with everyone's changes.
- Rain leftovers (notes/rain.md, `zsh build/live/notes/rain-all.sh`): first person, umbrellas, Paris drizzle, drips, awnings, car spray after the cut, phone level never run or timed; wipers, faster steps. Start when the rented machine has graphics again.
- Steep ground leftovers (notes/steep-ground.md): Telegraph Hill 37.8041,-122.4067 wall top stepped with a green streak; Ocean Beach promenade 37.7710,-122.5113 dark triangle = ground steps 0.5 m under one paving corner; low walls and rails never seen in a picture after the gaps; 10 holes at tunnel mouths not looked at; torn edges 180 m Telegraph Hill, 182 m Twin Peaks/Sunset.
- Turn ribbons (hud.turns) read as paint faults on the road (Kearny): redesign as soft arrows if the owner agrees.
- Moscone leftovers (notes/moscone.md, moscone-final.sh): North; West (preset 50 m high, should be three storeys with a glass corner); bigger banner lettering; climbing plants; distance levels, frame time; Metreon view. Also look at Sutter-Stockton garage, Medico-Dental, Marriott, Saks, JW Marriott after the sunk-window rule (blank or stretched ground floors?).
- Hands-off: brake earlier for cars downhill (Lombard, Kearny: met at 9-12 m/s); low walls (bank_edge.hpp) are not in the bike collision, he rides through them.
- ml1 /scratch runs full (126 GB): old test reference meshes golden/out in /scratch/ce/game/tests/port (9.8 GB) could move to the builder; needs the owner's yes. Until then prune the compile cache cc/ (files over 2 h old).
- Home windows (notes/homes.md): nets grey by day (should be off-white); half-drawn drapes leave the pane dark; cat, plant, lamp, sheet, shutters, television unseen; black Sunset garage doors with white dots; LOW about 0.6 ms dearer, measure on the phone.
- Downtown CPU (notes/downtown-cpu.md): 10.4 -> 6.6 ms full, LOW 7.2 -> 3.8; left: jerks of far walkers/cars in motion, Paris traffic steps every frame, sim_traffic_test, car-car touches 51 -> 94 in one run.
- Steep ground, third list (notes/steep-ground.md): 300 test rides at low walls: 25 stuck, 30 falls (hands-off or steered? find out, cure: nothing may hold him); Ocean Beach triangle still there; ragged bank top and raw wall end 37.8020,-122.4046; torn patches near Cliff House; Twin Peaks unseen; Paris mesh compare.
- Rooms: 415 of 4,811 downtown places still have the same room within 20 m (hair 162: more hair rooms); lamp tint not done; museums show only through small windows.
- Golden Gate round three (notes/gg.md): ride end to end both ways; more walkers; warm tower light, visible red cable lights; far Marin hills flat green; Bay Bridge lamps at night, ridable?; F10 dark alley, C5 shimmer. CHECK in other places: tr_sunSeen now ignores ground shadows within 45 m beyond the near shadow maps (traced.gdshaderinc): hills in Paris/SF at low sun.
- Tests (notes/tests.md): 189 of 207 pass; 18 left, 8 not looked into, 6 need Linux goldens.
- Coast (notes/cliffs.md): ride a ramp and beach path hands-off, seawall holds (it has no collision), coast ride Sutro-Chalet; Filbert Steps end 1.7 m above the street (37.8020,-122.4046); volleyball and beach fires missing?
- Marin round three (notes/marin.md): from the water boxes with few trees; one floating bush; many houses still city houses; LOW cost +1.3 ms, 108 more draws (merge). Check roofs in Paris (warm tints keep their own colour now).
- Clouds (notes/clouds.md): fog bank should cover the Gate itself; several cloud layouts; Mac and phone cost.
- Deliveries/tours (notes/deliveries.md): 36 s stop on Broadway SF; 21 of 96 sight cards and 10 of 152 stop cards whose sight never comes into view; 12 % of Paris metres against one-way (contraflow lanes?).
- Night (notes/night.md): LOW day +0.9 ms, night +0.6 ms on Montgomery since 7e34071f: find it before the next phone build; Seine streaks, Luxembourg paths, lobby light on the pavement.
- Web (notes/web.md): first visit 13.5 s (goal 10); late full shaders hold up to 1.3-2.6 s once each: split them; textures 51 MB after the start; WebKit loses its context at 35 s; mirrors and lobbies cut on every web preset (bring back on High).
- Golden Gate (notes/gg.md): people outside the rail at the south end; dark line in the air by the tower; farthest Marin hills green; Fulton ramp and beach path not ridden; C5: loose grey rods above Isle House (37.819444,-122.372336).
- Ragged edges (notes/ragged.md): humps in squares, kerb or edging strip round lawns, toothed holes on steep ground (Paris 105,000 m2), LOW look.
- Dusk: San Francisco very purple-red all over at 37.8078,-122.4750: less tint on asphalt and grass; red brick wall on the quai at 48.8530,2.3520 glows at night.
- Free riding (geo/ride/wander.hpp): SF start 946,61 stays 504 s downtown; seawall steered against for minutes: bumps and stops.
- Props (notes/props.md): lampheads need glowing glass; Lands End cliffs' own angular stones (cliff mesh) and Buena Vista cubes: what draws them?; redo list build/live/props/redo.sh after the food batch; assetmgr sealed entries for props.
- Memory (notes/phone-memory.md, round six): next lever facade vertices smaller; ride graph by region; loading frames up to 375 ms; full game p95 40 -> 53 ms in ONE ride: repeat on a quiet machine before trusting.
- LOW (notes/low-bench.py): Sausalito +0.4 ms processor (plant draws 464 against 392); MIDDLE and Paris/Sausalito pictures after the lamp cut not checked.
- Squares (notes/squares.md): 3,118 of 9,256 Paris areas still have bumps; steep Paris switches OFF until toothed holes are solved (Montmartre 208 -> 354 m2 with them on); edging cost not timed.
- Smoothness (notes/smooth.md): 18 alternating rides queued on the rented machine (look: zsh build/live/smooth/look.sh, END = done) answer whether full quality got slower; LOW loading 3 frames >100 ms (284); big textures while riding 32-47 ms; one big mesh still whole.
- Food (notes/food-game.md): 11 redos + props redo running on ml1 until ~18:45 UTC, then judge, swap stand-ins; sway in motion and rain not seen.
- Tests: 197 of 207 pass; suspect ride_run (another turn from step 2304, between cc11945e and b1e4e5a8); landmarks/tsport_lm 269 cases want their commits named once rocks are settled; city_furniture cite-mini new; signs, stairs SF, kerb, cloth, garden_roses.
- Rocks (notes/rocks3.md): riprap wants a broken-stone model (off); chert nearly black, lighten; Buttes-Chaumont island and pillar never seen; two falls stones angular from 25 m; Grande Cascade.
- Web (notes/web.md, web7): PC textures (BC) not in the pack; landmark shader swap holds 2.3-2.8 s; final pack ridden only 88 s a city; cold start, warm revisit, dawn, Mac comparison, landmarks not tested; mirrors and rooms off also on High.
- Stones (rocks4): LOW and frame cost of riprap/chert not measured; run tools/stones.py after every props pack.py; remade food not yet seen in the basket.
- iPhone LOW/MIDDLE: shop panes plain brown and homes without curtains, same causes as the web (notes/web.md web9, web10): give them the cheap room and the table of homes, measure on the phone.
- Sound: check on Mac/iPhone (podcast keeps playing)/web; banks into the packs; credits page; quality of compression; freewheel, trams, metro, foghorn, sea lions never heard; level-up and bumps on screen too (notes/sound.md).
- iPhone build of f86a26aa compiled 24 Dec 16:44 (build/ios/src), not signed, not on a phone; its data pack still lacks public/sound/*.bank.
- 24 Dec 18:05: going live waits: the token in .env may not deploy Workers ("No access to the specified service"). The live Worker is another version than worker/index.js of the main checkout (dash.html comes with max-age=3600, / with a 301). After its deploy: check g/ files unpacked = same, then zsh tools/web-upload.sh pages, then live rides.
- Tests: 198 of 207 pass (notes/tests.md): quays cite-mini newly fails since 762be35b (six tiles without wall meshes, two without trees: look whether the quay change dropped too much).
- Pont Royal: bring over the measured five-arch form (branch pont-royal-work, deec65b2 + feeab4c4, StructureStyle.arcade) after the Seine helper.
- Steep ground, fourth list (notes/steep-ground.md, steep4): still open: Cliff House patches, 37.8020,-122.4046 (green teeth, raw wall end), Mount Sutro step, end of Filbert Steps; looks and frame time of the new walls elsewhere; one steered ride of 300 goes through a low wall.
- NEXT WEB VERSION must have: nearly all statue models (missing from the live pack: 1,924 Paris files, 176 SF; web-index.py cured by the sound session, about 770 MB; check that no Landowski comes in under new names), grass in the Bois, Seine roads, low walls, page that fetches start files at once (startlist.py: record the lists again), new sound banks.
- When ml1's card is free: tell the sound session (truck sides E3, FLUX).
- WEB SHOP ROOMS (owner, 24 Dec, High, through the sound session: "every single shop interior looks like a bookstore"): shopInteriors = 0 on every web preset, toldRoom_/roomMap in lite_shaders.py draw one room with shelves. After the memory helper: on High one look at the shop's own picture (paris-m.webp, sf-m.webp are in the pack), else rooms by trade. Day brightness: sound session (SHOP_LAMP_DAY .72, SHOP_DAY 3.3, TR_ROOM_MOST 1.3): NOT to be published before it confirms them.
- Night (notes/lights.md, night5): palm before the Ferry Building dark, Vendome and Tertre without lights of their own, dusk not looked at, Union Square not judged; park paths between lamps: with the white-night helper.
- Aristide Briand memorial (quai d Orsay): both models so far were rejected (hole in the relief, loose bars), so a stand-in stands there; owner wants it in the public version: new try with other photos, or built in code, when ml1 is free. The other four Landowski works are placed and go into the next web version (web-pack.py leaves nothing out now).
- Browser grass (24 Dec, build/live/boisgrass.jpg): cured in tests; to commit together with web15 and the shop rooms (lite_shaders.py LOOK list, quality.h, tune/web-high.conf, options.cpp are shared by the three). Next web version needs: new program, new shader lists (731), web-high.conf. Still missing there: road texts KERB 2 and one TRAIL 3; Vincennes not looked at; blades cost about 5 ms at High (51 to 56 ms in the test): time it again on a quiet Mac.
- Doubled shop signs: cured in geo/shop_signs.hpp (computed over six areas, 9,378 signs: 1,849 -> 0); the "one board for neighbouring bays" line is in geo/signs.hpp, uncommitted (the sound session edits there too). TO SEE in the game: Xin Gainian by day, some lit signs at night, web and native.
- Paris news kiosks (build/live/kiosk.jpg, notes/kiosk.md): magazines in. Left: turn the open bay to the passers-by on the pavement instead of along the street; kiosk against bus shelter near 48.8713, 2.3430 (keep them apart by rule); pedestrians walk round the wings; frame cost, LOW, phone and web not looked at; a seller now and then.
- Browser on phones (the LIVE version RUNS on the owner's iPhone at Low, slow and hot, 25 Dec: Phone preset next, then heat) (web15, notes/web.md): Phone preset rides both cities, but page + graphics about 1,870 MB in Paris (aim 1,500): many iPhones would close the tab (a guess, no real phone tried). Next levers: graphics buffers (219 MB), a smaller program (130 MB compiled), a smaller area. After the next desktop version. A yellow patch on a Paris street in that preset: cause unknown.
- Landmarks (notes/lmgone.md): the Golden Gate draws 186,000 triangles at every distance (91,000 before its legs were whole): give it its own levels (LM_LEVELS). Still losing more than 5 % of their size from afar (computed): Louvre 12 %, Conservatory of Flowers 17 %, Cliff House 6 %. Not seen: after a jump, from the saddle on the bridge.
- Statues with their own model (notes/statues.md "after the rule", build/live/ownstat/next.tsv): 10 placed 25 Dec (Palissy, Bastien-Lepage, Wissant, Offenbach, Bartholdi angel, Becque, Gramme, Daphne, Briand wall, star "Aux oubliees"), to commit WITH the generic library (same files). Look at Daphne again; the star should lean; heights and most headings are guesses. Nine more and Briand front group: ml1 /scratch/bh/own/turn.sh makes them (last in the queue); judge and fit.
- NEXT WEB VERSION also: painted truck sides (assets/cars/sides-en.webp, sides-fr.webp, 0.6 MB each, only the city's own one loaded): check that web-index.py and the pack take them, and the start lists. The sound session commits its own files itself (rooms, plates, shop light, cats, trucks): wait for its word before freezing.
- Speed: the cheaper sun march (build/live/slow2/speed.patch) UNDONE 25 Dec: San Francisco 4 to 6 % faster, Paris at double pixels 4 to 6 % slower or noise (another game ran). Could come back for San Francisco or 1x only, after a clean run: notes/smooth.md.
- Night (notes/night.md, whitenight): white streets cured (bounced light fed on itself). Left: pale walls right beside the bike are still rather bright for a night (try EYE_BRIGHT 0.40 beside 0.47); Golden Gate Park path "ggpath2" nearly black between lamps; to see: rain at night, the browser at High and Medium, day unchanged by picture.
- Hedges off the paths (notes/hedges.md): done for Paris (Bois 4,313 m to 16 m). Left: check whether TREES really stand on paths in the game (raw data: about 1,340 in the Bois before the game's own clearing); a ride from 48.8624,2.2529 once showed bare ground only (city never drawn, rider moving): not looked into; hand-built hedges of San Francisco not checked; golden of tests/city_street_test.cpp to renew.
- Foch (notes/statues.md "Foch", build/live/foch.jpg): stands. Left: patina a little lighter (finish.py GREEN .40 .48 .44); solid for the bike, night, far level, browser list to test; to commit with the other statues. The list of 25 famous Paris statues without a model of their own stands there too (first: Louis XIV place des Victoires, Saint Michel fountain), and 9 of San Francisco from memory, unchecked.
- San Francisco kiosks (notes/kiosk.md, build/live/kiosk-sf.jpg): in: 25 stands, 46 poster columns. Left: the green is nearly black in the shade by day (lighten), script lettering NEWS hard to read; coffee and souvenir stands, LOW and web unseen; frame cost; sellers in both cities; Paris: 4 clashes of 567 left, two at bus shelters.
- BEFORE FREEZING the next version: look at vans and trucks close up in both cities (cars_real.h had a fault on 25 Dec that hid them; mended). If the sound session has not confirmed: take the committed geo/work_vans.hpp, godot/src/cars_real.h, godot/src/cars_port.cpp, shaders/van.gdshaderinc together.
- Generic statues and fountains (notes/statues.md "generic library"; build/live/genstat*.jpg): in. 963 statues in Paris, 110 in San Francisco, 268 fountains. Left: San Francisco, night and browser unseen; the new fountains are silent (sound scene reads furniture of kind fountain only); a tree hides one statue; 33 repeats within 400 m; build/live/genstat/own-model.tsv still holds works that landmarks draw already.
- Tunnel puddles and splashes (notes/rain.md, build/live/splash2.jpg): good for the rider. The "car splash without a car" at Stockton is most likely the fault that hid vans close up that evening (cars_real.h): look again with the mended file. Left: see bus, person, Seine underpass, drips, WebGL2; splash = 1 for the web at Medium and High; GPU time; the slab across the Paris tunnel near 48.8622,2.3290 (street cuts a tube too shallow). Files uncommitted until the sound session commits ride_port.cpp.
- Trucks: SEEN again in Paris with painted sides (sound session, 25 Dec), committed by it. The web list takes assets/cars/*.webp by itself (all of port/assets); web-pack.py: still check that sides-fr/sf.webp are in the pack. They are NOT in git, like other pictures: a fresh checkout lacks them.
- Browser textures of bridges and quays (notes/flatseine.md): cured in lite_shaders.py. BEFORE PUBLISHING look at 48.860621,2.291199 in the new pack: a test pack of 24 Dec 23:49 showed a concrete wall and sunken lawn across the square there (ground work half done at that hour, probably). Alma: the wide deck is plain black asphalt without markings, native too: its builder to find.
- Small jobs of 25 Dec (notes/small.md): raised roads have road surface and lines (in the web version AFTER web16); to do: golden tests of bridges and decks again, crossings on decks, San Francisco overpasses by picture, Paris kiosk green, Foch by night has no floodlight (the real one? look).
- BRIDGE GROUND (notes/bridges.md "Upper ground 2"): the cure of Varsovie at all covered roads brought nothing one can see (24 views; Gentilly worse): SET ASIDE in build/live/upper2/aside/wide.patch, only Varsovie is on. 225 pits with nothing below remain, causes not found: go place by place, from places the owner names, not by a rule for the whole city. Check: raised roads lie higher at 11 places since DECK_ROADS (1.58 m at 48.867565,2.414022).
- RAISED ROADS (notes/bridges.md "Raised roads, proof"): the 11 rises are cured by computation. Left: wedges where two ways meet at an angle (road samples low or missing: Paris 174 -> 304, SF 11 -> 69; helper on it); road drawn over 3 cm above ride height at ~7 % of samples (Paris 14958 of 213909, SF 14657 of 190836), mostly a ground road lying over a deck; flicker never judged in motion; Austerlitz, 4th Street, freeway overpass unseen. Must be settled before the web version after web16.
- WEB16 LIVE since 25 Dec 03:33 (commit 61b3b05d + cures 03d34bed): seen live in both cities, sound works when switched on (off by default). Next web version: bridge roads, trees off paths, Vosges limes.
- TRAILER (25 Dec, build/live/trailer/out): 30 s, with the owner for a look. Not posted. Splash film goes on the site only after a yes. Missing: painted truck, beach.

## Driving on the left (before Tokyo)
- Contacts (29 December). Cause of the jump in San Francisco seed 2 (162 car-to-car, 31 rider touches): Market Street. 120 of the 162 were there, all along it: its one-way carriageways run beside the main line in the direction of a map that keeps right, so the kerb lane of a car that keeps left lay against the oncoming lane. Now such a carriageway's cars keep to its far edge (`oncomingAtKerb` in geo/traffic/side.hpp, `Traffic::laneOf`; never asked where one keeps right). A map drawn for the left does not have the problem. Rides of 10 minutes, `tests/traffic_flow_test.cpp minutes=10`, car-to-car contacts / rider touches (each ride goes its own way, so a few more or less mean nothing):

  | seed | SF right | SF left before | SF left now | Paris right | Paris left before | Paris left now |
  |---|---|---|---|---|---|---|
  | 1 | 48 / 2 | 54 / 1 | 41 / 3 | 6 / 0 | 5 / 1 | 5 / 1 |
  | 2 | 39 / 2 | 162 / 31 | 67 / 0 | 12 / 1 | 20 / 0 | 16 / 0 |
  | 3 | 12 / 0 | 31 / 2 | 18 / 0 | 14 / 12 | 21 / 4 | 21 / 4 |
  | 4 | 12 / 0 | 28 / 2 | 20 / 3 | 15 / 3 | 17 / 2 | 23 / 1 |

  Left: Market Street's side carriageways are too near the two-way line for two cars to pass everywhere; lane paint there is not moved. `verbose=1` prints every contact with street, lane and place.
- One-way streets, roundabouts, mast-arm signals and mapped tram tracks still keep right: list in CITY-MODULES.md, "Driving side".

## Packs: declared files (done 29 December; ASSETS.md, Declared files)
Left:
- `port/tools/phone-pack.py` still has its own list (whole folders and a logged ride); make it a user of files.py.
- The web version comes from the declarations too (29 December: tools/web-version.sh, web-pack.py, engine/tools/web-start.mjs; the old scripts in port/build/live are out of use). Left: 1,681 MB in 30,526 files, 617 MB of it port/build (shader texts, packed pictures in two kinds): look for what no browser asks for; two pictures per city are still encoded in the browser at the start ("not in pack port/build/texweb/astc/..." in the console, tex-pack.py lacks their rule); splash.js holds its city numbers (STATS) by name, a new city shows none; the packed pictures of the rooms (tex-pack.py, "as a ride left them") come from a ride, not from a rule; a browser without ASTC fetches the ASTC start pictures for nothing.
- Local branch `port-b-packs-draft` (commit 1d982adf, not merged) has drafts to compare or take from: city_files.py, start-lists.py, splash and trainer from the city's data. Its lists by rule are replaced by port/data/files.
- `greens-c.png` (7 MB) was in San Francisco's start list and is `later` now: look at the first seconds in the browser.
- Code still opens files by path, not by declared name; the static check is what holds.
- A full `pack-sweep.sh` (about an hour) has not been run against the declarations.

