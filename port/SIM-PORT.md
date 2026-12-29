# SIM-PORT — traffic and crowd (cars, pedestrians, NPC cyclists) -> port/geo/sim/, namespace geo::sim

Sources (working tree, 2026-12-13): src/sim/traffic.ts (1907 lines), crowd.ts (1002), signals.ts, collide.ts, two-wheelers.ts, city/graph.ts (exits). The golden file's first line
holds their mtimes: if a passing test starts failing, compare them first (other sessions edit src/sim). `src/sim/traffic-head.ts` is a stale copy, never imported.

## Module graph
    signals.ts  Signals (lights/stop control per node, aspect/clearing/walk)    -> sim/signals.hpp   (control() returns shared_ptr; `lit`/`decided` are callbacks)
    collide.ts  Box, SIZE, overlap, boxOf; two-wheelers.ts twoWheelOf, tables   -> sim/common.hpp     (+ Rng = traffic/crowd seeded stream, Mulberry = golden driver)
    traffic.ts  Traffic: populate, IDM drive, junction rules (mayEnter, arcs),  -> sim/traffic.hpp
                move, update, leaderFor / solidAt / alongside / weave / squeezeAround
    crowd.ts    Crowd: populate (walk/run/cycle, groups, dog/chair/pram/skate    -> sim/crowd.hpp
                flags), sidesteps, car-aware cyclists, rider yield, carryOn
Wiring (game.ts 4039-4106, order matters): traffic.update(dt, riderNow, near) -> crowd.update(dt, at, near, traffic.footprints()) -> traffic.setCyclists(crowd.cycleBodies()).
Rider coupling (ride/frame.hpp FrameIn): `leader` = traffic.leaderFor(riderNow) {gap, speed}; `wall` = traffic.solidAt(riderNow, box) != null; `weave` input = alongside() + weave();
collisions = update()'s return (the game stops the bike). RiderNow is built by game.ts from the Navigator (at, heading, speed, edge, s, dir, grade, box, turn, y): Navigator::at() etc.

## Data sources
The sims run on the MAP graph (CityGraph: edges with width/walk/kind/oneway/foot/heights/raised, nodes) that game.ts builds; here the decoded RIDE graph (ride/ridebin.hpp
RideGraph) stands in: it has every field the sims read except `park` and `onModel` (never set by ridebin.ts, so false in both). Nothing is baked for the sims: no crowd/traffic files,
all state is runtime (spawns are seeded from edge ids; the only unseeded input is Math.random = 0 calls, checked). Callbacks the game supplies (zoneFactor, carFree, closed,
edgeFactor, Signals.lit/decided, twoWheelers shares) are plain std::function options. The game's `near` edges = the tile-streamed edges around the rider (any iterable, graph order).

## Sim vs render
Sim (ported): every per-agent field (vehicle s/dir/speed/lane/at/heading/y/level/slope/why, walker s/side/dodge/at/heading/phase/y/level/dog position, look hex). Render (Babylon, out of
scope): instanced car/bus/two-wheeler meshes (render/street-fleet.ts reads Vehicle.size/colour/ride/slope), crowd-baked.ts / avatar kit (reads Walker.phase, look), brake lights = Vehicle.waiting.

## Status (all bit-exact, eps 1e-9; cite-mini + sf-mini, 2 seeds each, 3000 steps of 0.05 s, dense traffic + busy crowd, ~110-200 cars and ~130-180 walkers)
Traffic: every step's counts, collisions, leaderFor, solidAt, alongside, weave and sums over all vehicles; every 25 steps every vehicle's full state (28 fields). Crowd: every step's sums, every 25
steps every walker (37 fields). The golden driver is a scripted rider (5 m/s, stops 100 of every 600 steps) that the C++ test mirrors line for line; carFree/closed/edgeFactor are id-modulo stand-ins.
Exercised: buses, taxis, two-wheelers, car-free streets, lights/stop signs, left turns, passing a stopped rider, weave, leader/wall (1000+ leaders, 4-33 walls per run), dogs, prams, skaters, groups,
cyclists yielding to cars and cars following cyclists. NOT exercised: collisions (0 hits: the scripted rider keeps 1.5 m right of the lane), chairs (0 drawn), rechooseOn (off in the game).
Run: port/golden/sim-traffic.sh [steps=3000]   (one process per city/seed: crowd.ts's module-global nextWalkerId feeds the chair/pram/skate draws)
     clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo -Iport/geo/ride -Iport/geo/sim -Iport/tests port/tests/sim_traffic_test.cpp -o port/build/sim_traffic_test && port/build/sim_traffic_test sf-mini 1
Numerics: Math.pow(x,4)/(**2) are std::pow (V8's ieee754::pow may differ by an ulp; no mismatch seen in 12k steps); Math.hypot = jsHypot; sin/cos/atan2 = libm.

## Left out of the ported core (listed, not needed for the ride loop)
setParked/parkedLine (kerb bays' parked cars; `parkedLine` feeds Navigator.capHome) — needs the stalls list, which is game glue (the parked cars are drawn, cars_port.cpp parkTile, but not collision bodies).
Traffic.setTransit IS ported (2026-12-15, below). Crowd.setWater (rivers under footways: bridge()/wet() are false), cycleBodies->weave `others` (game.ts cyclistBodies).
Not here at all (later, per the brief): dogs' own animation/dogkit, wheelchairs/prams/skaters' render (flags are simulated), entertainers, aircraft, birds, critters, sim/transit.ts (the rider boarding a cable car / streetcar: the native ride is hands-off, nothing presses B),
sim/players.ts (multi-rider), sim/energy.ts, traffic-soak style long runs.

## Port order for the rest
1. wire FrameIn.leader/wall from Traffic (frame.hpp already takes them): needs the RiderNow builder from Navigator state (Navigator::at, elevation grade, bike Box).
2. setParked/parkedLine once the parking stalls (port/geo/parking.hpp) are in the runtime. 3. transit.ts + setTransit. 4. tile streaming: edgesNear from the loaded tiles' edges, Traffic.forget on prune.

## Transit (2026-12-15): geo/sim/trains.hpp + Traffic::setTransit
Buses were already in traffic.hpp (kind Bus, drawn by cars_port.cpp). The rest of "transit" is render/life.ts's train engine (rails, joined street pieces, stops, one train per rail bundle, dwell,
braking for the rider / cars / walkers / other trams, one-way tracks, the cable-car turntable, `transitBodies`) and Traffic.setTransit + every `trams` loop of traffic.ts (lanes, junction boxes, the sweep
obstacle in `drive`, the hit loop, solidAt/alongside/weave/leaderFor/squeezeAround/creeping via withTrams). Golden: port/golden/sim-transit.ts drives the REAL Life (Babylon NullEngine) on the city's tiles
(game.ts onTile order: addStops, addRails), feeds its transitBodies to traffic.setTransit a frame later and runs the sim-traffic driver with a rider placed on the street of the first street tram;
sim_transit_test mirrors it (stock constants, rail/train lists after the tiles, every step's sums, every 25 steps every body, train, tram stand-in and trainInfo). sf-mini (Muni light rail, 143-204 cars,
185 cars queued behind a tram), seguin-mini (Paris tram, 1 rider hit), debussy-mini: 0 mismatches. Run: sh port/golden/sim-transit.sh; port/build/sim_transit_test sf-mini 1.
PORT-ONLY (marked in the header): `Trains::addRails(rails, tile)` / `dropTile(tile)` tombstone a line when every tile that brought a piece of it is gone (TS rails are append-only); a re-entering tile re-adds it.
Hook: GameLoop::beforeTraffic (game.ts:4037 setTransit(life.transitBodies)); trackDirection (game.ts:1720) in ride_port.cpp over the map graph's edges.
Not ported: render/sf/trains.ts + paris/trains.ts bodies (every car is carriage() stretched to the stock's shadow dimensions in the stock's livery: trams_port.cpp), blob shadows, the gondola, boarding (transit.ts).
