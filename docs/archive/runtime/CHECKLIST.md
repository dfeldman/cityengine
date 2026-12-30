# Traced renderer: what must be there, each seen in a picture under the new light (owner's goal, 2026-12-22)

P = Paris, S = San Francisco. Tick with the picture's place. "code" = exists in port/, never confirmed in a picture.

| Thing | P | S | State |
|---|---|---|---|
| Birds, about 30 kinds, flying and foraging: seen close up | | | in port |
| Animals: critters, dogs on leads | | | in port |
| Feral cats | | - | |
| Deer on the outskirts | | | |
| Zoo animals (two sites P; bison S) | | | code |
| Seals (Pier 39) | - | | |
| Waves on the beach; beach crowd, sunbathers | - | | code |
| Camera Obscura | - | | |
| Jugglers and entertainers; buskers | | | buskers: code |
| Scooter and motorcycle riders, wheelchair users, prams, skaters | | | |
| Biking NPCs | | | |
| People: groups, own speeds, better motion, new outfits; MORE clothing (owner, 2026-12-22: more garments, or recolours per garment) | | | |
| Court players | | | code |
| Landmarks | | | |
| Statues, about 1000 modelled: spot checks in both cities | | | in port |
| The special GLB boats, one by one | - | | in port |
| Tunnels, overpasses, bridges | | | |
| Plants, trees, grass, topiary, ivy | | | |
| Murals (new; the other game's are the standard; our own or openly licensed art, credited) | | | new |
| Graffiti, litter | | | |
| Plastic bags blowing in the wind (new) | | | new |
| Steam from chimneys and street vents (new) | | | new |
| People react when hit | | | |
| Street furniture, bins, bags | | | |
| Restaurants with outdoor tables | | | |
| Airplanes, fixed balloon, travelling balloons | | | |
| Transit: buses, trams, cable cars, metro, ferries | | | |
| Fire engines, police: plenty of them | | | |
| Boats, moving and moored | | | |
| Shops: open doors, coloured frames (P: most cream), mannequins in clothing shops, real names | | | |
| Curtains in flats | | | |
| Louvre, parisCivic, every custom building in real materials | | | |
| Cemeteries (granite, limestone with moss, slate, iron, gravel) | | | |
| Dusk and night: lit windows, lit signs and shopfronts, lamps that light the street | | | |
| Tours, deliveries, free ride; map and search | | | |
| Three views; hands-off riding for hours | | | |
| Credits for every maker | | | |

## Design choices to look at again
- Sacré-Cœur: the photo-made statues of Joan of Arc and Saint Louis stand on the piers of the porch (attached in `paris-statues-img2glb.json`); the church's own plain riders are drawn only from afar or where the models are missing.
- Sacré-Cœur stands at its measured height: raised about 4.7 m to the level of the parvis (surface model: dome top 207.3 m, parvis 124.4 m), so it is that much higher on the skyline than in the TypeScript game. `TUNE_rich_switch_SC_LIFT=0` puts it back.
- No new sound. The few cues already in port/ (pickup, bump) are left as they are until the owner says.
- Shadows and mirror pictures are worked out without noise, so no frame blending is needed and the edges keep 4x smoothing.

## Traffic that never holds the rider up (owner, 2026-12-22: "in our old one you get stuck all the time")
How bikenyc does it (read from its code; write our own, copy nothing). It simulates real traffic, but in the rider's favour:
- Green wave: about once a second, when the rider moves, the signal ahead on their street (4-75 m) is held green until they are through.
- Calm start: for the first minute after a start or a jump the rider's own street and the next ones get no new cars, and the ones close by are taken away.
- Cars keep to the side away from the rider and leave a gap to filter past; ones behind overtake (change lane, speed up to the rider's speed + 1.2 m/s, harder acceleration).
- Cars yield where the rider's path will cross theirs within about 3.6 s, at crossings too.
- Few cars: at most ~158 within 265 m, one per ~30-150 m of lane by how busy the street is; ~1 in 5 vans, trucks and taxis stop by the kerb.
- A car that has waited 50 s away from a light is removed when nobody sees it.
| Traffic: green wave, calm start, filter gap, overtaking, yielding, stuck cars removed (both cities) | P | |
| Signals: realistic heads. Paris: slim dark poles, near side, small repeater at eye level; SF: mast arms, black backplates, yellow-framed or green heads. Built by the traffic helper (geo/signal_heads.hpp); judge in the new light, by day and night | P | |
| Shop interiors: a much better variety, high quality (owner, 2026-12-22: "looking a bit out of place" next to the new street). Several rooms per trade, real depth, own lamps, goods in the window, the new light's exposure by day, dusk, night | P | 138 rooms in (tools/shop-interiors, public/shop-interiors); seen by day and at night in both cities. Open: GPU cost not measured; flat cut-out goods on SF's shop glass (from where was not found) stand in front of them |
| Write-up: how the new rendering works and how its speed compares with the old one, with measured numbers (owner, 2026-12-22) | P | needs old/new frame times, same place, idle machine |
| Switches for every costly part of the new light (mirrors, shadow size/reach, bounced light, scanned walls, rooms behind glass, lamps, leaves), with an iPhone preset (owner, 2026-12-22) | P | quality.h + options menu + engine TraceOptions; each measured on its own |
| Numbers and feature flags in text files (port/tune/*.conf), read at start and again when saved; used by generic buildings, light, traffic, people… (owner, 2026-12-22) | P | base/tune.hpp |
| Front and back lights on the rider's bike at night, lighting the road (owner) | P | |
| People sitting on café chairs look off: pose, height, feet (owner) | P | |

## Asked for on 22 December, evening
- Murals: 100 own pictures (tools/murals-gen.py on ml1, FLUX.2 klein; checked by eye, five redone), 28 of them abstract. Side walls beside a street front, or above a lower neighbour. Rates `murals.MURAL_RATE*` in tune/city.conf (first try was far too many). *Judgement: the painted wall's windows are covered; nobody will miss them.*
- Rooms behind windows: every shop has one, a flat or an office only now and then (`shader.facade-material.OFFICE_ROOMS`, `HALL_ROOMS`, `shader.shop-interiors.SHOP_UPPER*`).
- After dark a few windows flicker: televisions (`TV_SHARE`), fires (`FIRE_SHARE`).
- Pont de Bir-Hakeim: statues never existed in our data (being made from photographs); reflections of its colonnade ran down to the river as black pillars (trace_grid.hpp: what stands on a deck ends there).
- Heavy work goes to ml1: tools/ml1.sh (tests), /scratch/blender (rooms).
- Statues of all the other custom bridges, the same way as Bir-Hakeim's (asked 22 December; after it). 
- Real car bodies: 20 vehicles of the two downloaded packs (tools/cars, godot/src/cars_real.h, `carModels`): fire engine, ambulance, police car, yellow cab, garbage and tow trucks, buses in each city's colours. Every private car is a model; the generator (its proportions remeasured, `carkit::realShapes`) does vans, trucks and France's police and ambulances (the owner's idea, 22 December). *Credit Comrade1280 (CC BY 4.0) on the credits page.*
- Far water at all times, and the far city from hilltops (`farmass_port.h` HILL_ON); the ocean runs to the horizon.
- No two see-through rooms meet round a building's corner (`buildings.CORNER_CLEAR`); on landmark glass only two opposite sides have rooms.
- Translate everything the newest TypeScript has, on any branch (asked 23 December): done for the landmark builders (none were missing; four were old versions, five lacked lettering or paving), Eiffel by night and the Bagatelle railing gap still to be seen in the game; traffic islands need a rebake.
- Guimard métro entrances (asked 23 December): the stray METROPOLITAIN sign was Porte Dauphine's, whose canopy was in a list this branch lacked; Abbesses and Sainte-Opportune now have glass canopies (`models.hpp guimardOpenEdicule`).
- Motorcycle and cruiser (asked 23 December): `geo/moto.hpp`, `shaders/moto.gdshader`; a full machine within `MOTO_NEAR` m, a plainer one beyond. Motor scooters (classic and modern, some with a top box or a screen, `scooters::lookOf` by the vehicle's id) and kick scooters: `geo/scooters.hpp`, the same shader and levels. The parked rows of Paris (`motoparking`) are these machines too, drawn within `PARKED_TWO_RANGE` m (`parkedIn`).
- Cable cars (asked 23 December): `geo/cable_car.hpp`, the Powell car and the California Street car, same shader. Choices to look at again: every Powell car is number 26 and every California car 56, all in maroon and cream; the windows are open (no glass); lettering is drawn as strokes.

## Owner's wishes of 2026-12-23 (who has them: helpers, see build/live)
- Grass much better, near to far; paved courts instead of lawn beside city houses (lawn helper). Built 23 December: `shaders/lawn.gdshaderinc` (one table of constants a kind: formal, park, verge, meadow), `shaders/court.gdshaderinc` (yards, Paris and San Francisco), pictures drawn by `tools/lawn-bake.py`, dry hills `geo/dry_ground.hpp`. Settings: "Detailed grass", "Blades of grass" (`tr_grass` 0/1/2; phones 1). San Francisco's gold (`LW_GOLD`) is a guess, not measured from a photograph. Bushes, flower beds and tree feet: `geo/garden_plant.hpp`, `shaders/flower-bed.gdshaderinc`, `geo/tree_foot.hpp`.
- Empty ground (land helper, 23 December): MEASURED only, nothing drawn yet. Paris: 1,637 ha of default lawn left after the paved yards, about 920 of it bare on the aerial and not green on the map; 300 ha of car parks and rail land are flat grey. Choices proposed, not built: green on the aerial stays lawn; bare ground by its use; invented plain buildings marked as invented. Plan and numbers: `local/helper-notes-2026-12.md, land`.
- Louvre: its real stonework (Louvre helper). Boats more realistic (boats helper).
- Shop interiors must be SEEN: restaurant, bakery, clothes shop (shops helper: bigger panes, goods at the glass); homes, offices, mall, theatre lobby, classroom (rooms helper).
- Very steep San Francisco hills: layers, cars; tunnels, overpasses, decks (hills helper). Sports courts (audit helper). Children in some groups (people helper).
- Colonnades and arcades (geo arcades: rue de Rivoli, Palais Royal, place des Vosges): never very good; NOT started, next free helper.
- Lumpy slope instead of a quay wall by the river road SW of Concorde (x -828, z 592); with the hills helper.
- Signs (owner, 2026-12-23): better looking, never over windows, frames and differing shapes; second look at the POI matching (shops helper, same piece as the shopfronts).
- IDEA, not decided (the owner, 23 December: "I don't know if we need or want this feature, but it's really really well done"): dock the bike at Velib' / Bay Wheels stations, get off with a proper animation, walk about (slower, no handlebars), get on again. Would also serve deliveries (carry the parcel to the door) and looking at landmarks on foot. Must never hold up a ride with no input: off by default there, and he gets back on by himself.
- LICENCE, for the owner to decide before any public release (23 December, read in the file on ml1): Hunyuan3D 2.1 may not be used in, nor its results used, shown or passed on in, the EU, the UK and South Korea (section 5c). Many statue models (paris-statues-img2glb.json, guided ones) were made with it or with Hunyuan "mini turbo" (its own licence not read yet) or Trellis2; which one made which statue must be listed. Ways out: make those again with Trellis2 (its licence to be read), our own builders, or leave them out for those countries. OWNER, 23 Dec: Hunyuan is fine, all noncommercial, with credit (told that the clause is about territory, not money).
  Counted (tools/statue-makers.py, build/live/statue-makers.tsv): placed in Paris 671 shapes by Hunyuan3D 2.1, 30 by Trellis2; San Francisco 33 by Hunyuan3D 2.1, 76 by Tripo. Most Hunyuan shapes were painted by Trellis2.
- Sky and glass (glass helper, 23 December). Sky (`shaders/traced-sky.gdshaderinc`, SK_*): cumulus marched through a slab 1.25 km up, drawn into two pictures of 2048 x 1024 in turns, a sixteenth a frame (`raySkyPx`, read at the start: 1024 on phones); the dome, the mirrors, the haze and the bounced light all read it (`tr_skyAt`, `tr_skyUv`). Choices: no cloud stands before the sun (the streets are lit as if it were free); the eye gets 0.84 of a fair day's sky (`SK_EYE`), the streets the whole of it.
  Glass (`shaders/glass.gdshaderinc`, GL_*; `rayGlass` 2 all, 1 no rooms or frame depth, 0 sky only: phones): one quad a face, its uv in panes and storeys; frames, spandrels, blinds, rooms, plant floors and the lobby are worked out per pixel, averaged over the pixel far off. Custom towers: every TowerSpec "curtain" face, Montparnasse, Salesforce, Millennium, the national library (wooden shutters behind the glass); `TOWER_SHEETS=false` brings the old frames back. Generic: style "skyscraper" above its street storey (`KIND_CURTAIN`), near and far. Choices to look at again: one storey in 17 above 25 m is a plant floor, on every tower; a sheet that reaches the street gets a 5.4 m lobby whether the real one has it or not.

### Owner's ride, 23 December, 10:50 build
- [x] Cars float near 48.831237, 2.385357: parked cars. A street cut at tile edges gave all its pieces the kerb bays of whichever piece was built first, at the height of another piece's end, so a flat row stood in the air where the street dips; all over Paris (345 of 26,422 parked cars; now 0 of 13,096). BAYS_BY_PIECE in geo/city_roads.hpp. Moving cars and the drawn route were right.
- [x] Bridges and overpasses have no surfaces of their own: Pont Neuf in cut stone, ring road and San Francisco freeways in board-marked concrete over plated undersides, seen in bridges.jpg. Still to look at: Golden Gate and Bay Bridge steel
- [ ] Runners' arms splayed (people helper; the owner saw the older run)
- [x] Paused, camera taken round: only the arms were drawn (ride_port.cpp: people are put up again for the new eye) - seen by main on the Mac: the whole rider shows, also from first person
- [ ] Roof of Bercy 2 not visible from outside; no train tracks anywhere (speed helper, suspect 528465d6)
- [ ] **TOP: Haussmann facades** plainer than our first test street (research/teststreet, pictures build/live/want-facade-1/2.jpg): that one is built of moulded parts (consoles, running balconies, deep reveals, bracketed cornice, dormers, grooved ground floor), the game draws flat strips. Bring the parts kit in as instances with levels
- Free riding on motorways stays allowed for now (owner: "maybe not a big deal"). Tours, deliveries and hands-off riding keep off motorways, their slip roads and the Paris ring road's (tests/motorway_check.cpp: 1,157 routes and 3,600 km of wandering, 0 m). One exception on purpose: the tour over the Bay Bridge to Treasure Island (its text says nobody can ride there in real life); deliveries across the bay are off. NO_MOTORWAY in geo/ride/graph.hpp.
- Second rented machine: not now, owner keeps the idea
- Surfaces (materials helper, 23 December): 92 layers, 83 of them CC0 scans (tools/materials.txt, docs/credits/surfaces.md). An ordinary house picks its stuff, tone and AGE by its seed (shaders/facade-stuff.gdshaderinc): the age sets how dirty, and which render scan. Drawn atlas cells take the same surface where their tint mask says wall. For the owner to judge: most houses fairly clean, few black (FS_CLEAN, FS_STAIN); one stone house in five rendered (FS_TO_RENDER). Not measured: frame time, memory, the Mac (ASTC 6x6), phones.
- Greens (23 Dec): fallen leaves, scanned pots, weeds, balcony boxes, open tree beds, bark scans are in the build; only the leaves are seen in a picture (rue Mouffetard). Settings: LEAVES_*, KICK_*, PER_TREE, GUTTER, SHOP_POTS, FOOD_POTS, WALL_WEEDS, BALCONY_GREEN, GREEN_NEAR, GREEN_FAR. Off: GP_NOLEAVES=1, GP_NOGREENS=1. Note: local/helper-notes-2026-12.md, greens
- Goods outside shops (23 Dec): 85 % of the shops that should have goods now have them round rue Montorgueil, about 63 % round bd Saint-Germain and in Chinatown (was about 10 %). The cause was our reading of the map: mapped pavements counted as streets of their own. Choices worth a second look: on a narrow pavement 1.2 m stays free (`WALK_LEAST`), 1.6 m where there is room; 1.9 m from the middle of a foot street (`LANE_FREE`); shares by trade `P_*` (postcards 0.42). Paris fronts: about 7 of 10 shops in the house's own cream stone, half of these with frames in a colour (`STONE_SHARE`, `STONE_EAT`, `STONE_BAKE`, `STONE_COLOUR`); name painted on the glass at 4 of 10 (`GLASS_NAME`).
- Things fixed to a wall (23 Dec): `geo/wall_taken.hpp` lists what is taken on a wall (the whole shop first, then ledges, brackets, awnings). Paris street plates ask it: at the corner on free stone 2.4 to 3.5 m up, over the fascia where a shop fills the corner, else none. Test `poi_bays_test plates CITY lat lon reach`: 256 of 977 plates lay on a shop before, 0 of 868 now. San Francisco has no wall plates. Posters, murals, ivy and lamps do not ask the list yet. Choice worth a look: grocers, florists and bookshops stay open after dark, so no goods stand before a shutter (`shopfront::openNumber`); Chinatown shops with a Latin name get a Chinese trade word (`MIXED`, `ZH_QUARTERS` in tools/sign-scripts.py; not checked by a reader).

- Map: beyond 3 km (FAR_M, map.cpp) "Jump there" is the first button and what Enter does; nearer, "Ride there" with its minutes. Both always offered.
- Roads and pavements (roads helper, 23 December; note `local/helper-notes-2026-12.md, roads`): setts, squares, asphalt, worn paint, kerbs, pavements by shader. Choices the owner may want otherwise: old big setts in Montmartre, Mouffetard, Versailles and a third of the other quarters; squares OpenStreetMap does not describe get arcs (70 %) or slantwise rows; stone slabs on 40 % of Paris pavements by quarter; bumped slabs for the blind at every crossing; utility spray marks. Optional later: a bake that keeps the paving of squares (now a list of 487, `tools/setts-data.py`). Rain (23 December, `shaders/wet.gdshaderinc`): a soft film, a picture only in puddles, streaks under lamps and headlights; how much water stands is WET_LOW (higher: fewer puddles), how much the film shines WET_FILM. Squares of setts shake the bike like cobbled streets. San Francisco pavements a quarter darker than before.
- [ ] Powell St (37.791566,-122.409110): cable-car track missing and a parked car sunk to its roof: the drawn street lies above the terrain height there (next: roads or bridges helper).
- [ ] Speed A/B on the Mac (local/helper-notes-2026-12.md, speed, when.sh) once CityRide is closed: light change, 92 wall layers, rayScans 1/0 at rue Mouffetard. Not landed for lack of proof: coarser shadow levels, "casts no shadow", automatic resolution.

## Owner's ride, 23 December, 12:49 build
- [x] Haussmann facades "look great" (cream walls; moulded parts still to come)
- [ ] Modern buildings with colonnades look odd; arcades and passages with walls of no thickness, e.g. 48.872143, 2.301235 (in the old game too) (helper: arcades)
- [ ] Empty areas: car parks, container stacks, plain sheds and offices (helper: land)
- [ ] Cemeteries still flat materials (helper: landmarks)
- [ ] Arc de Triomphe plaza flickers (z-fighting); other plazas at ground height likely too: overlap 1665 m2 -> 0 by count (geo/apart.hpp); its mirror-like granite now setts, to be seen in a picture before the tick
- [ ] Tears in many pedestrians' clothes (helper: clothes)
- [ ] Bike and camera go into buildings (helper: walls)
- [ ] Fountains and monuments with extremely simple models, though the fountain water is good (helper: fountains) — PARTLY 23 Dec: Rond-Point, 17 wall fountains and the plain-basin rule done, 8 places seen; 52 fountains outside Versailles and the monuments listed in local/helper-notes-2026-12.md, fountains still simple
- [x] Quay walls flat shaded: they were drawn as mirrors; stone courses, stains, rings and waterline seen in bridges.jpg. Open: the ground sticks through the wall at Port de Bercy
- [x] Cars floating by the Quai de Bercy (48.831237, 2.385357): parked cars off the road 345 of 26,422 before, 0 of 26,154 now in Paris; 0 of 6,003 in San Francisco (tests/level_check.cpp, every 4th tile)
- [ ] Street name plate drawn over a shop name (Galerie Nichido, rue du Faubourg Saint-Honoré): one list of taken wall places for all signs (helper: shops)
- [ ] Roads, still open: skid marks and drain grates not readable; Lombard's bricks end jagged at a junction; Powell St; cost on the Mac (WET_ON 1/0, local/helper-notes-2026-12.md, roads).
- [ ] Walls, still open (local/helper-notes-2026-12.md, walls): stuck 6 s at a retaining wall in 10 of 350 rides; landmarks whose drawn walls differ from the map outline; park railings ridden through; near plane 0.3 m in first person; SF hills check fails (as before).
- [ ] Choices worth a look (greens and furniture): 5 of 100 balconies have flower boxes; weeds twice life size so that they read from the saddle; glass wings at 45 of 100 longer terraces; wire cabinets about one per 95 m of kerb at 4 of 10 places, sometimes before a door; pots beside San Francisco's steps are ours, not in the data; the pavement's mesh is cut twice as fine (conform PAVED 0.05: its cost is not measured).
- [x] 37.808504, -122.412562 (San Francisco, near Fisherman's Wharf): glass shimmers: the public toilet, overlap 305 m2 -> 0 by count (geo/apart.hpp), no picture
- [ ] Fisherman's Wharf: signs doubled, landmark model and shop-sign code both draw them (helper: shops) -- rule in, counted (notes/wharf.md); not doubled in 5 Wharf views, owner's spot not known
- [ ] Billboards and posters "quite primitive": 45 artworks without words added to tonight's FLUX round (tools/flux-wishes.txt po_ bw_ bb_ wp_; results ml1:/scratch/bh/flux/out). Then: headlines in our free fonts with invented names, layouts as real posters, atlas via tools/affiches/render.ts, paper sheen, backlit at night, torn and layered on hoardings (helper after the round)
- Landmark walls use the same named scans as houses (LIME, PLASTER, STUCCO, CONC, BRICK, ZINC, BRONZE ...), tinted by the builder's colour, with three steps of wear per building (`finishWear` in geo/landmarks/finish.hpp). Flat dark boards became panelled doors; a front with windows but no door gets one at its middle, its paint one of six colours by place. Near-black flat arches are drawn as 4 m deep stone passages. Cemetery stones choose their stuff from their colour.
- [ ] Fisherman's Wharf (and other landmark models): old primitive shop interiors, replace by the traced rooms (helper: shops) -- Wharf shops done and seen (build/live/wharf3.jpg); Pier 39 and others still to do
- NEXT HELPER (shops, from local/helper-notes-2026-12.md, shops): doubled signs at the Wharf (lead: signs_port.cpp:87 passes an empty list where the old game passed landmarks marked `sign: false`), old rooms in landmark models, streaks behind glass, plates above 3.6 m against windows, posters/ivy/lamps in the taken-places rule; look at job shops-p3.
- [x] Ground under the wheels sets the rolling resistance: 150 W gives 29 km/h on tarmac, 24 setts, 23 earth, 21 gravel, 16 lawn, 6 sand (tested, not yet ridden; free_rider.hpp ROLL_*)
- [x] V from first person started inside the rider's head: starts 3.5 m behind now (not yet seen)
- [ ] Ocean Beach 37.763946,-122.511047: step in the ground, water in the middle of the beach

- Design choice (23 Dec): where the height data steps down sharply and no wall is mapped, the drawn ground gets an invented retaining wall along the step; height data and ride heights stay as they are. May change if better wall data is found.
- FINDS (small riddles at real places, as in bikenyc; LOOK-NOTES.md row 39): NOT NOW. The owner, 23 December: "note it as a possibility for later. I'm not sure it fits in with our exercise theme." If ever: about 20 a city, solved hands-off too, never stopping the rider. Do not start without asking.
- Kerb pieces and the rider (owner, 23 Dec): POSTPONED. Small things (bollards, bins, parked bicycles) stay passable: the player rides hard with their hands full. Do not add collision for them.
- iPhone frame rate (owner, 23 Dec): steady 30, "definitely not 60"; 25 would pace unevenly on a 60 Hz screen, so the picture gets cheaper instead.
- Owner, 23 Dec: the Mac compiles only the Mac and iPhone builds; every Linux build on the builder (tools/cc.py waits for a place there).
- Owner, 24 Dec: seal key saved by them. Raw statue shapes (ml1 /scratch/bh/raw, 16 GB) need no backup: can be made again from the source pictures (public URLs). May be cleared if ml1 runs out of room (ask first).
- Owner, 24 Dec: Tripo models were made by hand by the owner from images mostly copied and pasted: no recorded source, stop looking. FLUX source pictures: store them in assetmgr.
- Delivery stars (owner, 24 Dec: "unrealistically short... at least triple the target time", "with higher traffic and pedestrians it's even slower"): target x3 (geo/game/rating.hpp DELIVERY_TIME), bumps cost one star at most (DELIVERY_BUMP_STARS).
- iPhone 15, LOW at 30, 15 min hands-off, portrait, plugged in (24 Dec): 30.0 fps every minute, heat "cool" throughout, 1.4 % of pictures uneven, memory 1.6 -> 1.8 GB (peak 2.0, 1.06 left): growth to be explained.
- Paris open tree beds: about 30 % of street stretches now have a low arched fence (BED_SHARE_PARIS in geo/front_fences.hpp, 0 = none). My choice stands until the owner rides it.
- Decision (24 Dec): whoever stands still at a stop with a car in reach boards by himself after 5 s (no hands needed). Ask the owner whether he likes it.
