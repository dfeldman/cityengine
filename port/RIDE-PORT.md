# RIDE-PORT — the gameplay core (how the rider moves through the city)

Sources ported (working tree, mtimes 2026-12-13): src/city/ridegraph.ts 12-11 20:17 (rideExits, trunkName, againstFreeway, mapEdgeAt, project, locate),
src/city/ridebin.ts 12-11 15:00 (decodeRide, rideGrid), src/sim/navigate.ts 11-22 18:11, src/sim/ride.ts 11-15 14:57, src/sim/route.ts 12-10 19:21,
src/city/graph.ts 11-22 18:11, src/city/geo.ts 09-20, terrain.ts profileAt (already port/geo/terrain.hpp). Other sessions edit ridegraph.ts/ridebin.ts:
if a passing test fails, compare the mtimes in line 1 of port/golden/out/ride-*.jsonl first.

## Module graph (TS -> C++, namespace geo::ride, port/geo/ride/)
    ridebin.ts decodeRide + RideColumns + rideGrid  -> ridebin.hpp   (ride-bike.bin + .side.json -> RideGraph, eager edges)
    graph.ts / geo.ts / ridegraph.ts queries         -> graph.hpp     (RideEdge, exits, resolve, rideExits, trunkName, mapEdgeAt, project, locate)
    sim/ride.ts  (power -> speed, corner/leader caps)-> ride_model.hpp
    sim/navigate.ts Navigator (steering, junction choice, arcs, S-jogs, lanes, weave, fences) -> navigate.hpp
    sim/route.ts nearestOnGraph + planRoute (GPS)    -> route.hpp
    game.ts per-frame rider loop + chase camera      -> frame.hpp    (port of golden/ride-loop.ts, the MIRROR; pure, dt + sim clock in)
Reuses terrain.hpp profileAt (the felt grade is profileAt on the ride edge's OWN heights; terrain/StreetGrade only moves the drawn groundY).

## Data (public/cities/<city>/v3/)
ride-bike.bin + ride-bike.side.json are the live files (ride-run.* for the treadmill mode; ride-bike.json is an OLD bake, never use it).
Columns: pOff/px/pz/ph (f32), hasH, oOff/oId(f64)/oRev/oLen, per-edge flags/noflags bit words, n:id/a/b/width/walk, d:surface/name/kind dictionaries,
side.extra = rare fields (lane, ease, layer, service). The layout is per city: decode reads cols/nums/dicts/flags from the sidecar, nothing hard-coded.
paris-centre decodes in ~160 ms (59,750 edges), san-francisco 33 ms. Tours/stops (src/city/{sf,paris}/tours.ts) are TS data: not yet exported.

## Sim vs Babylon/DOM
Sim (ported): Navigator, Ride, planRoute/nearestOnGraph, rideExits, the frame step (GPS replan each 1000 ms, route exit request, corner radius,
advance/backUp/sidestep, wall undo, U-turn swing, jump ease, bikePose, camera eye/target). Inputs the game takes from the world arrive in FrameIn:
hold, leader (traffic.heldBy), wall (traffic.solidAt), usualRoom (city.clearBehind), through (trees.canopyAlong), vaultH (passage/tunnel/roof), terrain heightAt, surfaceOf(mapEdgeId).
Not ported: first-person eye, transit/cable cars, park raw ground, FOV, HUD/minimap/tours cards,
TourGuide/Sights (pure but need tour data), locate() needs the MAP graph (callback).
No Math.random anywhere in the sim (golden asserts 0 calls). Hands-off: with no route the rider holds THE COURSE (straight on). The driver is the DELIVERY GAME (platform => mode 'trainer', autoAccept 12 s; tours are a different mode, `deliveries = !opts.tour`): game/delivery.hpp + game/deliveries.hpp, hooked by GameLoop::deliver/collided and RiderFrame::deliveryRouted. Kitchens are read from src/city/<region>/restaurants.json; `onlyBuilt` drops kitchens outside a mini bake.

## Tests (clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo -Iport/geo/ride -Iport/tests ...; goldens: npx vite-node port/golden/ride.ts -- cities=cite-mini,sf-mini seeds=10 steps=4000)
ride_graph_test <city>  decode + exits/rideExits/trunkName/mapEdgeAt/project/locate/nearestOnGraph/planRoute (eps 1e-9, in practice bit-exact)
ride_run_test <city>    10 seeded runs x 4000 steps (dt 0.05), every step compared: nav state, drawn point, pose, camera, route
ride_big_test <city>    whole-city decode checksums (paris-centre, san-francisco)
Driver (golden/ride.ts == tests/ride_run_test.cpp, mulberry32): slow and fast input, request/cycle/nudge/weave/fence/tap/hold/turnAround, GPS tours (tour + plain cost),
holds, leaders, wall undo, speedup 2.5; seeds start at dead ends, eased merges and lanes.

## Port order (done) / next
1 decode+queries  2 Ride+Navigator  3 route  4 frame+camera  — all exact on cite-mini and sf-mini.
Next: lazy column views for mobile memory (edges are materialized eagerly), tours export + TourGuide, paris-centre run golden (ease/lane heavy), fdlibm trig if a branch ever flips
(std:: libm used, as the other ports; no flip seen), the traffic/crowd steering that feeds `leader`/`wall`, bake-time ride-graph build (ridegraph.ts rideGraph, 2.7k lines) if the phone must bake.

## Model walks + overrides (2026-12-13)
ride/model_walks.hpp: city/model-walks.ts + game.ts:474 (ride graph lift) + map/store.ts liftPackedWalks (CityData::load; PackedEdge.onModel -> mapEdge). Only region paris has modelWalks (Trocadero parvis): bir-hakeim-mini and paris-centre contain it. golden/model-walks.ts + tests/model_walks_test (eps 0); ride_run_test bir-hakeim-mini runs with the lift (golden/ride.ts mirrors it; seed%5==3 starts on a lifted edge).
ride/overrides.hpp: RIDE_OVERRIDES data + ridefile.ts closedTest/keepOut/handWalks/rideFor-inputs (everything before the rideGraph call; golden/overrides.ts captures the real call via golden/overrides.vite.config.ts), tests/overrides_test (eps 0). Runtime needs none of it: the bake applies the overrides.
projection.hpp lonScale now uses jsCos (std::cos was 1 ulp off at the tuileries-mini and marais-mini origins).
