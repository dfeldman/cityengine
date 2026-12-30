// Quality profiles: one struct of parity defaults (the desktop game, exactly as before) plus a mobile override table.
//
//   gq::cfg()          the active profile, built once. Mobile when `--quality=mobile` is on the command line, when GP_QUALITY=mobile,
//                      or when OS.get_name() is "iOS" or "Android"; `--quality=desktop` forces parity.
//   --q.<name>=<v>     per-run override of any field below (tuning without a rebuild), e.g. --q.crowdRange=80 --q.viewRing=2
//
// Parity defaults live in the Cfg member initialisers; mobile() is the only place the mobile numbers are written.
#pragma once
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <cstdlib>
#include <cstring>
#include <map>
#include "../../geo/lean.hpp"
#include <string>

namespace gq {
using namespace godot;

struct Cfg {
  bool mobile = false;
  const char* name = "desktop";
  // 1. textures (tex_compress.h): the top mip is dropped (image resized to w>>texSkip) and the block size coarsened per class; 0 = as before
  int texSkipAtlas = 0, texSkipWalls = 0, texSkipRoads = 0, texSkipFoliage = 0;
  bool texWallsAstc8 = false, texRoadsAstc8 = false;  // ASTC 8x8 (2 bit/px) instead of 4x4 for those classes
  // 2. draw distance / LOD
  int marinTrees = 5;           // forms among Marin's added trees (geo/lean.hpp)
  double townFolk = 1, townCars = 1;   // San Francisco's busy downtown (geo/town.hpp): the share of its additional people and moving cars that is there (0: as before town.hpp)
  double lazyCars = 120, lazyFolk = 135;   // m from the rider: cars farther off are driven every 2nd to 4th frame, people every 4th (0: all every frame; sim/traffic.hpp, sim/crowd.hpp lazyFrom)
  double crowdRange = 115;      // crowd_port.cpp RANGE: strangers beyond this are not drawn (they grow in over the last crowdGrow)
  double crowdGrow = 15;
  double parkedRange = 260;     // cars_port.cpp: parked cars within this of the camera are drawn (the TS draws stand-ins past FAR_M; the port draws nothing past this)
  double carFar = 130;          // cars_port.cpp FAR_M: beyond this the caller draws a box stand-in
  // the phones' thin bodies (geo/far_form.hpp: a car of 380 triangles, a person of 240), so that nobody sees a box become a car or people pop up. 0: none, all as before
  double carNear = 1, folkNear = 1;     // x the distances at which the full and the middle body end (cars_real.h REAL_LOD0/1, cast_port.cpp LOD_NEAR/FAR)
  double carThin = 0, folkThin = 0;     // m from which the thin body is drawn; whoever is behind the eye is then left out (far_view.h)
  // the low iron round street trees (fence_parts.hpp BED_): m to which it has all its bars (they sink into its lower rail over the last 1.5 m), m at which it has sunk away; the other iron fences: m to which they are full, 1: beyond that rails and broad bars instead of the shader's field
  double bedBars = 14, bedFar = 90, fenceNear = 20; int fencePlain = 0;
  double carReach = 0;                  // m to which moving cars are real ones, then the box (0: carFar x REAL_FAR); parked ones: parkedRange
  double carFarNight = 180;     // street-fleet.ts:99 FAR_M_NIGHT: after dark (NIGHT > 0.3) the stand-ins have no lamps, so carkit reaches this far (mobile: shorter)
  int carLetters = 1;           // carkit render/letters.ts: the cars' lettering (TAXI, POLICE, a baker's name) on an atlas page; 0 = none (a discard in the car fragment shader costs a tiler its early-z)
  int carLights = 1;            // street-fleet.ts:235 headlamps and tail lamps lit from NIGHT > 0.3 (0 = off)
  int viewRing = 3;             // ride_port tile load radius (render/city.ts VIEW)
  int viewKeep = 1;             // tiles stay built to viewRing + viewKeep before they are dropped (hysteresis; render/city.ts VIEW + 1)
  int midRing = 6;              // game.ts:838 the mid ring landmarks are placed and drawn out to (tier.ts mid + 1; mid is 5 on desktop and phone), dropped past midRing + 1 (game.ts:936 MID + 2)
  double lodThreshold = 2;      // Viewport.mesh_lod_threshold: pixels of simplification error tolerated
  double fogMul = 1.0;          // multiplies the scene's fog density (shorter range hides the cut)
  // 3. mesh complexity
  int wheelSides = 14;          // carkit WHEEL_SIDES
  bool crowdLod = false;        // simplified index buffers on the crowd body meshes (picked by Godot per instance size)
  int tramCap = 160;            // trams_port.cpp: car instances (streetcars, cable cars, light rail, and the main line / metro cars when tramMainLine) drawn at once
  double tramRange = 420;       // life.ts:743 the trains within this of the focus get cars (and are obstacles to the traffic); mobile shortens it
  int tramMainLine = 1;         // draw the main line's and the metro viaduct's trains too (the sim runs either way); 0 = street cars only
  double crowdVisEnd = 0;       // GeometryInstance3D.visibility_range_end for the crowd and car MultiMeshes; 0 = off
  // 4. rendering
  double scale3d = 1.0;         // Viewport.scaling_3d_scale
  // the traced light (engine/trace.hpp TraceOpts), each part on its own
  int rayShadows = 3;           // 0 none, 1..3: the rings of sun shadow (13, 52, 210 m)
  int rayShadowPx = 2048;       // each ring's picture; read once, at the start
  int rayMirrors = 1;           // glass, lacquer and water mirror the city (0: the sky only)
  double rayMirrorReach = 1e4;  // ... within this many metres of the eye
  int rayMirrorSteps = 110;     // how far a mirror's ray may look
  int rayFar = 1;               // 0: no third ring of shadow
  int rayMirrorFar = 1;         // 0: mirrors show the city only within RAY_NEAR metres, by short rays
  int rayBounce = 1;            // light bounced between the houses (0: one open sky everywhere)
  int setts = 2;                // cobbles (shaders/setts.gdshaderinc): 2 real depth and own shadows near by, 0 the stones' colour, joints and leaning light only
  int rayScans = 1;             // scanned stone, plaster, zinc and paving on the surfaces
  int rayScanPx = 1024;         // ... their pictures; read once, at the start
  int rayGlass = 2;             // glass walls (shaders/glass.gdshaderinc): 2 all of it, 1 no rooms and no depth of frames, 0 also only the sky in them
  int raySkyPx = 2048;          // the sky's picture, which mirrors and the eye read: how wide; read once, at the start
  int rayLean = 0;              // 1: the light worked out with less for each pixel, meant for a small picture without mirrors and bounce (traced.gdshaderinc tr_lean)
  int rayLamps = 1;             // lamps light what is round them at night (0: painted pools only; 1: the nearest 30; more: that many at most)
  int msaa = 4;                 // Viewport.msaa_3d sample count: 0 off, 2, 4, 8 (mobile() overrides)
  int fxaa = 1;                 // Viewport.screen_space_aa FXAA after the 3D pass (0 off; owner 2026-12-18: on with MSAA, both tiers): catches what MSAA misses (shader discards, thin wires); costs a full-screen pass
  int alphaCover = 1;           // alpha-scissor foliage / cutouts also use alpha-to-coverage (smooth leaf and fence edges; only has an effect with msaa > 0)
  int grade = 1;                // grade.ts colourGrade, the last pass (sky_port.cpp): 1 GRADE_NO_AO (tier.ao false: phones, desktop Auto), 2 GRADE (with AO), 0 off (?without=grade)
  int film = 1, vignette = 1, grain = 1;  // ui/settings.ts:80 film / vignette / grain default on: grade.ts FILM strengths (0 = that part off)
  int glow = 1;                 // Environment glow (bloom) after dark and on very bright emitters; 0 = off
  double glowIntensity = 1.6;   // Environment.glow_intensity (2026-12-18: 1.2 read as barely visible, 2.0 slightly hazy)
  double glowStrength = 1.0;    // Environment.glow_strength
  double glowThreshold = 1.0;   // Environment.glow_hdr_threshold by day (linear): above the brightest daytime albedo, so nothing glows in daylight
  double glowThresholdNight = 1.0;  // ... at full night (lerped by the look's night): lit windows (~0.8 linear) and signs bloom, the dark city does not
  double glowRamp = 0.5;        // Environment.glow_hdr_scale: the glow ramps up over threshold .. threshold + ramp (smoothstep on the brightest channel), so a small ramp = emitters just over 1.0 already bloom fully
  double glowBloom = 0.0;       // Environment.glow_bloom: adds a share of ALL light to the glow (0 = only above the threshold)
  int glowLevels = 0x3C;        // bit i = glow level i+1 on (7 levels, 1 = half-res ... 7 = 1/128); desktop levels 3-6: a wide soft halo
  // 5. extras (extras_port.cpp, farmass_port.cpp): water / rock / far massing / fountains
  int cliffs = 1;               // cliffs.ts rock in the SF cliff zones (Lands End, Sutro Baths): tris measured in the cliff zones only (see the report), nothing elsewhere
  double cliffBlockShare = 0.8; // cliffs.ts BLOCK_SHARE: the share of crag-block candidates placed (mobile halves the crags)
  int fountains = 1;            // fountains.ts manifest (Paris: Trocadero, Versailles basins ...) and water.ts features
  int quickmarks = 1;           // quickmarks.ts: civic/school/museum flags, church bell towers, hotel flags (both profiles; 0 = none)
  int metroSigns = 1;           // metrosigns.ts: the Guimard "METROPOLITAIN" panels (both profiles; 0 = none)
  int guimardSites = 1;         // guimard-sites.ts: only the 86 listed Paris entrances are Guimard's, the rest the plain boulevardEntrance (game.ts:643; GP_NOGUIMARDSITES=1 = every entrance Guimard's, as before)
  int clockHands = 1;           // clocks.ts: the street clocks' hour and minute hands, turned to the city's time zone once a second (clocks_port.cpp; GP_NOCLOCKS=1 kills them)
  int rotors = 1;               // rotors.ts: a landmark's turning parts (carousels, windmill sails, vanes) as their own spinning nodes (rotors_port.h; GP_NOROTORS=1 kills them)
  int scooters = 1;             // two-wheelers.ts: the procedural scooter / vespa / motorcycle meshes in place of the box stand-in (twowheelers_port.cpp; GP_NOSCOOTERS=1 kills them)
  bool mansardHouses = true;      // paris-houses.ts: the suburban `parishouse` houses drawn by their own layer (houses_port.cpp; off = the generic building loop draws them); GP_NOHOUSES=1 kills it
  double galleryRange = 70;     // m: how near the walks' fine parts are drawn (arcades_port.cpp; gallery_rows.hpp); 0: no walks but the TS's
  bool arcades = true;          // arcades.ts: the stone galleries under the Rue de Rivoli's raised strips (piers, arches, balcony, lanterns; arcades_port.cpp); both profiles
  bool boats = true;            // boats.ts: the moored boats of each water tile (boats_port.cpp); both profiles. GP_NOBOATS=1 kills boats and river traffic
  bool riverTraffic = true;     // river-traffic.ts: the boats going to and fro along the Seine / the Bay (boats_port.cpp BoatFleet)
  int boatCap = 40;             // most moving boats built per fleet (mobile may lower it; the Seine has about 10, the Bay about 90)
  double boatRange = 1600;      // river-traffic.ts: a boat beyond this many metres of the rider is not drawn (mobile may lower it)
  bool roadSigns = true;       // road-signs.ts: stop / one-way / hill / dead-end / midblock plates on posts (road_signs_port.cpp); both profiles
  bool ferris = true;           // sf/ferris.ts: the SkyStar wheel at the Wharf and La Grande Roue de Paris at the Concorde, turning (ferris_port.cpp); GP_NOFERRIS=1 kills it
  double ferrisRange = 4000;    // metres: the wheel is built / drawn only within this of the rider (a wheel is seen from far; mobile 1200)
  bool farClusters = true;      // sf/far-clusters.ts: Oakland / Emeryville / Berkeley / Burlingame skyline stand-ins + the Port of Oakland's cranes seen from San Francisco (skyline_port.h); GP_NOFARCLUSTERS=1 kills it
  double farClusterMinH = 0;    // metres: the stand-ins' buildings under this are left out (far_clusters.hpp minH; mobile 60: only the towers)
  bool balloons = true;         // paris/balloons.ts: the Ballon de Paris and the Vasque rising on their cables (balloons_port.h); GP_NOBALLOONS=1 kills it
  double balloonRange = 3000;   // metres: a balloon is built / moved only within this of the rider (mobile 1200)
  bool carModels = true;        // cars_real.h: the packs' bodies for most vehicles; false: carkit's own
  bool murals = true;           // geo/murals.hpp: paintings on blank side walls
  bool ivy = true;              // building-ivy.ts: ivy over chosen walls of generic buildings (city_buildings.hpp, ground_port.h part "ivy:<tile>"); GP_NOIVY=1 kills it
  double ivyRange = 0;           // metres: visibility_range_end on the ivy meshes; 0 = always drawn. mobile 140
  bool boulders = true;         // boulders.ts: the rock library on the cliffs and their shore
  bool litter = true;           // litter-glsl.ts: rubbish, fallen leaves, mud and graffiti (litter_port.h); game.ts: the High tier only
  bool affiches = true;         // affiches.ts, posters.ts: the street ads and the columns' posters (affiches_port.h)
  bool mosaics = true;          // street-mosaics.ts: tiled tricolore / cocarde inlays in the Paris pavement (mosaics_port.cpp, Paris only); GP_NOMOSAICS=1 kills them
  double mosaicLift = 0.1;      // street-mosaics.ts MOSAICS.lift: a piece's height over the ground, metres (Godot has no polygon offset: BJS_ZBIAS in the shader does the rest)
  double mosaicSquare = 1.0;    // street-mosaics.ts ?mosaics=N: a multiplier on the share of paved squares that take a piece (street-mosaics.ts: 0 is read as 1)
  bool flags = true;            // flags.ts: OSM's flagpoles, the poles' flags and Pier 39's streamers (flags_port.cpp); both profiles. GP_NOFLAGS=1 kills them
  int flagSegs = 8;             // flags.ts N: cloth segments of a flag (streamers 3/2 as many); flags.ts's own 8, mobile 4
  double flagWind = 1.0;        // the gust sway on the cloth, a multiplier on flags_port.cpp's metres (0 = the TS's still cloth)
  bool dogs = true;             // dog-walks.ts: skinned dogs on leads beside the walkers that own one (dogs_port.cpp, inside CrowdFleet); both profiles. GP_NODOGS=1 kills them
  int dogMax = 20;              // dog-walks.ts MAX_DOGS: the nearest this many dogs are drawn (mobile 8: each is ~10 k triangles, ~40 bone matrices)
  bool cemeteries = true;       // cemeteries.ts: gravestone fields, tombs and alleys inside the cemetery outlines (cemeteries_port.cpp); both profiles. GP_NOCEMETERIES=1 kills them
  double cemeteryRange = 0;     // metres: GeometryInstance3D.visibility_range_end on the cemetery MultiMeshes (a tile's stones vanish beyond it); 0 = always drawn. mobile 140
  bool overhead = true;         // overhead.ts: the contact wire and bracket poles over electric tram track (cemeteries_port.cpp OverheadBuilder); both profiles. GP_NOOVERHEAD=1 kills it
  bool fringe = true;           // fringe.ts: the far buildings the bake packs beyond the box (`lod: far`) as plain massing (ride_port.cpp, geo/fringe.hpp); GP_NOFRINGE=1 kills it
  bool terraces = true;         // terraces.ts: café tables, chairs, pots and boards in front of every Paris café (terraces_port.cpp); both profiles
  bool shopInteriors = true;    // shop-interiors.ts: the traced room behind each ground-floor shop window (the facade shader's SHOP_IM; shop_interiors_port.h); GP_NOINTERIORS=1 kills it. mobile off (a 50-layer array, a list scan per window pixel)
  double webRooms = 0;          // the browser only: pictures behind the shop panes, 2: 320 x 216 a room (30 MB on the card), 1: 160 x 108 (7.5 MB), 0: drawn by trade (shop_interiors_port.h webRooms)
  int facadeDetail = 2;         // facade-material.gdshaderinc FACADE_DETAIL of the near walls: 2 adds soot, render grain, folds in the sheers and rooms behind office glass (one more texture read a pixel); mobile 1
  int grass = 2;                // grass-glsl.ts setGrassDetail (game.ts:513 Auto: 2, the ultra (phone) tier 1; 0 = the flat green): GRASS_DETAIL of the base grass ground (road-material.ts GRASS_GROUND) and the areas' lawns (facade-material.ts GRASS_AREAS). mobile 1
  int grassNear = -1;           // grass-near.ts cards + shells round the rider (game.ts:1176): -1 Auto (desktop at grass 2: high, medium past 3.5 MP), 0 off, 1 medium, 2 high; GP_GRASSQ=high|medium wins. mobile 0 (the TS ultra tier has none)
  bool shopSigns = true;        // signs.ts: shop fascias, blades, corner plaques / street blades, landmark plates (signs_port.cpp); both profiles
  double signRange = 2;         // signs.ts:399 range: tiles from the camera's tile that show their signs (the shader hides the rest)
  int signLetters = 1;          // 0 = boards without lettering (glyph quads off)
  bool crowdExtras = true;      // crowd-baked.ts `extras`: wheelchair users, pram pushers and skateboarders among the strangers (crowd_port.cpp; 6 more bodies); off: they walk or run like the rest
  bool beachCrowd = true;       // beach-crowd.ts: people on towels and their umbrellas on the sandy beaches (people_port.cpp); bodies baked at the first beach
  double beachCrowdRange = 400; // port-only: loungers further than this from the eye are not drawn (the TS draws every one of the loaded tiles)
  bool cableRiders = true;      // cable-riders.ts: passengers on the cable cars (people_port.cpp)
  double cableRiderRange = 220; // cable-riders.ts RANGE
  bool buskers = true;          // buskers.ts: guitar, accordion and trumpet on the pavements (people_port.cpp)
  double buskerRange = 110;     // buskers.ts RANGE
  bool courtPlayers = true;     // sim/players.ts: the games on the sports courts (people_port.cpp; the bodies are the street crowd's runners)
  bool zoo = true;              // zoo.ts: zoo animals, the bison, swans, deer (zoo_port.cpp); loaded when the rider comes near
  double zooRange = 700;        // zoo.ts DRAW: a herd further than this is neither drawn nor moved
  bool cafeDiners = true;       // cafe-diners.ts: bodies in the terraces' taken chairs (crowd_port.cpp; needs terraces)
  int cafeDinerBodies = 5;      // cafe-diners.ts VARIANTS: seated bodies baked (each a full kit body)
  int cafeDinerMax = 100000;    // most diners drawn at once, nearest first (the TS draws every one within cafeDinerRange)
  double cafeDinerRange = 140;  // cafe-diners.ts RANGE: diners further than this from the eye are not drawn
  bool entertainers = true;     // street-entertainers.ts: mimes, statues, painters, jugglers, unicyclists, slacklines and their onlookers (entertainers_port.cpp; GP_NOENTERTAINERS=1 kills it)
  double entertainerRange = 140;  // street-entertainers.ts RANGE: acts further than this from the eye are not drawn
  bool wallace = true;          // fountains.ts:263 wallaceLayer: the trickle from each Wallace drinking fountain (both profiles; off = no trickle)
  // 6. baked shade (shadows_port.*, shadows.ts / vegetation.ts castShadows / landmarks.ts LM_SHADOW_*): the tree leaf shade, the landmarks' model hulls
  int blobs = 0;  /* the traced light casts real shadows; was 1 */                // life.ts:483 the moving things' blob shadows (walkers, vehicles, the rider)
  double blobRange = 150;       // street-fleet.ts:110 BLOB_M: no blob under a moving thing past this from the camera (mobile: nearer)
  int leafShade = 0; /* traced: real shadows; was 1 */            // vegetation.ts:735 a dappled ellipse under every tree (0 = none)
  double leafNear = 45, leafFar = 110;  // shadows.ts:476 LEAF_TUNE near / far: sunflecks fully drawn inside leafNear, a plain lighter ellipse past leafFar (mobile: the fleck noise only close)
  int lmShadow = 0; /* traced; was 1 */             // landmarks.ts:1880 the landmarks' shadow hulls (0 = none)
  int lmShadowMaxParts = 500;   // landmarks.ts:51 LM_SHADOW_MAX_PARTS: past this many chunks a model casts one hull (0 = always one hull of the whole model)
  int groundStride = 1;         // tier.ts groundStride (city.ts:170 setGroundStride): the far ground's grid in terrain steps (ground_far.h); desktop/phone 1, the ultra (mobile) tier 2
  int farGroundChunk = 4;       // ground_far.h: the far ground's chunk side in tiles (4 = city.ts:1381 CHUNK 800 m at 200 m tiles); mobile 8 (fewer draw calls)
  int farMass = 1;              // far-massing.ts: 0 off, 1 load + show above SHOW_AGL (30 m; game.ts:1137 Far city Auto = the desktop tier only, mobile() 0), 2 also at street level (?farmass)
  // 7. statues.ts / vases.ts / roundabout-monuments.ts (statues_port.cpp): pedestals + monuments are per-tile parts; the GLB figures stream in by distance
  bool statues = true;          // statues.ts: the pedestals, the photo-made GLB statues on them, the Paris roundabout monuments (both profiles; GP_NOSTATUES=1 kills all three)
  bool vases = true;            // vases.ts: Versailles's ornamental vases (a static JSON; both profiles; GP_NOSTATUES=1 kills them too)
  double statueRange = 1e9;     // metres: a GLB statue loads within min(its own range, this) of the rider (the TS: its lodRanges.back() / range / 300); mobile 70
  int statueMaxLoaded = 40;     // statues.ts MAX_LOADED: distinct model files in memory at once (mobile 10)
  int statueMaxPlaced = 200;    // statues.ts MAX_PLACED: copies in the scene at once (mobile 40)
  int statueLodMin = 0;         // the least detailed-LOD index an asset may use: 1 = never the 10 k triangle / 1024 px file (mobile)
  // 8. sky life (sky_life_port.cpp): aircraft.ts (jets, helicopters, float planes, light planes, the airship, hot-air balloons, flocks, soaring birds) and birds.ts (scenery ground birds, birdkit)
  bool aircraft = true;         // aircraft.ts; GP_NOAIRCRAFT=1 kills it (GP_SKYBUSY=N is ?aircraft=N, a busier sky)
  double aircraftScale = 1.0;   // × the TS's per-pool instance caps (mobile 0.5: fewer airliners / flocks at once)
  bool birds = true;            // birds.ts + birdkit; GP_NOBIRDS=1 kills it (GP_BIRDSDENSE=1 is ?birds=1: a flock in every square)
  int birdCap = 100000;         // most scenery birds drawn at once, nearest flocks first (mobile 40)
  double birdDraw = 95;         // birds.ts DRAW: birds further than this from the rider are not drawn (they grow in over the last 12 m); mobile 55
  bool critters = true;         // critters.ts + critterkit (squirrels, rabbits, foxes, coyotes, the cemetery cats); GP_NOCRITTERS=1 kills it (GP_CRITTERSDENSE=1 is ?critters=1)
  int critterCap = 100000;      // most small mammals drawn at once, nearest groups first (mobile 24)
  // 9. whole layers, for the settings' switches (engine/app/ui/graphics.cpp)
  bool trees = true, plants = true;   // veg_port.h: trees with palms and crowns; flower beds, hedges, grasses
  bool parked = true;                 // the parked cars
  bool trams = true;                  // trams_port.cpp: streetcars, cable cars, trains (off: nothing to board either)
  bool lamps = true;                  // lamp_port.h: the street lamps' light after dark
  bool nightLights = true;            // night_lights_port.h: fairy lights, garlands, path lights
  int splash = 1;                     // splash_port.h: wheels and feet in puddles; 0 off (phones, LOW)
  int rain = 2;                       // rain_port.h: 2 all, 1 half the far drops, 0 one layer and splashes to 8 m (phone)
  bool steam = true;                  // air_port.h: smoke from chimneys, steam from the street
  bool bags = true;                   // air_port.h: plastic bags blown about
  bool surf = true;                   // extras_port.cpp: the waves on the beaches
  double critterDraw = 75;      // critters.ts DRAW: animals further than this from the rider are not drawn (they grow in over the last 10 m); mobile 45
};

inline Cfg mobile() {
  Cfg c;
  c.mobile = true; c.name = "mobile";
  c.signRange = 1;  // mobile: the signs of the camera's tile and its 8 neighbours only
  c.texSkipAtlas = 1; c.texSkipWalls = 1; c.texSkipRoads = 1; c.texSkipFoliage = 1;
  c.texWallsAstc8 = true; c.texRoadsAstc8 = true;
  c.crowdRange = 60; c.crowdGrow = 10;
  c.carFar = 40; c.parkedRange = 45;
  c.carFarNight = 80;           // the port's own lever (tier.ts has none): the desktop's doubling of FAR_M after dark, on the mobile 40
  // carLetters stays 1: tier.ts gates no car lettering (its `without` names signs/signplates, the game's text atlas, not carkit's own page); --q.carLetters=0 drops the 16 MB page and the letter discard (early-z on a tiler: unmeasured)
  c.viewRing = 1;
  c.viewKeep = 0;               // memory: a tile past the load ring goes at once (9 tiles resident, not 25)
  c.lodThreshold = 5;
  c.fogMul = 2.0;
  c.wheelSides = 8;
  c.crowdLod = true;
  c.tramCap = 48; c.tramRange = 220; c.tramMainLine = 0;  // a Citadis is 4 cars, an LRV 2: ~10 trains' worth; the street cars are the ones the rider meets
  c.scale3d = 0.8;
  c.msaa = 2;                   // a tiler resolves MSAA in tile memory: 2x is nearly free on an iPhone GPU, 4x costs a wider tile (re-measure on device)
  c.rayGlass = 0; c.raySkyPx = 1024;
  c.rayFar = 0; c.rayShadowPx = 1024; c.rayScanPx = 512; c.rayMirrorFar = 0;  // (guesses until measured on a phone)
  c.glowLevels = 0x0C;          // two mid levels only: 2 blur chains instead of 4
  c.shopInteriors = false;
  c.facadeDetail = 1;
  c.setts = 0;
  c.rain = 0; c.splash = 0; c.grass = 1; c.grassNear = 0; // game.ts:513 the ultra tier's grass detail 1 (the simple set), and no near-field grass (game.ts:1180 desktop only)
  c.cliffBlockShare = 0.4;      // half the crags (10 tris each): the rock cells stay
  c.blobRange = 70;
  c.leafNear = 14; c.leafFar = 40;  // the fleck noise is the costly fragment work: close only, a plain ellipse beyond
  c.beachCrowdRange = 90; c.cableRiderRange = 60; c.buskerRange = 60; c.zooRange = 250;  // a phone: the nearest only
  c.crowdExtras = false;        // crowd-baked.ts:223: six more kit bodies
  c.litter = false; c.leafShade = 0; c.lmShadow = 0;  // game.ts:329 tier.ao false (phone, Auto) adds 'shadows' to off: city.ts:7019 lays no baked shade; the blobs (life.ts) stay, nearer
  c.lmShadowMaxParts = 120;     // fewer, coarser hulls: a model of many small parts casts one hull
  c.cafeDinerBodies = 3; c.cafeDinerMax = 60; c.cafeDinerRange = 70; c.entertainerRange = 90;  // a phone: the bodies are 5 variants of ~1.3 k triangles; the nearest few dozen only
  c.groundStride = 2;           // tier.ts:144 ultra groundStride 2: a quarter of the far ground's vertices
  c.farGroundChunk = 8;         // port-only: 1600 m far-ground chunks at stride 2 (40 x 40 cells, as the desktop 800 m chunks at stride 1)
  c.farMass = 0;                // 12.8 MB / ~0.5 M triangles for Paris: never on a phone (game.ts:1136 farCity auto = desktop only)
  c.farClusterMinH = 60; c.balloonRange = 1200;  // a phone: only the towers of the bay's skyline stand-ins; the balloons only when near
  c.ferrisRange = 1200; c.ivyRange = 140;  // a phone: the wheel only when it is near the rider's end of town; ivy only on the walls close by
  c.dogMax = 8;                 // a phone: the nearest few dogs only
  c.flagSegs = 4;               // a phone: half the cloth segments of every flag (a flag is 4 quads of 2 triangles, a streamer 6)
  c.cemeteryRange = 140;        // a phone: the stones of a cemetery tile only within this of the camera (a Montmartre tile is ~5 k parts)
  c.statueRange = 70; c.statueMaxLoaded = 10; c.statueMaxPlaced = 40; c.statueLodMin = 1;  // a phone: only the few statues within a short ride of the rider, in the 5 k triangle / 512 px LOD
  c.aircraftScale = 0.5; c.birdCap = 40; c.birdDraw = 55;  // a phone: half the sky's craft, a few dozen scenery birds, drawn near
  c.critterCap = 24; c.critterDraw = 45;  // a phone: a couple of dozen small mammals, drawn near
  return c;
}

inline bool setField(Cfg& c, const std::string& k, double v) {
  if (k == "texSkipAtlas") c.texSkipAtlas = (int)v; else if (k == "texSkipWalls") c.texSkipWalls = (int)v;
  else if (k == "texSkipRoads") c.texSkipRoads = (int)v; else if (k == "texSkipFoliage") c.texSkipFoliage = (int)v;
  else if (k == "texWallsAstc8") c.texWallsAstc8 = v != 0; else if (k == "texRoadsAstc8") c.texRoadsAstc8 = v != 0;
  else if (k == "marinTrees") c.marinTrees = geo::lean::marinTreeKinds = (int)v; else if (k == "rayLean") c.rayLean = (int)v;
  else if (k == "townFolk") c.townFolk = v; else if (k == "townCars") c.townCars = v; else if (k == "lazyCars") c.lazyCars = v; else if (k == "lazyFolk") c.lazyFolk = v;
  else if (k == "crowdRange") c.crowdRange = v; else if (k == "crowdGrow") c.crowdGrow = v; else if (k == "carFar") c.carFar = v; else if (k == "parkedRange") c.parkedRange = v;
  else if (k == "carNear") c.carNear = v; else if (k == "folkNear") c.folkNear = v; else if (k == "carThin") c.carThin = v; else if (k == "folkThin") c.folkThin = v; else if (k == "carReach") c.carReach = v;
  else if (k == "bedBars") c.bedBars = v; else if (k == "bedFar") c.bedFar = v; else if (k == "fenceNear") c.fenceNear = v; else if (k == "fencePlain") c.fencePlain = (int)v;
  else if (k == "carFarNight") c.carFarNight = v; else if (k == "carLetters") c.carLetters = (int)v; else if (k == "carLights") c.carLights = (int)v;
  else if (k == "viewRing") c.viewRing = (int)v; else if (k == "viewKeep") c.viewKeep = (int)v; else if (k == "midRing") c.midRing = (int)v; else if (k == "lodThreshold") c.lodThreshold = v; else if (k == "fogMul") c.fogMul = v;
  else if (k == "wheelSides") c.wheelSides = (int)v; else if (k == "crowdLod") c.crowdLod = v != 0; else if (k == "crowdVisEnd") c.crowdVisEnd = v;
  else if (k == "tramCap") c.tramCap = (int)v; else if (k == "tramRange") c.tramRange = v; else if (k == "tramMainLine") c.tramMainLine = (int)v;
  else if (k == "scale3d") c.scale3d = v; else if (k == "msaa") c.msaa = (int)v;
  else if (k == "rain") c.rain = (int)v; else if (k == "splash") c.splash = (int)v; else if (k == "steam") c.steam = v != 0; else if (k == "nightLights") c.nightLights = v != 0; else if (k == "bags") c.bags = v != 0;
  else if (k == "rayShadows") c.rayShadows = (int)v; else if (k == "rayShadowPx") c.rayShadowPx = (int)v; else if (k == "rayScanPx") c.rayScanPx = (int)v; else if (k == "rayMirrors") c.rayMirrors = (int)v; else if (k == "rayMirrorReach") c.rayMirrorReach = v;
  else if (k == "rayMirrorSteps") c.rayMirrorSteps = (int)v; else if (k == "rayFar") c.rayFar = (int)v; else if (k == "rayMirrorFar") c.rayMirrorFar = (int)v; else if (k == "rayBounce") c.rayBounce = (int)v; else if (k == "rayScans") c.rayScans = (int)v; else if (k == "rayLamps") c.rayLamps = (int)v; else if (k == "rayGlass") c.rayGlass = (int)v; else if (k == "raySkyPx") c.raySkyPx = (int)v;
  else if (k == "fxaa") c.fxaa = (int)v; else if (k == "alphaCover") c.alphaCover = (int)v; else if (k == "glow") c.glow = (int)v; else if (k == "grade") c.grade = (int)v; else if (k == "film") c.film = (int)v; else if (k == "vignette") c.vignette = (int)v; else if (k == "grain") c.grain = (int)v; else if (k == "glowIntensity") c.glowIntensity = v; else if (k == "glowStrength") c.glowStrength = v;
  else if (k == "glowThreshold") c.glowThreshold = v; else if (k == "glowThresholdNight") c.glowThresholdNight = v; else if (k == "glowBloom") c.glowBloom = v; else if (k == "glowRamp") c.glowRamp = v; else if (k == "glowLevels") c.glowLevels = (int)v;
  else if (k == "blobs") c.blobs = (int)v; else if (k == "blobRange") c.blobRange = v;
  else if (k == "leafShade") c.leafShade = (int)v; else if (k == "leafNear") c.leafNear = v; else if (k == "leafFar") c.leafFar = v;
  else if (k == "lmShadow") c.lmShadow = (int)v; else if (k == "lmShadowMaxParts") c.lmShadowMaxParts = (int)v;
  else if (k == "galleryRange") c.galleryRange = v; else if (k == "cliffs") c.cliffs = (int)v; else if (k == "cliffBlockShare") c.cliffBlockShare = v; else if (k == "fountains") c.fountains = (int)v; else if (k == "wallace") c.wallace = v != 0; else if (k == "arcades") c.arcades = v != 0; else if (k == "parisHouses") c.mansardHouses = v != 0; else if (k == "boats") c.boats = v != 0; else if (k == "riverTraffic") c.riverTraffic = v != 0; else if (k == "boatCap") c.boatCap = (int)v; else if (k == "boatRange") c.boatRange = v; else if (k == "roadSigns") c.roadSigns = v != 0; else if (k == "terraces") c.terraces = v != 0; else if (k == "shopSigns") c.shopSigns = v != 0; else if (k == "signRange") c.signRange = v; else if (k == "signLetters") c.signLetters = (int)v; else if (k == "cafeDiners") c.cafeDiners = v != 0; else if (k == "cafeDinerBodies") c.cafeDinerBodies = (int)v; else if (k == "cafeDinerMax") c.cafeDinerMax = (int)v; else if (k == "cafeDinerRange") c.cafeDinerRange = v; else if (k == "entertainers") c.entertainers = v != 0; else if (k == "entertainerRange") c.entertainerRange = v; else if (k == "farMass") c.farMass = (int)v; else if (k == "groundStride") c.groundStride = (int)v; else if (k == "farGroundChunk") c.farGroundChunk = (int)v;
  else if (k == "cemeteries") c.cemeteries = v != 0; else if (k == "cemeteryRange") c.cemeteryRange = v; else if (k == "overhead") c.overhead = v != 0; else if (k == "fringe") c.fringe = v != 0;
  else if (k == "carModels") c.carModels = v != 0;
  else if (k == "murals") c.murals = v != 0;
  else if (k == "farClusters") c.farClusters = v != 0; else if (k == "farClusterMinH") c.farClusterMinH = v; else if (k == "balloons") c.balloons = v != 0; else if (k == "balloonRange") c.balloonRange = v; else if (k == "ferris") c.ferris = v != 0; else if (k == "ferrisRange") c.ferrisRange = v; else if (k == "ivy") c.ivy = v != 0; else if (k == "ivyRange") c.ivyRange = v;
  else if (k == "mosaicLift") c.mosaicLift = v;
  else if (k == "setts") c.setts = (int)v;
  else if (k == "shopInteriors") c.shopInteriors = v != 0;
  else if (k == "webRooms") c.webRooms = v;
  else if (k == "facadeDetail") c.facadeDetail = (int)v;
  else if (k == "grass") c.grass = (int)v; else if (k == "grassNear") c.grassNear = (int)v;
  else if (k == "boulders") c.boulders = v != 0;
  else if (k == "litter") c.litter = v != 0;
  else if (k == "beachCrowd") c.beachCrowd = v != 0; else if (k == "beachCrowdRange") c.beachCrowdRange = v; else if (k == "cableRiders") c.cableRiders = v != 0; else if (k == "cableRiderRange") c.cableRiderRange = v;
  else if (k == "buskers") c.buskers = v != 0; else if (k == "buskerRange") c.buskerRange = v; else if (k == "courtPlayers") c.courtPlayers = v != 0; else if (k == "zoo") c.zoo = v != 0; else if (k == "zooRange") c.zooRange = v;
  else if (k == "crowdExtras") c.crowdExtras = v != 0;
  else if (k == "affiches") c.affiches = v != 0;
  else if (k == "mosaics") c.mosaics = v != 0; else if (k == "mosaicSquare") c.mosaicSquare = v;
  else if (k == "dogs") c.dogs = v != 0; else if (k == "dogMax") c.dogMax = (int)v; else if (k == "flags") c.flags = v != 0; else if (k == "flagSegs") c.flagSegs = (int)v; else if (k == "flagWind") c.flagWind = v; else if (k == "statues") c.statues = v != 0; else if (k == "vases") c.vases = v != 0; else if (k == "statueRange") c.statueRange = v; else if (k == "statueMaxLoaded") c.statueMaxLoaded = (int)v; else if (k == "statueMaxPlaced") c.statueMaxPlaced = (int)v; else if (k == "statueLodMin") c.statueLodMin = (int)v;
  else if (k == "aircraft") c.aircraft = v != 0; else if (k == "aircraftScale") c.aircraftScale = v; else if (k == "birds") c.birds = v != 0; else if (k == "birdCap") c.birdCap = (int)v; else if (k == "birdDraw") c.birdDraw = v; else if (k == "critters") c.critters = v != 0; else if (k == "critterCap") c.critterCap = (int)v; else if (k == "critterDraw") c.critterDraw = v;
  else if (k == "quickmarks") c.quickmarks = (int)v; else if (k == "rotors") c.rotors = (int)v; else if (k == "clockHands") c.clockHands = (int)v;
  else if (k == "trees") c.trees = v != 0; else if (k == "plants") c.plants = v != 0; else if (k == "parked") c.parked = v != 0; else if (k == "trams") c.trams = v != 0; else if (k == "lamps") c.lamps = v != 0; else if (k == "surf") c.surf = v != 0;
  else return false;
  return true;
}

inline Cfg build() {
  bool wantMobile = false, forceDesktop = false;
  const String os = OS::get_singleton()->get_name();
  if (os == "iOS" || os == "Android") wantMobile = true;
  if (const char* e = std::getenv("GP_QUALITY")) { if (!std::strcmp(e, "mobile")) wantMobile = true; else if (!std::strcmp(e, "desktop")) forceDesktop = true; }
  std::map<std::string, double> over;
  PackedStringArray args = OS::get_singleton()->get_cmdline_user_args();
  const PackedStringArray more = OS::get_singleton()->get_cmdline_args();
  args.append_array(more);
  for (int i = 0; i < args.size(); i++) {
    const std::string a = args[i].utf8().get_data();
    if (a == "--quality=mobile") { wantMobile = true; forceDesktop = false; }
    else if (a == "--quality=desktop") { forceDesktop = true; wantMobile = false; }
    else if (a.rfind("--q.", 0) == 0) { const size_t eq = a.find('='); if (eq != std::string::npos) over[a.substr(4, eq - 4)] = std::atof(a.c_str() + eq + 1); }
  }
  Cfg c = (wantMobile && !forceDesktop) ? mobile() : Cfg();
  for (auto& [k, v] : over) setField(c, k, v);
  return c;
}

/** the active profile, built on first use (call from the main thread first: OS singleton) */
inline Cfg& cfg() { static Cfg c = build(); return c; }

/** the layers' five-second log lines (RIDE-DOGS, RIDE-ENTERTAINERS): in test rides and with GP_DEBUG set, not while somebody plays */
inline bool rideLog() {
  static const bool on = [] {
    if (std::getenv("GP_DEBUG")) return true;
    std::string all; const PackedStringArray args = OS::get_singleton()->get_cmdline_user_args(); for (int i = 0; i < args.size(); i++) all += std::string(" ") + args[i].utf8().get_data();
    if (const char* e = std::getenv("GP_ARGS")) all += std::string(" ") + e;
    for (const char* t : {" --ride-smoke", " --ride-shot", " --pack-sweep", " --rec-after-ready", " --fixed"}) if (all.find(t) != std::string::npos) return true;
    return false;
  }();
  return on;
}
}  // namespace gq
