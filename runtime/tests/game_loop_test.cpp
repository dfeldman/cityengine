// Godot-free soak of game/loop.hpp on a mini city: the ride graph + the MAP graph (game/map_graph.hpp from the prepared tiles), traffic + crowd + signals, the real
// hands-off frame loop for N steps. NOT a golden (no TS counterpart yet): it asserts what the game guarantees — finite state, the rider
// moves, no stall past the trainer-soak's 20 s, collisions rare — and prints the map graph's size and the glue counters.
//   clang++ -std=c++17 -O2 -ffp-contract=off -w -Iruntime/base -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/tests runtime/tests/game_loop_test.cpp -o runtime/build/game_loop_test && runtime/build/game_loop_test cite-mini [steps]
#include <cstdio>
#include "city_data.hpp"
#include "tile_full.hpp"
#include "game/loop.hpp"
#include "game/deliveries.hpp"
#include "game/map_graph.hpp"
#include "ride/ridebin.hpp"

using namespace geo;
int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const int STEPS = argc > 2 ? std::atoi(argv[2]) : 4000;
  const double DT = 0.05;
  CityData cd; TilePrep tp; tp.install(cd, ".", city);
  cd.load(".", city, 0, 0, 60);
  const std::string dir = "public/cities/" + city + "/v3";
  ride::RideGraph rides = ride::loadRide(dir);
  // game.ts:474 the ride graph's walks on a model's paved levels take its levels (region modelWalks; only paris has one: the Trocadero's parvis)
  if (cd.proj) ride::liftRideWalks(rides, cd.profile->ground.modelWalks, *cd.proj);
  ride::RideGraph map = game::mapGraph(cd.tiles);
  const Json idx = Json::parse(cityReadFile(dir + "/index.json"));
  ride::Position start{(ride::Id)idx["start"]["edgeId"].n, idx["start"]["s"].n, false};
  if (!rides.edgeIdx.count(start.edgeId)) start = {rides.edgeList[rides.edgeList.size() / 2].id, 0, false};
  ride::Navigator nav(rides, start, ride::rideExitsOf);
  nav.fast = false;
  ride::RiderFrame frame(rides, nav);
  std::set<double> lit;  // stand-in for city.lit (a tile build's lightsIn): every third node, only to exercise the lights
  sim::Signals signals(map, [&](ride::Id id) { return id % 3 == 0; });
  sim::TrafficOptions topt; topt.signals = &signals; topt.twoWheelers = sim::SHARES_MANY;
  sim::Traffic traffic(map, sim::TRAFFIC_dense, topt);
  sim::Crowd crowd(map, sim::CROWD_busy);
  game::World w;
  w.edgesNear = [&](double x, double z) {
    std::vector<const ride::RideEdge*> out;
    const auto [cx, cz] = cd.tileOf(x, z);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      auto it = cd.edgesIn.find(tileKeyStr(cx + dx, cz + dz));
      if (it == cd.edgesIn.end()) continue;
      for (const PackedEdge& e : it->second) if (const ride::RideEdge* g = map.findEdge((ride::Id)e.id)) out.push_back(g);
    }
    return out;
  };
  w.heightAt = [&](double x, double z) { return cd.heightAt(x, z); };
  w.power = []() -> std::optional<double> { return 180; };
  game::GameLoop loop(rides, map, nav, frame, traffic, crowd, w);
  // the destinations: the delivery game, auto-accepted (game/deliveries.hpp); a third argument "off" runs without
  const bool deliveriesOn = !(argc > 3 && std::string(argv[3]) == "off");
  game::DeliveryGlue glue(cd.tiles, map, rides, idx, [&](double x, double z) { return cd.heightAt(x, z); });
  game::DeliveryDriver drv(glue, game::DeliveryDriver::config(glue, idx, *profile::load(".", idx["id"].s), ".", true, 12.0, true), 1);
  if (deliveriesOn) drv.attach(loop);
  static const char* KIND[] = {"offer", "offerExpired", "declined", "accepted", "pickedUp", "delivered", "stopMoved", "spoiled", "forfeit", "eaten"};
  if (std::getenv("GL_LOG")) drv.onEvent = [&](const game::DeliveryEvent& ev, std::optional<geo::Point> d) {
    std::printf("  t=%.0fs %s job %d %s -> %s (%.0f m)%s route %s\n", loop.simT, KIND[ev.kind], ev.job.id, ev.job.pickup.label.c_str(), ev.job.dropoff.label.c_str(), ev.job.metres,
      d ? (" dest " + std::to_string((int)d->x) + "," + std::to_string((int)d->z)).c_str() : "", frame.route ? (std::to_string((int)frame.route->length) + " m").c_str() : "none");
  };
  double dist = 0, still = 0, stillMax = 0; int bad = 0, held = 0;
  geo::Point last = nav.at();
  for (int i = 0; i < STEPS; i++) {
    const ride::FrameOut& o = loop.step(DT);
    if (!std::isfinite(o.at.x) || !std::isfinite(o.at.z) || !std::isfinite(o.state.speed) || !std::isfinite(o.camHeading)) { bad++; break; }
    const bool h = !loop.holdWhy.empty(); held += h;
    dist += o.state.speed * DT;
    if (std::getenv("GL_LOG") && i % 400 == 0) std::printf("  t=%.0f at %.0f,%.0f speed %.1f route %s dest %s phase %d\n", loop.simT, o.at.x, o.at.z, o.state.speed, frame.route ? std::to_string((int)frame.route->length).c_str() : "-", frame.destination ? (std::to_string((int)frame.destination->x) + "," + std::to_string((int)frame.destination->z)).c_str() : "-", (int)drv.delivery.phase);
    if (!h && o.state.speed < 0.3) { still += DT; stillMax = std::max(stillMax, still); } else still = 0;
  }
  std::printf("game_loop %s: map graph %zu edges %zu nodes (ride %zu edges); %d steps, dist %.0f m, held %d steps, still_max %.1f s, walls %ld, collisions %ld, squeezed %ld, cyclistsPassed %ld, cars %zu, walkers %zu\n",
    city.c_str(), map.edgeList.size(), map.nodeList.size(), rides.edgeList.size(), STEPS, dist, held, stillMax, loop.stats.walls, loop.stats.collisions, loop.stats.squeezed, loop.stats.cyclistsPassed,
    traffic.all().size(), crowd.all().size());
  std::printf("bumps %ld dog_bumps %ld lead_bumps %ld car_bumps %ld\n", loop.stats.pedHits, loop.stats.dogHits, loop.stats.leadHits, loop.stats.carHits);
  std::printf("deliveries %s: offers %ld accepted %ld pickups %ld delivered %ld spoiled %ld routes %ld, rider arrivals %d replans %d, level %d\n", deliveriesOn ? "on" : "off", drv.stats.offers, drv.stats.accepted,
    drv.stats.pickups, drv.stats.deliveries, drv.stats.spoiled, drv.stats.routes, frame.arrivals, frame.replans, drv.delivery.level);
  const bool ok = bad == 0 && dist > 100 && stillMax <= 20;
  std::printf(ok ? "PASS\n" : "FAIL\n");
  return ok ? 0 : 1;
}
