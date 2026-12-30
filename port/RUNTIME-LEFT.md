# What is left of the runtime (29 December 2026)
The only list of open runtime work. The bake is redone after this page is empty (owner, 29 December). Tick by deleting the line; new finds go here.
Inside a group the worst for a rider on a trainer comes first. Size S (an hour or two), M (one helper), L (several).
**[?]** = not checked: the source says it is open, nobody has looked again since. No mark: seen in the code, or in a later note or commit, on 29 December.
Left out, neither checked nor listed: small "look at it once" notes and matters of taste (car wear, chain-link wire, pots at night, single props and statues); they are in the old TODO and in notes/.
**[O]** = needs the owner. Sources: T = the old TODO.md (`git show 4080c264:port/TODO.md`), D = DREGS, OL = OWNER-LIST, CK = CHECKLIST, CM = CITY-MODULES-LEFT, SF = SURFACES, P = PARITY, LN = LOOK-NOTES, SO = SOUND, SH = engine/shaders/README. `notes/x` = build/live/notes/x.md (on the Mac, not in git).

## Ten to do first
1. DONE 29 December, headless: six rides of 30 minutes (seeds 3, 11, 27 in both cities, mobile quality), 47 km, all PASS, longest stop 5 s, no wall or car contact. San Francisco seed 27 arrived once where the others arrived nine times: not looked into. Not covered: free riding by hand, what one sees.
2. Walls, railings: mostly cured 29 December (he slides along everything that stands still, nobody falls there; Paris railings are in the bike's world). What is left: group 1.
3. Rider or camera under the road on steep San Francisco streets: mostly done (29 December). Left: streets baked with a step of 2 to 4 m in them (Donahue -8351,8753; Minnesota 1868,-3348), see "Rider off the ground" below.
4. Bike console and HUD: DONE on 29 Dec (the lines in group 2). Open: a look on the real iPhone at 1 m.
5. Raised roads: the pavement's concrete over the wheels is NOT seen (30 December: painted before the deck's road, no depth; pictures of three places). Open: where two decks fork or merge, the higher one's road lies over the wheels on the lower: group 1. And the wedges where two ways meet.
6. Paris banks painted as stone wall with torn tops: mostly cured 30 December (notes/banks-30dec.md): unmapped walls get a straight wall with a coping, paving ends at its foot; the "Tuileries bank" was the Orangerie sunk in a pit of the baked ground. Left: ground close to mapped quay walls, slopes wider than 1.5 m; other landmarks standing in pits not searched.
7. Delivery times and sight cards: hands-off rides should earn 4 to 5 stars, and 21 of 96 cards name a sight that never shows.
8. Four known fails (tests/known-fails.txt), two of them real: cloth on the riders and a kerb step in Paris.
9. Frame time again on a quiet Mac, full quality, both cities: one ride gave p95 40 -> 53 ms and nobody has settled it.
10. A phone build of today's tree on the owner's iPhone: city modules and precompiled shaders were never on a phone, and Paris died of memory there.

## 1. Faults the rider sees (35)
- Hands-off soak: passed on 29 December (above); `--ride-smoke` rides to destinations, the free rider with a random hand on the bars rode 4 hours (`person`, seeds 3 and 11, both cities): no wall entered, still at most 11 s, 7 falls (cause not looked at). tools/soak.sh still starts Godot: make it run the engine | S | T
- Walls: `free_rider_test walls CITY 100 1`: still climbed from below or crossed in 7 of 336 rides (SF) and 10 of 364 (Paris; some of these only ride round by the street, which the test counts too); the ground answers with a second surface up to .6 m above again and again (seen at Noe Street -1811,-3925: 1.1 m up over flat terrain; which surface: not found). Held within 1 m over 2 s: 23 and 29 cases, longest 4.7 s. `rails paris-centre 300 1`: through 5 of 300, held 5, longest 3.0 s. TRACE=x,z prints a spot. Not seen in the game | S | 29 Dec
- [~] Rider off the ground or camera under it, downhill (tests/steep_ride.cpp, 715 steep streets): wheels over 5 cm under ground that hides them 31.5 -> 2.0 % of samples, over 15 cm 1.26 -> .36 %, camera under it 198 -> 39 of 3.5 M looks. Left: baked steps of 2-4 m at Donahue, Minnesota, and Napa -6931,7428, Hillcrest 4241,1745, Yerba Buena 3879,2022, 21st -2489,-4181, Eagle -2814,-3852 not looked into; rider 3 m over the ground at Raccoon -3058,-3975 and Beale -5893,-30; other cyclists, walkers and cars still stand 11 cm in the flat carriageways (use CityFreeWorld::drawnOver or flatways::on where they are drawn) | M | T
- Raised roads: wedges where two ways meet (Paris 304, SF 69; part cured 28 Dec, not counted again). Road drawn over 3 cm above ride height and able to hide a wheel (tests/raised_census.cpp, 30 Dec): Paris 10,776 of 213,909 samples, SF 7,230 of 190,836. The way's own road at its lift is cured (lid roads 5 cm and deck roads 2.5 cm over the edge's height, now 0.5 cm: Paris 6,676 to 428, SF 1,540 to 128; over 3 cm now Paris 3,455, SF 4,931). What is left is another deck's road, mostly a way it meets at a node: at a fork each carriageway keeps its full width and its own height, so the higher lies over the lower (geo/city_bridges.hpp, carriage). Not seen in a picture yet. Worst: SF 37.768,-122.396; 37.756,-122.392; 37.770,-122.416; Paris 48.820,2.326; 48.864,2.302. Idea: over the shared part take one height for both, in the drawing and in the ride | M | T, notes/raised, notes/bridges
- Paris: steep bare ground painted as stone with torn top, 111 places; Tuileries x -657,z 362; 48.86375,2.29467 (geo/city_roads.hpp CLIFF_GRADE_*; tests/wall_check.cpp) | L | T
- [?] Camera in walls: Geary underpass 37.78501,-122.43147; Palace of Fine Arts 37.80201,-122.44816 (the camera's rule was made new on 24 Dec) | S | D, OL F5
- [?] A car met from behind downhill at 9-12 m/s (Lombard, Kearny): brakes earlier since 24 Dec, not counted again | S | T
- [?] Transit: 3 cars (SF) and 7 people (Paris) an hour run through; a tram pushing past a parked car for good was never tried | M | T, notes/trams
- [?] Free ride: 504 s in one downtown area at SF start 946,61; seawall steered against for minutes; 36 s stop on Broadway (geo/ride/wander.hpp) | S | T
- [?] Shimmer at Isle House 37.819444,-122.372336 | M | OL C5, notes/gg
- [?] Golden Gate: people outside the rail at the south end (z 2000-2100), no walkers z 2205-2600, dark line in the air at the south tower | S | T, notes/gg
- [?] Lombard: brick edge jagged at the junction; Powell St: skid marks and grates not readable | M | CK
- [?] Ground: jagged squares and lawn edges; kerb or edging strip round lawns | M | T, notes/ragged
- 37.8020,-122.4046: raw wall end (the wall stands at x 648, grass is still in front) | S | D, notes/steep-ground
- Cliff House: green, brown and yellow blotches with hard borders in the strip of grass beside the paving: seen close, the ground is whole there; probably the grass picture, whose dry and green patches change within 2 m (judged from one picture, not traced); door hangs over the ground, windows plain black slits [?] | M | D, notes/steep-ground
- [?] Downtown glass: 37.790816,-122.404891 (facing 281); red box at 430 Bush; torn lobby glass at Les Miroirs | S | D, T
- Night: Vendome dark; Union Square and Tertre ground very dim; park paths nearly black between lamps [?]; pale walls beside the bike too bright [?] | M | T, notes/lights, notes/night
- [?] Dusk: red brick wall glows at 48.8530,2.3520; SF rain at night orange | S | T
- Streets lean: service 37.80207,-122.41899 (1.2 m edge to edge measured): two drives 4 m apart and Lombard Street beside them, drawn 4 to 5 m wide, at levels .9 to 2.3 m apart. Tried: no blending between streets side by side (the fold becomes a kerb): not fewer such places in the count, taken out again. Wants the true widths (group 8) or a wall between | S | D
- [?] Hills: Twin Peaks torn edges | M | D, T
- [?] Signs: doubled at Fisherman's Wharf by model and sign code (not found in five views); street plate over a shop name, Galerie Nichido, rue du Faubourg Saint-Honore | S | CK
- [?] Cone 48.881931,2.341205 and a bicycle near Mouffetard too near a lane (kerb_test still fails in Paris) | S | D
- [O] Steel bollard 48.862568,2.310942 and 79 posts stand on the ridden line: remove or move | S | T
- Marin: distant hills flat green; water boxes with few trees [?]; a floating bush [?] | M | T, notes/marin
- [?] Footbridges: low ones never seen in the game; floating one near 37.770368,-122.470508 | S | T
- [?] Bars and slabs in the air at 48.8385,2.3785: the camera most likely stood inside the Accor Arena (geo/landmarks/paris_lmf4_p.hpp) and saw its roof frame through walls hidden from within; from outside nothing floats in the one view taken | S | T
- world-snap: `sims:river_traffic` of the San Francisco ride comes out in two ways with one and the same program (two runs side by side); not traced | S | T
- [?] Roof of Bercy 2 not visible from outside | S | T, CK
- Arcades: thin beams in the air inside the passage at 48.872143,2.301235, seen again from the south-east: which layer draws them is not found (the blank walls behind covered walks are cured: geo/walk_fronts.hpp) | S | T
- [?] Downtown houses after the sunk-window rule: Saks: blank ground floor? | S | T
- [?] Home windows: nets grey by day, half-drawn drapes leave the pane dark, Sunset garage doors black with dots | S | T, notes/homes
- [?] Water: Salesforce Park ponds from the deck; tea garden lawn triangle; torn sheets left of Strawberry Hill falls; Jardin des Plantes ground .3-.7 m over its pond | M | D
- [?] Tuileries: spear railing inside a hedge; Luxembourg: grass through paths | S | D
- [?] San Francisco: hand-built hedges and trees on paths never counted (Paris done) | S | D
- [?] Clothes: elbows of the first-person sleeve swollen, runners' arms splayed; only 4 outfits for the player | S | OL F10, CK, T
- [?] San Francisco kiosks: green nearly black by day, NEWS hard to read; four Paris kiosks against shelters | S | T, D
- [?] Alley near 37.7896,-122.4079 almost black at noon | S | OL F10
- Black jagged teeth under a deck, Paris x -4757 z -2864: spot_view finds decks:-24,-15 in front and lidroad:asphalt:-24,-15 (painted carriage, drawn nearer) 1 m above; likely showing through (not seen on a game picture) | S | 30 Dec

## 2. Missing against the TypeScript game, or asked for (25)
- DONE: the bike console follows "Speed units" (options::units, RidePort::set_units, CrowdFleet::units), at once, also during a ride | S | D
- DONE: HUD for the distracted rider: speed, what is left and the next turn at least 6 mm high (engine/app/ui/legible.hpp, glance.cpp), a turn told 22 s ahead (geo/ride/next_turn.hpp), everything goes by itself (ui/turns.hpp), taps 60 pt, "Room for a video"; tests/hud_test.cpp. Not measured on a real phone | M | T
- [?] Delivery times: 40 hands-off deliveries a city, set DELIVERY_TIME (geo/game/rating.hpp) for 4 to 5 stars, also downtown | M | T
- [?] Tours: 21 of 96 sight cards and 10 of 152 stop cards whose sight never comes into view; Gare du Nord tour not ridden | M | T, OL F4
- [O] Sight card over delivery card when both show: which holds back? | S | D
- [O] Turn ribbons read as paint faults: soft arrows instead? | S | D
- Buses, Muni Metro, Paris metro and trams cannot be boarded (geo/game/transit.hpp: cable, streetcar, gondola, wheel only) | L | T
- [?] Aboard: cable car seat jumps 1.8 m; car swings round at the line's end; wheel, balloon, funicular and Paris tram never ridden to the end with pictures | M | T, notes/trams
- [?] Transit faster door to door than 150 W on the bike | M | OL F12
- Sound: no Doppler, muffling behind buildings, echo in tunnels, bell, boats; the night flag is never set (geo/sound_scene.hpp) | M | SO
- [?][O] Sound: heard by the owner; freewheel, trams, foghorn, sea lions never listened to; seven questions in SOUND.md part 7 | S | SO
- [?] Rain in first person: umbrellas, drips, awnings, car spray, wipers never judged; slab across the tunnel near 48.8622,2.3290 | S | T, D
- [?] People: buskers, court players, cable-car passengers, beach crowd, prams: written, not all confirmed in a picture | S | T, P
- [?] Shops: 415 of 4,811 downtown rooms repeat within 20 m; Pier 39 still has the old rooms; Paris shop doors at night not seen | M | T, CK
- [?] Street walls bare in places; from the fifteen of LOOK-NOTES still: spray marks on the road, covers in groups, ice box, sale cards, standing poses, roof gear | L | LN
- [?] Houses: facades plainer than the test street; Marin and Sausalito too uniform; generic rooflines; empty car parks and sheds | L | CK, OL C2, H9
- [?] Ads: Paris has too few upright ones (one advert three times in 500 m); backs of shelter panels blank; more flyers for SF | S | T
- [?][O] Statues: 25 famous Paris ones without a model (Louis XIV, Saint-Michel first), garden Buddha, Briand: need ml1 and the owner's picks | L | T, OL D6
- [?] Landmarks: Moscone North and West, Fisherman's Wharf second pass, cemeteries flat, 52 simple fountains | L | T, OL D8, CK
- Paris yellow wall letter box (only the standing POSTE_BOX exists); Ripley's sign 37.80817,-122.41553, the one placed landmark without a builder | S | D, LANDMARKS-LEFT
- [?] Golden Gate at night: Bay Bridge lamps, fog bank over the Gate, several cloud layouts | M | T, notes/clouds
- [?] Looks: Fleet Week ships, gondola banner, beach fires, better pedestrian underpasses | M | T, OL H8
- [?] Rocks: Lands End and Buena Vista cubes, riprap off (RIPRAP false), falls angular from 25 m | M | T, OL G9
- [?] Keys Z, N, Backspace, ?: built, never pressed in a test | S | D
- [O] Captions from people, small riddles ("finds"), food carts, a prettier map: wanted? | L | LN, OL H10

## 3. Surfaces: plazas, holes, decks, tunnels (10)
- Splashes in tunnels, asked for by the owner on 24 December, are off since 30 December (`tunnels.SEEP` = 1 brings them back): the puddles mirror the lamps so brightly that they look like torn white patches. Constants in tunnel-port.gdshaderinc change nothing in the picture; look at the film and pool of road-material.gdshaderinc:811 or at the precompiled variants | S | T
- Streets that cross a square stand up to .9 m over it (Civic Center, Ghirardelli, Concorde): lower them in geo/grade.hpp first | M | SF
- Large squares by hand as polygons with a level (Concorde); count only areas that have a plane | M | SF
- Plazas switch (geo/surfaces/plaza.hpp PLAZAS) is off: turn on only after the three above | S | SF
- Decks: caps, roofs over streets and wall feet ask `over` (step 4). Done: model walks, free rider, people, parked scooters, buskers, beacons (stand_on_deck_test) | M | SF
- Ride edge and deck ribbon part by over 5 cm at 1,335 places in Paris, 136 in San Francisco (list: `decks_ask_test compare`), worst 6 m at Avenue Ibsen (5978,744) | S | SF, bake
- Tunnels: vault under its lid and mouths done (tunnel_fit_test); floors dry, lit and clean (`tunnels.SEEP` = 1 brings puddles and splashes back; owner asked for splashes on 24 Dec), no slats; nothing the tiles draw stands in a tube any more (bank walls, flat-laid roads, street things; tunnel_room_test), nor a landmark: a painted mouth (roadPortal) across a tube is cut open (`borecut::model`; four in Paris: both ends of the Tuileries, both of boulevard Patrick Devedjian), its side walls and roof beside the tube are still there: look whether they clash with the real mouth; left: grass and a log in Baker-Barry's east mouth (placed plants, no tile mesh), cars at the Tuileries follow the street above, the ride line of Broadway runs in the pier between its bores, start the builder from ribbons, `cutsGround`; MacArthur and Geary (SF) need their hill and floor from the bake | M | SF
- Walls at unmapped ground steps are off (geo/step_walls.hpp ON): 13 ride edges cross, gaps open (Bercy) | M | T, D
- [?] Toothed holes on steep Paris ground (105,000 m2 of ragged edge), 11 holes at SF tunnel mouths, 225 pits under covered roads: place by place | L | T, notes/ragged
- [?] Decks in Paris ending in one another, rider on the higher: Avenue du Maine (-744,-2300), Robert de Flers (-3445,-1142), Longues Raies (-7405,3555) | S | T

## 4. Speed and memory (11)
- [?] Full quality on a quiet Mac, both cities: p95 40 -> 53 ms in one ride, never repeated; result of the 18 rides on the rented machine | S | T, notes/smooth
- [?] Hitches: big textures while riding 32-47 ms, loading frames up to 375 ms, tile build 50 ms worst | M | T
- [?] Phone LOW: +.9 ms day, +.6 ms night since 7e34071f; Sausalito +1.3 ms; homes +.6 ms | M | T
- [?] Paris memory for phones: facade vertices smaller, ride graph by region | L | T, notes/phone-memory
- Golden Gate draws 186,000 triangles at every distance: give it LM_LEVELS (geo/lm_level.hpp) | M | D
- [?] Far people and cars stepped every 2nd to 4th frame: jerks? Paris traffic steps every frame | S | notes/downtown-cpu
- [?] Draws: Buttes-Chaumont 1,001 (3.1 M triangles), garden kit 93-175, SF roof gear without levels | M | T
- [?] Never measured: pots, carried things, riprap, clouds, edging, rain, new walls; LOW and MIDDLE not looked at after the lamp cut | S | T
- [?] Louvre, Conservatory, Cliff House lose 6 to 17 % of their size from afar | S | T, notes/lmgone
- Shaders: LAYER_PULL has two values (ground_port.h, tune/city.conf), agree on one; LITTER_SITE as a uniform; long shadow texts of signs and furniture | S | SH
- Cheaper sun march: SF 4-6 % faster, Paris slower; only with a rule by city | S | T, notes/smooth

## 5. Platforms (13)
- [O] iPhone: build of today, sign, ride both cities (last one compiled 24 Dec, never on the phone; needs the device); .libs untried there | M | T, SH, CM
- Mac: real window with menu bar, C and V keys, gamepad (only a simulated one so far; a real pad is [O]) | S | T, CM
- [?] Web: next version from today's tree is built, starts in both cities, not published [O]; first look at 48.860621,2.291199, vans, statues, truck sides | M | T, CM
- [?] Web: late full shaders hold 1.3 to 2.8 s once each; first visit 13.5 s, aim 10 | M | T, notes/web
- [O] Browser on phones: Paris about 1,870 MB, aim 1,500; heat; a yellow patch on a street there | L | T
- [?] Web in Safari loses its context at 35 s; Firefox hardly tried | M | T
- [?] Web: some Paris trees white; mirrors and lobbies cut on every preset; KERB 2 and TRAIL 3 texts missing | M | SH, T, D
- [?] Web: memory grew from 1,526 to 1,782 MB over restarts | S | T
- Web pack: 1,681 MB, 617 of it shaders and packed pictures; two pictures a city encoded at the start (people's eyes: no `.lo.` file and no rule in tex-pack.py; truck sides come with the bake's textures); no-ASTC browsers load both | M | T
- `tools/phone-pack.py` has its own list instead of files.py; are the sound banks in the phone and data packs, does a podcast keep playing [?] | S | T, SO
- `packs::INDEX_URL` is https://dash.dfeldman.org/packs/index.json; nothing lies there yet: needs the owner's yes to upload [O] | S | T
- Builds: `assets/cars/sides-*.webp` and other pictures are not in git, a fresh checkout lacks them; a try build made while headers change crashes, build from a frozen commit | S | T
- [?] Linux: trees and leaves white where the card has no ASTC | S | P

## 6. City and language leftovers (7)
- Left driving: doors of the city bus model, arrows on sign faces; cars' right-hand seat and mirrored signals not yet looked at in a picture, shader variants of cars and vans to collect (CITY-MODULES.md, Driving side) | S | CM
- Left driving: San Francisco turned round has 13 % (+- 6) more contacts than on the right, cause not found; without turned_map Market Street stays bad, as it must | S | T
- App menus English only; one magazine page for each kind of kiosk, whatever the language; `ja` and `zh` have no words for taxis, bins, vans [?] | S | CM
- [?] No field yet: pots, house bins, covers, path lamps, kiosk slide, metro panel | S | CM
- [?] geo/far_clusters.hpp holds five towns; the gate misses bare positions in metres; locals called `paris` that hold a trait | S | CM
- [?] Untried: Japanese beyond made-up shop names, upright signs in a picture | M | CM
- web-site/splash.js holds its city numbers by name | S | T

## 7. Tests and tools (9)
- Tree outlines for the night lights (veg_port.h outlines(), night_lights_port.h `known`) are kept by the mesh's address: after a change of city a new mesh at an old address adds to the old outline. No crash, a slightly wrong shape; keep them with the mesh | S | T
- Grid keys shift a negative number to the left ((int64_t)a << 32), undefined in C++17 though every compiler does what is meant: a dozen in port/geo (quay_fill, low_walls, upper_ground, holes, square_smooth, shore_land, paving, bank_mend, bank_edge); as step_walls.hpp does it, in one sweep when no branch is open | S | T
- cloth_test: 221 of 258 poses over the limit (mean 19.4 cm2 for 6, worst 167.5 for 60), mostly inner layers | M | T
- San Francisco foot bridges: 3 missing, 23 too steep, one end 1.5 m off | M | T
- Kerb step on a Paris ride line at 1334.9,-2381.6 (rue des Martyrs) | S | T
- [?] Doubted goldens, frozen as today: maillot-mini road walks -2,-2 and -1,-2; SF stairs tile -32,0 (nv 1444, was 1464) and -16,0 (1.11); cite-mini lidroad meshes; garden_roses tile 1,1 (8802, was 8634); sf-mini pointsIn (32, was 31); courtsUp nets (1.41) | M | D
- [?] landmarks_test takes up to 12 GB: cause not found (a leak in a builder, or only the test?) | S | T
- [?] Bois floor green after the wooden ramp and beach path rules? | S | D
- Full `pack-sweep.sh` against the declared files (an hour); first seconds in the browser without greens-c.png | S | T
- [?] fpv_test measures the old scanned arms: rewrite or drop | S | T
- [O] ml1 /scratch full: move old goldens to the builder | S | T

## 8. Only a new bake heals (8): wait
- bake: tunnel lids lower than the way needs (Tuileries: the quay road 2.3 to 3.6 m over the floor, now cut open from below; short Paris underpasses 16 to 36 m), and the two bores of avenue du Maine stand in each other (ways too close) | M | T
- bake: roads without a `bore` flag lie open (Presidio Parkway, La Defense, Etoile, Normandie); three forked Peripherique bores near x 4296, z -3708 | L | T
- bake: Presidio 37.80357,-122.47080, grass and rock across the roadway: Presidio Parkway (ways 79050, 79051) is filed as a street on the ground at -34.5 m, and the ramp under it (79321, 79322, cut) passes at -43.8 to -44.8; they share a corner though they are 9 m apart, the ramp 79319 climbs 5.1 m within 5.4 m and 79069 falls 2.5 m within 2 m. The Parkway needs its bridge there. Joints of streets more than .6 m apart in height: 43 in San Francisco, 301 in Paris (mostly at tunnel and bridge ends) | M | T
- bake: widths of service drives: 5 m by default, though two lie 4 m apart (37.80207,-122.41899) | S | D
- bake: sidewalks inside the carriageway, Mission Bay Blvd North 37.771304,-122.387314 | M | T
- bake: stairs in the ride graph (geo/ride/stairs.hpp closes them at run time) | M | T
- bake: Cour du Midi (4170,-3222) ground above the ride graph; Locust and South street heights if they prove to be the bake's | M | T
- bake: 12 % of Paris metres ridden against one-way: contraflow lanes not in the data? [?] | M | T
- bake: the city checks in tools/bake.ts, BAKE-CHOICES.md | L | CM
- bake: steps in baked street heights (rise 0.6 m and over at more than 40 %: 140 pieces in San Francisco, 177 in Paris; worst SF 37.85134,-122.49009 (4.7 m), 37.78436,-122.43281, 37.85719,-122.48909, 37.75466,-122.39869, 37.79860,-122.40559; Paris 48.88734,2.25331 (8.5 m), 48.84099,2.39362, 48.87991,2.28125, 48.81193,2.38547, 48.81336,2.24898); relaying them at run time was measured and dropped (leaning streets +6, no gain for the bike) | M | T
- bake: Boulevard Patrick Devedjian, mouth at -6029,2998: the streets into it (274580-274583, layer -1) lie about 3 m over their trench, cars float there and the ground is torn; the trench rule of bakery/lib/bake/tunnels.ts leaves out layers under 0. Told to the bake session with the Tuileries (30 December). Measure: tests/edges_at.cpp, GP_FLOAT=1 | M | T
- bake: Tunnel des Tuileries: its road lies only 1.9 to 2.9 m under the street above (it wants about 5.3), so the vault stands up to 2.4 m out of that street and its cars show inside. bakery/lib/bake/tunnels.ts leaves out the dip where a street runs over the bore (`streetsOver`) or the ground is laid later (`laidLater`). Measure: tests/tunnel_lid.cpp CITY uileries | M | T
- bake: Paris way 197465 (-2262,416): the ride edge ends 44 cm off its deck; way 190189 (-4548,804) 14 cm | S | T
- bake: edges that share a node and differ in height there by over 5 cm: San Francisco 183 nodes (6 on a bridge), Paris 1,305 (125; 1,277 before the bake of 30 December); ceilings in tests/decks_ask_test.cpp. Ten worst, x,z metres and the two ways. SF: 6.07 m -8325,8777 1005320/1005358; 4.66 -8400,8743 93069/1005318; 3.53 -8433,8758 1005320/93073; 3.27 -2968,-1171 1020926/54198; 2.58 -6826,7407 1002704/90762; 2.44 -10067,9555 1005389/92794; 2.14 1729,-3195 1004560/28797; 1.76 -1836,-942 1011298/1001724; 1.53 -4958,902 79545/1007385; 1.50 -22,-279 1010293/1008497. Paris: 22.79 m -6769,2945 1033140/1033323; 21.86 -6728,2928 274813/275856; 13.21 -6804,3261 1033092/1033116; 12.77 -7051,3861 1027729/314761; 11.75 -5925,3353 317483/1027462; 11.16 -6607,3073 273752/1033357; 10.21 -6724,2942 274873/1033253; 9.92 -6587,3084 274280/274279; 9.51 -7012,3835 1027729/314761; 8.50 -3450,-3342 74772/75133 | M | T

## 9. Ready for Tokyo (owner, 29 December: fix or record bugs that will hit Tokyo, add NO new features yet)
Bugs and unproven things in what exists; first the ones that are likely to show in Tokyo:
- Signs in Japanese do not scale: names in other scripts are drawn beforehand by tools/sign-scripts.py, 388 lines on ONE picture shared by both cities (assets/signs/scripts.*), each tied to one shop's place, with the quarters written in the tool's code. A shop that is not in it shows no board (AcidCity1: 20 Chinese shops blank). Tokyo has tens of thousands. Wanted before Tokyo is baked: per city, made by a step of the bake from the map's own names, characters drawn once and shared (a picture of characters, not of names), only what the tiles in memory need | L | T, CM
- Driving on the left: DONE 30 December (one-ways and roundabouts follow the map, signals, van door, driver's seat); open: San Francisco mirrored has 13 to 16 % more contacts between cars, cause unknown; buses with doors on the left and arrows on sign faces are features | S | T
- Street and deck disagree in height: 1,335 of 19,004 places in Paris, 136 of 8,235 in San Francisco, up to 6 m (`decks_ask_test compare CITY`); expressways over streets will have many. The heights are the bake's; the game follows the street | M | D
- Boats: hand-placed boats (`hand-boats.json`) work in every city since 30 December, of any kind. Left for a city with a bay AND rivers: `nature.boats` is one word, so one set of mapped boats (geo/boats.hpp BoatLibrary) and one moving fleet a city (boats_port.cpp), no barges in a bay; needs the word per water (sea or river ring) and a list in `nature.boats`; `ferryIslands` cannot be set by a city | M | T
- Water edges (AcidCity1, metres x,z): walks on a pier drawn as green cycle paths (-600,330), breakwaters with grass on top (-750,430), bands like contour lines on shallow water (-680,385, not looked at again on its latest bake): the Pier 39 walks there are the real `footway`s of San Francisco under their own numbers (port-traced tools/acid/shore.json), so the same is to be expected at the real Pier 39: not looked at, cause of the green not found | S | T
- Presidio National Cemetery (way 158606174) has no graves: no entry in public/landmarks/san-francisco-cemeteries.json (style "military-tablet"); the file is an input of the bake, so together with the next bake | S | D
- bake: steps of metres where a bridge meets its streets: bridges.ts lifts ends and joining streets, listed-walkways lowers the deck alone (AcidCity1 1011,113: 5.4 m, the kept test case; its data are not in public/cities, so not counted). The node counts are in group 8 | S | T
- AcidCity1's Tokyo corner, 30 December (CHECKLIST.md there, "Round 7"): 350 rides and 20 free ones without a fall or crash; three levels and driving on the left (99 % keep left) hold. The bake's: short bridges lift their end streets to 18 %, canals 3 m too high, short bicycle underpasses lost, roundabouts without `oneway` run both ways (told to the bake session). Not looked at: deliveries and turn plate on nameless streets, mast arms, van doors, the rider in a roundabout
- AcidCity2 (30 December; port/data/cities/acidcity2/CHECKLIST.md, pictures: tools/acid/cases.py), faults by case, x,z there, causes not looked for unless said:
  - 16 roofs on posts are in the tiles and not drawn: bus station (-5,221), petrol station (38,221), as in acidcity1. 9: the roof over the shopping street (15,180) is not drawn either; the bake leaves out roofs with layer=1 (`canopy`) | S | T
  - 9 the arcade has no piers or arches (-37,149), though the data has what arcades.hpp asks for | S | T
  - 10 a shop on a slope: no shop front, its floor 0.7 to 1.6 m under the pavement (-190,53) | S | T
  - 1, 13 pale shards of paving on lower ground (-140,178), (-115,-108) | S | T
  - 4 (bake) houses at the edge of a pit stand on its floor, 8.9 m under the street: the lowest ground under them is taken (-85,228), (-85,262) | S | T
  - 7 (bake, bridges.ts) a street climbs 5.5 m before a deck that begins at 0 (215,-140) | S | T
- Cars at the wrong height near tunnels (one cause? the street over the tube and the ground pulled down at its mouth): a car 2 m in the air before the tunnel of boulevard Patrick Devedjian (Paris x,z -6035,2993), cars hanging through the vault of the Tuileries tunnel (from -215,86.2 inwards) | M | T
- The mouth at Paris x,z -6024,2999: rock and torn ground before a narrow opening; at -5969,3175 humps of ground beside the road | S | T
- A car floats 1.1 m over the road at (998,-173) in acidcity1; a hole whose floor lies at sea level looks like water (1145,-550), cause guessed | S | T
- The roof over a bus station is in the tiles and not drawn: acidcity1 (886,928), cause not looked for (roofs on posts, carports and station canopies are common in Tokyo) | S | T
- Alleys without a pavement still get a paved strip (acidcity1) | S | T
- Forked tubes and tunnels without a hill above them are not drawn (Peripherique, MacArthur, Geary) | M | D
- Banks of rivers and canals painted as torn stone (group "Ten", 6); Tokyo's rivers run between concrete walls | M | T
- Narrow streets: two-way under 4.2 m get no moving and no parked car (right for safety, but whole quarters would be empty; in Paris 9,393 of 10,740 small two-way streets today). Work vans: width not looked at | S | T
- bake: `level` ignored: underground stairs, footways and shops come out at street level (Forum des Halles: 121 ways, 87 shops); shops on upper floors compete for ground fronts; untagged streets get 1.8 m pavements that Japan does not have. Told to the bake session | M | D
- Holes: no test lists walkers, birds and park people (they, entertainers, parked scooters and zoo animals ask; the last three untried in a game) | S | T
- Japanese and Chinese: taxis, vans, bins carry Latin capitals (languages/ja, zh: thing-words, vehicle-words). Kana cannot be drawn there: the model letters are strokes for A-Z without J Q W Z and no digits (furniture_fine4.hpp), the HUD font is OpenSans (no kana: shouts, banners), street plaques and window words have no ja files. Only shop signs write Japanese (assets/signs/scripts.png) | M | CM
- A much bigger map: memory of the ride graph and lists by region (group 4, "Paris memory for phones"); Paris already dies on a phone | L | T
Features that are missing, NOT to be built now: platforms and canopies of elevated stations, trains of the city's own (metro uses San Francisco's), more than one kind of metro entrance and bus stop a city, pads at more than the first heliport, areas of platforms and bus stations, shops above the ground floor, upright shop signs, covered shopping streets, plazas on several levels, open-air stations in a trench, a deep Forum des Halles (its well is only as deep as the baked ground).
