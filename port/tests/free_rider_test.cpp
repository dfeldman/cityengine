// The free rider (geo/ride/free_rider.hpp) without a window: the body on a flat made-up ground (stopping, wet, tunnelling, walls, kerbs, the hop), and the
// real cities streamed tile by tile round it with the real game loop: an hour hands-off in each, tours, a delivery, and a person's random hand on the bars.
//   clang++ -std=c++17 -O2 -ffp-contract=off -w -Iport/geo -Iport/geo/ride -Iport/geo/sim port/tests/free_rider_test.cpp -lz -o port/build/free_rider_test && port/build/free_rider_test
// No arguments: everything, four processes at a time. `free_rider_test ride|person|tour|delivery <city> [minutes] [seed]`: one of them. ENGINE_REPO: where public/ is. FR_LOG=1: more to read.
#include <sys/wait.h>
#include <unistd.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <random>
#include "city_data.hpp"
#include "tile_full.hpp"
#include "game/deliveries.hpp"
#include "game/free_glue.hpp"
#include "game/map_graph.hpp"
#include "game/tour.hpp"
#include "game/tours_data.hpp"
#include "ride/ridebin.hpp"
#ifndef ENGINE_REPO
#define ENGINE_REPO "/Users/dfeldman/cityengine"
#endif
using namespace geo;
static const bool LOG = std::getenv("FR_LOG") != nullptr;
static double msNow() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static int bad = 0;
static void check(bool ok, const char* what) { if (!ok) { bad++; std::printf("  FAIL %s\n", what); } }

// ---- a made-up ground: flat, with what the test puts on it
struct Flatland : ride::FreeWorld {
  std::function<double(double, double)> h = [](double, double) { return 0.0; }; ride::Footing foot = ride::Footing::Asphalt; std::vector<std::array<double, 4>> walls; std::vector<std::array<double, 3>> posts, crowns; double deckZ0 = 1e9, deckZ1 = 1e9;
  ride::FreeGround ground(double x, double z, double y) override { const double g = h(x, z); return {g, g < y + 0.6, false, false, foot}; }
  bool solid(double, double, double) override { return false; }
  bool contact(double x, double z, double, double r, ride::FreeContact& c) override {
    c.depth = 0; auto near = [&](double px, double pz, double R) { const double d = std::hypot(x - px, z - pz); if (d < R && R - d > c.depth) c = {(x - px) / d, (z - pz) / d, R - d}; };
    for (auto& w : walls) { const double dx = w[2] - w[0], dz = w[3] - w[1], u = std::clamp(((x - w[0]) * dx + (z - w[1]) * dz) / (dx * dx + dz * dz), 0.0, 1.0); near(w[0] + dx * u, w[1] + dz * u, r); } for (auto& p : posts) near(p[0], p[1], r + p[2]); return c.depth > 0;
  }
  bool blocks(double x, double y, double z) override { if (y < h(x, z) + 0.1) return true; if (z > deckZ0 && z < deckZ1 && y > 4.6 && y < 6) return true; for (auto& c : crowns) { const double q = (y - 6.5) / 3; if (((x - c[0]) * (x - c[0]) + (z - c[1]) * (z - c[1])) / (c[2] * c[2]) + q * q < 1) return true; } return false; }
};
struct Bench {   // one straight street, 4 km north
  ride::RideGraph g; Flatland w; std::unique_ptr<ride::Navigator> nav; std::unique_ptr<ride::RiderFrame> frame; std::unique_ptr<ride::FreeRider> r; double t = 0, watts = 150; ride::FrameOut o;
  Bench() { ride::RideEdge e; e.id = 1; e.a = 1; e.b = 2; e.points = {{0, 0}, {0, 4000}}; e.length = 4000; e.width = 8; e.surface = "asphalt"; e.hasHeights = true; e.heights = {0, 0}; g.edgeList.push_back(e); g.edgeIdx[1] = 0; g.nodeList.push_back({1, {0, 0}, {1}}); g.nodeList.push_back({2, {0, 4000}, {1}}); g.nodeIdx[1] = 0; g.nodeIdx[2] = 1; g.columns.px = {0, 0}; g.columns.pz = {0, 4000}; g.columns.pOff = {0, 2}; g.columns.ids = {1};
    nav.reset(new ride::Navigator(g, {1, 50, false}, ride::rideExitsOf)); frame.reset(new ride::RiderFrame(g, *nav)); r.reset(new ride::FreeRider(*nav, g, *frame, w)); r->place(); }
  void go(double s, double dt = 1 / 60.0) { for (double q = 0; q < s; q += dt) { ride::FrameIn f; f.dt = dt; f.now = t * 1000; f.power = watts; o = r->step(f); t += dt; } }
  void at(double v) { r->v = v; frame->ride.set(v); }
};
static double stop(double v, double wet, ride::Footing f = ride::Footing::Asphalt, double* skid = nullptr, double* dive = nullptr) { Bench b; b.w.foot = f; b.r->wet = wet; b.at(v); b.go(0.2); b.at(v); const double z0 = b.r->z; b.r->brake = 1; for (int i = 0; i < 600 && b.r->v > 0.01; i++) { b.go(1 / 60.0); if (skid) *skid = std::max(*skid, b.r->skid); if (dive) *dive = std::min(*dive, b.r->dive); } return b.r->z - z0; }
static void bodyTests() {
  double sk = 0, dv = 0; const double dry = stop(25 / 3.6, 0, ride::Footing::Asphalt, &sk, &dv), wet = stop(25 / 3.6, 1), cob = stop(25 / 3.6, 0, ride::Footing::Cobbles), fast = stop(40 / 3.6, 0);
  std::printf("stopping from 25 km/h: dry %.2f m, wet %.2f m (x%.2f), cobbles %.2f m; from 40 km/h dry %.2f m; rear skid %.2f, dive %.1f deg\n", dry, wet, wet / dry, cob, fast, sk, dv * 57.3);
  check(dry > 3.4 && dry < 4.1, "dry stop 3.5-4 m"); check(wet / dry > 1.35 && wet / dry < 1.7, "wet stop about half again"); check(sk > 0.3, "the rear skids at full brake");
  int through = 0, tried = 0; double fell = 0; for (double ang : {0.0, 0.3, 0.6, 1.0, 1.3}) for (double off = 0; off < 1; off += 0.13) for (double dt : {1 / 120.0, 1 / 60.0, 0.05}) { Bench b; b.at(60 / 3.6); const double L = 40; b.w.walls = {{-L * std::cos(ang), 80 + off - L * std::sin(ang), L * std::cos(ang), 80 + off + L * std::sin(ang)}}; b.r->steer = 1e-6; int f = 0; b.r->onHit = [&](const ride::FreeHit&) { f++; }; for (int i = 0; i * dt < 4; i++) { if (b.r->v > 1) b.at(std::max(b.r->v, 60 / 3.6)); b.go(dt, dt); } const double side = -(b.r->x) * std::sin(ang) + (b.r->z - 80 - off) * std::cos(ang); tried++; through += side > 0; fell += f > 0; }
  { Bench b; b.at(60 / 3.6); b.w.posts = {{0.05, 90, 0.06}}; b.r->steer = 1e-6; b.go(1.5, 0.05); tried++; through += b.r->z > 90 && b.r->v > 10; }
  std::printf("tunnelling at 60 km/h: %d of %d went through\n", through, tried); check(through == 0, "nothing is ridden through at 60 km/h");
  { Bench b; b.at(6); b.w.walls = {{1.2, 0, 1.2, 400}}; b.r->steer = 0.25; b.go(1.2); const double v = b.r->v; std::printf("along a wall: %.1f of 6 m/s left, heading off it by %.1f deg\n", v, b.r->heading * 57.3); check(v > 2.5 && b.r->x < 1.2, "a wall is glanced along"); }
  { Bench b; b.at(6); b.w.h = [](double, double z) { return z > 60 ? 0.12 : 0.0; }; double bob = 0; for (int i = 0; i < 200; i++) { b.go(1 / 60.0); bob = std::max(bob, std::fabs(b.r->bob)); } std::printf("a 12 cm kerb: up at %.2f m, %.1f m/s, bob %.0f mm\n", b.r->y, b.r->v, bob * 1000); check(b.r->y > 0.1 && bob > 0.01, "a kerb is climbed and felt"); }
  { Bench b; b.at(6); b.r->hop = true; b.go(0.4); b.r->hop = false; double top = 0; for (int i = 0; i < 90; i++) { b.go(1 / 60.0); top = std::max(top, b.r->y); } std::printf("the hop: %.2f m high, %.2f s in the air\n", top, b.r->stats.airMax); check(top > 0.25 && top < 0.7 && !b.r->air, "the hop"); }
  { Bench b; b.at(8); double lean = 0, y0 = 0; b.r->steer = 1; b.go(1.2); lean = b.r->lean; y0 = b.r->yaw; Bench c; c.at(8); c.r->steer = 1; c.go(0.9); c.r->brake = 1; c.go(0.7); std::printf("full bars at 8 m/s: lean %.0f deg, %.2f rad/s; then full brakes: lean %.0f deg\n", lean * 57.3, y0, c.r->lean * 57.3); check(lean > 0.4 && c.r->lean < lean * 0.85, "braking takes from the turning grip"); }
  // the camera: an avenue of crowns that hang into the far view, then an overpass
  { Bench b; b.watts = 140; for (double z = 150; z < 900; z += 11) for (double x : {-2.6, 2.6}) b.w.crowns.push_back({x, z, 2.8}); b.w.deckZ0 = 1100; b.w.deckZ1 = 1130; b.at(6); b.go(240); const auto& c = b.r->cam; std::printf("camera, made-up avenue and overpass: %.1f changes a minute, inside something %.2f s of 240, held close %.0f s, ends in view %d\n", c.changes / 4.0, c.insideS, c.blockedS, c.view); check(c.insideS == 0 && c.changes <= 12 && c.blockedS > 30 && c.view == 2, "the camera"); }
}

// ---- a real city, streamed round the rider
struct Town {
  std::string root = ENGINE_REPO, id; CityData cd; TilePrep tp; ride::RideGraph rides, map; game::MapGraphFiler filer; std::unique_ptr<ride::CityFreeWorld> world; std::set<std::pair<int, int>> have, in; int cx = 1 << 30, cz = 0;
  std::unique_ptr<ride::Navigator> nav; std::unique_ptr<ride::RiderFrame> frame; std::unique_ptr<sim::Signals> signals; std::unique_ptr<sim::Traffic> traffic; std::unique_ptr<sim::Crowd> crowd; std::unique_ptr<game::GameLoop> loop; std::unique_ptr<ride::FreeRider> rider;
  double streamMs = 0; double watts = 160;
  Town(const std::string& c, int level = 2) : id(c) {
    tp.install(cd, root, id); cd.setup(root, id); cd.forgets = true; const std::string dir = root + "/public/cities/" + id + "/v3"; rides = ride::loadRide(dir);
    if (cd.proj) ride::liftRideWalks(rides, ride::modelWalkSpecs(regionField(cd.regions, cd.regionId, "modelWalks")), *cd.proj);
    for (auto& t : cd.index["tiles"].a) have.insert({(int)t["tx"].n, (int)t["ty"].n});
    world.reset(new ride::CityFreeWorld([this](double x, double z) { return cd.heightAt(x, z); }));
    ride::Position at{(ride::Id)cd.index["start"]["edgeId"].n, cd.index["start"]["s"].n, false}; if (!rides.edgeIdx.count(at.edgeId)) at = {rides.edgeList[rides.edgeList.size() / 2].id, 0, false};
    nav.reset(new ride::Navigator(rides, at, ride::rideExitsOf)); nav->fast = false; frame.reset(new ride::RiderFrame(rides, *nav)); stream(nav->at());
    signals.reset(new sim::Signals(map, [](ride::Id i) { return i % 3 == 0; })); sim::TrafficOptions o; o.signals = signals.get(); o.twoWheelers = cd.regionId == "paris" ? sim::SHARES_PARIS : sim::SHARES_SF;
    traffic.reset(new sim::Traffic(map, level == 0 ? sim::TRAFFIC_none : level == 1 ? sim::TRAFFIC_some : level == 2 ? sim::TRAFFIC_busy : sim::TRAFFIC_dense, o)); crowd.reset(new sim::Crowd(map, sim::CROWD_some));
    game::World w; w.edgesNear = [this](double x, double z) { std::vector<const ride::RideEdge*> out; const auto [a, b] = cd.tileOf(x, z); for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { auto it = cd.edgesIn.find(tileKeyStr(a + dx, b + dz)); if (it != cd.edgesIn.end()) for (const PackedEdge& e : it->second) if (const ride::RideEdge* g = map.findEdge((ride::Id)e.id)) out.push_back(g); } return out; };
    w.heightAt = [this](double x, double z) { return cd.heightAt(x, z); }; w.power = [this]() -> std::optional<double> { return watts; };
    loop.reset(new game::GameLoop(rides, map, *nav, *frame, *traffic, *crowd, w)); rider.reset(new ride::FreeRider(*nav, rides, *frame, *world)); if (!std::getenv("FR_RAIL")) game::attachFree(*loop, *rider);   // (FR_RAIL=1: the rail rider in the same city, to compare)
    loop->bumped = [this](const game::Bump& b) { if (LOG) std::printf("  %7.1f bump %s at %.0f,%.0f v %.1f\n", loop->simT, b.what.c_str(), loop->out.at.x, loop->out.at.z, rider->v); };
  }
  void stream(Point p, int R = 1) {
    const auto [a, b] = cd.tileOf(p.x, p.z); if (a == cx && b == cz) return; cx = a; cz = b; const double t0 = msNow(); std::vector<std::pair<int, int>> want;
    for (int dz = -R; dz <= R; dz++) for (int dx = -R; dx <= R; dx++) if (have.count({a + dx, b + dz}) && !in.count({a + dx, b + dz})) want.push_back({a + dx, b + dz});
    for (auto& lt : cd.readSome(want, 1)) { in.insert({lt.x, lt.z}); if (!lt.present) continue; auto ft = ride::makeFreeTile(lt.t); if (ft->key.empty()) ft->key = tileKeyStr(lt.tx, lt.ty); game::addTileEdges(map, lt.t); const std::string k = ft->key; filer.fileTileEdges(k, lt.t.edges); cd.ingestOne(CityData::slimCopy(lt.t), lt.tx, lt.ty, lt.x, lt.z, false); world->add(std::move(ft)); }
    for (auto it = in.begin(); it != in.end();) if (std::max(std::abs(it->first - a), std::abs(it->second - b)) > R + 1) { const std::string k = tileKeyStr(it->first, it->second); cd.forget(k); filer.unfileTileEdges(k); world->forget(k); it = in.erase(it); } else ++it;
    if (traffic) { std::unordered_set<ride::Id> busy; traffic->edgesInUse(busy); crowd->edgesInUse(busy); filer.prune(map, busy, [this](const std::unordered_set<ride::Id>& ids) { crowd->forgetEdges(ids); traffic->forgetEdges(ids); }); }
    streamMs += msNow() - t0;
  }
  // what is watched, every step
  bool wasHeld = false; double lastV = 0, insideWas = 0, wallWas = 0, insideAt = 0, dist = 0, still = 0, stillMost = 0, wallS = 0, held = 0, riderMs = 0, offS = 0; long steps = 0, nan = 0; Point stillAt, anchor; std::map<std::string, double> stillWhy;
  const ride::FrameOut& step(double dt = 0.05) {
    stream(rider->seated && loop->freeStep ? Point{rider->x, rider->z} : nav->at()); const auto& o = loop->step(dt); riderMs += loop->profMs[0]; steps++; if (!std::isfinite(o.at.x + o.at.z + o.groundY + o.heading + o.eye.y + o.pitch + o.bob)) nan++;
    if (LOG && rider->cam.insideS > insideWas) { if (insideWas == 0 || rider->cam.insideS - insideAt > 1) { insideAt = rider->cam.insideS; std::printf("  %7.1f camera inside at %.1f,%.1f,%.1f (rider %.1f,%.1f,%.1f) terrain %.1f\n", loop->simT, o.eye.x, o.eye.y, o.eye.z, o.at.x, o.groundY, o.at.z, cd.heightAt(o.eye.x, o.eye.z)); } insideWas = rider->cam.insideS; }
    if (!loop->holdWhy.empty() && !wasHeld && LOG) std::printf("  %7.1f held: %s, from %.1f m/s\n", loop->simT, loop->holdWhy.c_str(), lastV); wasHeld = !loop->holdWhy.empty(); lastV = o.state.speed;
    dist += o.state.speed * dt; if (!loop->holdWhy.empty()) held += dt; if (std::hypot(o.at.x - anchor.x, o.at.z - anchor.z) < 2) { still += dt; if (still > stillMost) { stillMost = still; stillAt = o.at; } } else { still = 0; anchor = o.at; }   // (within 2 m of one place, whatever the speed says)
    if (world->solid(rider->x, rider->z, rider->y)) { if (LOG && wallS == wallWas) std::printf("  %7.1f IN A WALL at %.1f,%.1f,%.1f mode %d v %.1f air %d\n", loop->simT, rider->x, rider->y, rider->z, (int)rider->mode, rider->v, rider->air); wallS += dt; } else wallWas = wallS;
    if (!rider->person()) { const auto s = nav->smoothed(); if (std::hypot(s.point.x - o.at.x, s.point.z - o.at.z) > 4) offS += dt; }
    return o;
  }
  void say(const char* what) {
    const auto& s = rider->stats; const auto& c = rider->cam; std::printf("%s %s: %.0f min, %.1f km, still at most %.0f s (%.0f,%.0f), held %.0f s, in walls %.2f s, off its line %.0f s; hits %ld falls %ld backs %ld searches %ld (none %ld) walks %ld seats %ld reverts %ld put back %ld; bumps %ld; camera %.1f changes/min, inside %.2f s, held closer %.0f %%; rider %.3f ms a frame, streaming %.1f s; %zu tiles %zu cars %zu people\n",
      what, id.c_str(), loop->simT / 60, dist / 1000, stillMost, stillAt.x, stillAt.z, held, wallS, offS, s.hits, s.falls, s.backs, s.searches, s.notFound, s.walks, s.seats, s.reverts, s.rescues, loop->stats.collisions, c.changes / (loop->simT / 60), c.insideS, 100 * c.blockedS / loop->simT, riderMs / std::max(1L, steps), streamMs / 1000, world->held(), traffic->all().size(), crowd->all().size());
  }
  void jump(uint32_t seed) { std::mt19937 g(seed); for (int i = 0; i < 1000; i++) { const auto& e = rides.edgeList[g() % rides.edgeList.size()]; if (e.foot || e.length < 60 || std::hypot(e.points[0].x, e.points[0].z) > 4000) continue; nav->placeAt({e.id, 5, false}); stream(nav->at()); return; } }
};
static int rideTest(const std::string& city, double minutes, int seed) {
  Town c(city); if (seed) c.jump(seed); if (LOG) c.rider->note = [&](const char* w) { const auto& r = *c.rider; const auto& e = c.nav->edge(); const auto s = c.nav->smoothed(); std::printf("  %7.1f %s at %.1f,%.1f,%.1f h %.2f v %.2f | %s %s w %.1f %s%s%s line %.1f,%.1f h %.2f | street %d solid %d\n", c.loop->simT, w, r.x, r.y, r.z, r.heading, r.v, e.kind.c_str(), e.name.c_str(), e.width, e.bridge ? "bridge " : "", e.tunnel ? "tunnel " : "", e.passage ? "passage" : "", s.point.x - r.x, s.point.z - r.z, s.heading, c.world->street(r.x, r.z, r.y), c.world->solid(r.x, r.z, r.y)); }; const int n = (int)(minutes * 60 / 0.05); double next = 300; for (int i = 0; i < n; i++) { c.step(); if (LOG && c.loop->simT > next) { next += 300; std::printf("  %.0f s, %.1f km at %.0f,%.0f %s mode %d v %.1f\n", c.loop->simT, c.dist / 1000, c.rider->x, c.rider->z, c.nav->edge().name.c_str(), (int)c.rider->mode, c.rider->v); } }
  c.say("hands-off"); check(c.nan == 0, "finite"); check(c.stillMost <= 60, "never still over 60 s"); check(c.wallS == 0, "never inside a wall"); check(c.dist > minutes * 60 * 2, "it gets on"); check(c.rider->cam.insideS == 0, "the camera is never inside anything"); return bad;
}
static void logTo(Town& c) { if (LOG) c.rider->note = [&c](const char* w) { const auto& r = *c.rider; std::printf("  %7.1f %s at %.1f,%.1f,%.1f v %.2f | %s\n", c.loop->simT, w, r.x, r.y, r.z, r.v, c.nav->edge().name.c_str()); }; }
/** a hand on the bars every half minute or so: into walls, off kerbs, over the pavement, backwards; how soon the bike is on its line again by itself */
static int personTest(const std::string& city, double minutes, int seed) {
  Town c(city); if (seed) c.jump(seed); logTo(c); std::mt19937 g(seed + 5); auto rnd = [&](double a, double b) { return a + (b - a) * (g() % 10007) / 10006.0; };
  bool deep = false; int bursts = 0, lost = 0; double worst = 0, sum = 0, farthest = 0, sunk = 0, underT = 0; const double end = minutes * 60;
  while (c.loop->simT < end) {
    for (double t = 0, n = rnd(8, 25); t < n; t += 0.05) c.step();
    const double hold = rnd(1, 8), dir = rnd(-1, 1), brake = rnd(0, 1) < 0.2 ? rnd(0.2, 1) : 0; const bool hop = rnd(0, 1) < 0.3; bursts++;
    for (double t = 0; t < hold; t += 0.05) { c.rider->steer = dir + 0.3 * std::sin(t * 3); c.rider->brake = brake; c.rider->hop = hop && std::fmod(t, 1.5) < 0.4; c.step(); }
    c.rider->steer = c.rider->brake = 0; c.rider->hop = false; const Point from{c.rider->x, c.rider->z}; double t = 0;
    for (; t < 120; t += 0.05) { c.step(); const auto s = c.nav->smoothed(); const double off = std::hypot(s.point.x - c.rider->x, s.point.z - c.rider->z); farthest = std::max(farthest, off); if (LOG && !deep && sunk > 0.5) { deep = true; std::printf("  %7.1f under the ground at %.1f,%.1f,%.1f mode %d terrain %.1f\n", c.loop->simT, c.rider->x, c.rider->y, c.rider->z, (int)c.rider->mode, c.cd.heightAt(c.rider->x, c.rider->z)); } { const bool u = c.cd.heightAt(c.rider->x, c.rider->z) - c.rider->y - (c.world->ground(c.rider->x, c.rider->z, c.rider->y).ok ? 99 : 0) > 1.5; underT = u ? underT + 0.05 : 0; sunk = std::max(sunk, underT); } if (!c.rider->person() && c.rider->mode == ride::FreeRider::Follow && off < 2) break; }
    worst = std::max(worst, t); sum += t; if (t >= 120) { lost++; if (LOG) std::printf("  lost at %.0f,%.0f from %.0f,%.0f\n", c.rider->x, c.rider->z, from.x, from.z); }
  }
  c.say("a hand on the bars"); std::printf("  %d bursts of 1-8 s: on its line again after %.1f s (mean), %.1f s (worst; 2.5 s of it is the wait), up to %.0f m off\n", bursts, sum / bursts, worst, farthest);
  check(c.nan == 0, "finite"); check(lost == 0 && worst < 60, "it always finds back"); check(c.wallS == 0, "never inside a wall"); check(sunk <= 0.5, "never under the ground over half a second"); check(c.stillMost <= 60, "never still over 60 s"); check(c.rider->cam.insideS == 0, "the camera is never inside anything"); return bad;
}
/** over a bridge and under it, and along the avenue with the most crowns: the right level all along, and the camera's views */
static int bridgeTest(const std::string& city) {
  Town c(city, 1); logTo(c); const auto& E = c.rides.edgeList; auto hy = [](const ride::RideEdge& e, double s) { std::vector<ProfPt> p; for (auto& q : e.points) p.push_back({q.x, q.z}); return profileAt(p, &e.heights, s).y; };
  struct X { const ride::RideEdge *up, *low; double su, sl, yu, yl; }; std::vector<X> xs; std::unordered_map<int64_t, std::vector<std::pair<const ride::RideEdge*, double>>> cells; auto key = [](double x, double z) { return ((int64_t)std::floor(x / 6) << 32) ^ (uint32_t)(int)std::floor(z / 6); };
  for (auto& e : E) if (!e.foot && !e.bridge && e.hasHeights && e.length > 60) for (double s = 0; s < e.length; s += 3) { const Point p = ride::pointAlong(e.points, s); cells[key(p.x, p.z)].push_back({&e, s}); }
  for (auto& e : E) if (!e.foot && e.bridge && e.hasHeights && e.length > 25) { bool got = false; for (double s = 8; s < e.length - 8 && !got; s += 3) { const Point p = ride::pointAlong(e.points, s); auto it = cells.find(key(p.x, p.z)); if (it != cells.end()) for (auto& q : it->second) { const double yu = hy(e, s), yl = hy(*q.first, q.second); if (yu - yl > 4.5 && yu - yl < 12 && q.second > 30 && q.second < q.first->length - 20) { xs.push_back({&e, q.first, s, q.second, yu, yl}); got = true; break; } } } }
  int right = 0, rode = 0; const int each = std::max(1, (int)xs.size() / 6);
  for (size_t i = 0; i < xs.size(); i += each) for (int under = 0; under < 2; under++) {
    const X& q = xs[i]; const auto* e = under ? q.low : q.up; const double s = under ? q.sl : q.su, y = under ? q.yl : q.yu; const Point at = ride::pointAlong(e->points, s); const double t0 = c.loop->simT;
    c.nav->placeAt({e->id, std::max(1.0, s - 45), false}); c.frame->clearRoute(); c.stream(c.nav->at()); double near = 1e9, ry = 0; const long sw = c.rider->cam.changes; for (int k = 0; k < 20 * 25; k++) { if (k > 60 && k < 100) c.rider->steer = 0.2 * std::sin(k * 0.3); else c.rider->steer = 0; const auto& o = c.step(); if (std::getenv("FR_TRACE") && k % 20 == 0 && k < 300) std::printf("    %.0f,%.0f y %.1f street %.1f T %.1f v %.1f mode %d e%lld %s\n", o.at.x, o.at.z, o.groundY, c.nav->elevation().y, c.cd.heightAt(o.at.x, o.at.z), c.rider->v, (int)c.rider->mode, (long long)c.nav->edge().id, c.nav->edge().bridge ? "bridge" : ""); const double d = std::hypot(o.at.x - at.x, o.at.z - at.z); if (d < near) { near = d; ry = o.groundY; } }
    rode++; const bool ok = near > 12 || std::fabs(ry - y) < 1.5; right += ok; if (LOG || !ok) std::printf("  %s %s (%.0f,%.0f): passed at %.1f m, height %.1f, meant %.1f, %ld changes of view, %.0f s\n", under ? "under" : "over", e->name.c_str(), at.x, at.z, near, ry, y, c.rider->cam.changes - sw, c.loop->simT - t0);
  }
  std::printf("%s bridges: %d of %d passed at their own level (%zu places where a street passes over another)\n", city.c_str(), right, rode, xs.size()); check(rode >= 2 && right == rode, "over it and under it");
  const ride::RideEdge* best = nullptr; int most = 0; std::map<std::string, std::pair<double, const ride::RideEdge*>> by; for (auto& e : E) if (!e.foot && !e.name.empty() && (e.name.rfind("Avenue", 0) == 0 || e.name.rfind("Boulevard", 0) == 0 || e.name.find("Park") != std::string::npos || e.name == "The Embarcadero" || e.name == "Dolores Street") && std::hypot(e.points[0].x, e.points[0].z) < 4500) { auto& q = by[e.name]; q.first += e.length; if (!q.second || e.length > q.second->length) q.second = &e; }
  for (auto& q : by) { if (q.second.first < 700) continue; const Point p = ride::pointAlong(q.second.second->points, q.second.second->length / 2); int n = 0; const auto [a, b] = c.cd.tileOf(p.x, p.z); if (!c.have.count({a, b}) || (by.size() > 40 && std::hash<std::string>{}(q.first) % (by.size() / 20))) continue; for (auto& lt : c.cd.readSome({{a, b}}, 1)) if (lt.present) { auto f = ride::makeFreeTile(lt.t); for (auto& w : f->crowns) n += std::hypot(w.x - p.x, w.z - p.z) < 80; } if (n > most) { most = n; best = q.second.second; } }
  if (best) { const auto& k = c.rider->cam; const long sw = k.changes; const double in = k.insideS, cl = k.blockedS, t0 = c.loop->simT; c.nav->placeAt({best->id, 2, false}); c.stream(c.nav->at()); for (int i = 0; i < 20 * 240; i++) c.step(); const double m = (c.loop->simT - t0) / 60; std::printf("%s, %d crowns within 80 m, %.0f min: %.1f changes of view a minute, held closer %.0f %%, inside something %.2f s\n", best->name.c_str(), most, m, (k.changes - sw) / m, 100 * (k.blockedS - cl) / (m * 60), k.insideS - in); check((k.changes - sw) / m <= 5, "few changes of view on the avenue"); }
  check(c.rider->cam.insideS == 0, "the camera is never inside anything"); check(c.wallS == 0, "never inside a wall"); return bad;
}
/** a tour from its first stop to its last, guided as engine/app/tours.cpp guides it */
static int tourTest(const std::string& city, int which) {
  const auto& all = game::toursFor(city).tours; std::vector<const game::Tour*> by; for (auto& t : all) by.push_back(&t); std::sort(by.begin(), by.end(), [](auto* a, auto* b) { return a->stats.km < b->stats.km; }); if (which >= (int)by.size()) { std::printf("%zu tours\n", by.size()); return 0; }
  const game::Tour& t = *by[(size_t)which]; Town c(city); logTo(c); game::TourGuide guide(t, [&](double la, double lo) { const auto p = c.cd.proj->toLocal({la, lo}); return game::TourPt{p.x, p.z}; }); const auto s0 = guide.stops[0]; const auto on = ride::nearestOnGraph(c.rides, {s0.x, s0.z}); c.nav->placeAt({on->edgeId, on->s, false}); c.frame->clearRoute();
  auto aim = [&] { auto* q = guide.target(); c.frame->tourMode = c.frame->guided = q != nullptr; c.frame->deliveryRouted = false; if (!q) { c.frame->clearRoute(); return; } c.frame->destination = Point{q->x, q->z}; c.frame->tour.reset(); c.frame->replan(); }; aim();
  int reached = 0, passed = 0; double none = 0, nearest = 1e18, nearAt = 0; const double most = 3600 * 4;
  while (!guide.done() && c.loop->simT < most) {
    c.step(); auto& r = c.frame->route; if (std::getenv("FR_TRACE") && std::fmod(c.loop->simT, std::getenv("FR_EVERY") ? std::atof(std::getenv("FR_EVERY")) : 20.0) < 0.05) std::printf("    %.1f: %.1f,%.1f,%.1f (street %.1f T %.1f) v %.1f mode %d left %.0f to %s | %s e%lld %s\n", c.loop->simT, c.rider->x, c.rider->y, c.rider->z, c.nav->elevation().y, c.cd.heightAt(c.rider->x, c.rider->z), c.rider->v, (int)c.rider->mode, r ? r->length : -1, guide.target() ? guide.target()->name.c_str() : "", c.nav->edge().name.c_str(), (long long)c.nav->edge().id, c.loop->holdWhy.c_str()); none = r ? 0 : none + 0.05; if (r && r->length < nearest - 20) { nearest = r->length; nearAt = c.loop->simT; } auto* q = guide.target(); if (q && (!c.frame->destination || c.frame->destination->x != q->x)) aim();
    if (none > 20 || c.loop->simT - nearAt > 900) { if (LOG) std::printf("  passed over %s\n", q ? q->name.c_str() : ""); guide.skip(); passed++; none = 0; nearest = 1e18; nearAt = c.loop->simT; aim(); continue; }
    for (auto& e : guide.update({c.loop->out.at.x, c.loop->out.at.z}, r ? std::optional<double>(r->length) : std::nullopt, r ? std::optional<game::TourPt>(game::TourPt{r->target.at.x, r->target.at.z}) : std::nullopt)) if (e.kind == game::GuideEvent::arrive) { reached++; passed += e.skipped; nearest = 1e18; nearAt = c.loop->simT; aim(); }
  }
  std::printf("tour %s (%.1f km): %d of %zu points reached, %d passed over\n", t.name.c_str(), t.stats.km, reached, guide.stops.size(), passed); c.say(" "); check(guide.done() && passed == 0, "the tour is finished"); check(c.stillMost <= 60, "never still over 60 s"); check(c.wallS == 0, "never inside a wall"); check(c.rider->cam.insideS == 0, "the camera is never inside anything"); return bad;
}
static int deliveryTest(const std::string& city, double minutes) {
  Town c(city); logTo(c); game::DeliveryGlue glue(c.cd.tiles, c.map, c.rides, c.cd.index, [&](double x, double z) { return c.cd.heightAt(x, z); }); game::DeliveryDriver drv(glue, game::DeliveryDriver::config(glue, c.cd.index, c.root, true, 12.0, true), 1); drv.attach(*c.loop);
  int tx = c.cx, tz = c.cz; while (c.loop->simT < minutes * 60 && drv.stats.deliveries < 2) { c.step(); if (tx != c.cx || tz != c.cz) { tx = c.cx; tz = c.cz; glue.refresh(); } }
  std::printf("deliveries: %ld offers, %ld picked up, %ld delivered, %ld spoiled\n", (long)drv.stats.offers, (long)drv.stats.pickups, (long)drv.stats.deliveries, (long)drv.stats.spoiled); c.say(" "); check(drv.stats.deliveries >= 1, "a delivery is finished"); check(c.stillMost <= 60, "never still over 60 s"); check(c.wallS == 0, "never inside a wall"); return bad;
}
/** everything, four processes at a time */
static int everything(const char* self) {
  const std::vector<std::vector<std::string>> jobs = {{"ride", "paris-centre", "30"}, {"ride", "san-francisco", "30"}, {"ride", "paris-centre", "30", "23"}, {"ride", "san-francisco", "30", "23"}, {"person", "paris-centre", "15", "3"}, {"person", "san-francisco", "15", "3"}, {"bridge", "paris-centre"}, {"bridge", "san-francisco"}, {"tour", "paris-centre", "0"}, {"tour", "san-francisco", "0"}, {"delivery", "paris-centre", "40"}, {"delivery", "san-francisco", "40"}};
  const double t0 = msNow(); std::map<pid_t, std::string> on; int failed = 0; size_t i = 0; std::fflush(stdout);
  while (i < jobs.size() || !on.empty()) {
    if (i < jobs.size() && on.size() < 2) { std::vector<char*> a{const_cast<char*>(self)}; std::string n; for (auto& s : jobs[i]) { a.push_back(const_cast<char*>(s.c_str())); n += s + " "; } a.push_back(nullptr); i++; const pid_t p = fork(); if (p == 0) { execv(self, a.data()); _exit(127); } on[p] = n; continue; }
    int st = 0; const pid_t p = wait(&st); if (p < 0) break; if (!WIFEXITED(st) || WEXITSTATUS(st)) { failed++; std::printf("FAILED: %s\n", on[p].c_str()); } on.erase(p);
  }
  std::printf("free rider: %d of %zu parts failed, %.0f s\n", failed + (bad > 0), jobs.size() + 1, (msNow() - t0) / 1000); return failed + bad;
}
/** every road tunnel and underpass (60 m and more of tunnel edges on end, or ONLY=names; MIN=metres): ridden through hands-off both ways from the street before it. On its own level, the camera in the bore with the rider in sight, out at the far end */
static int tunnelTest(const std::string& city) {
  Town c(city, 2); logTo(c); const char* only = std::getenv("ONLY"); const double least = std::getenv("MIN") ? std::atof(std::getenv("MIN")) : 60; std::set<ride::Id> done; struct Run { std::vector<std::pair<ride::Id, bool>> way; double len = 0; std::string name; }; std::vector<Run> runs;
  const auto under = [&](const ride::RideEdge& e) { return (e.tunnel || e.passage) && !e.foot && !e.noBike; };
  const auto straight = [&](ride::Id at, ride::Id from, bool wantUnder) -> const ride::RideEdge* { const ride::RideEdge* b = nullptr; double ba = 1.2; for (auto& x : ride::exits(c.rides, at, from)) { const auto& e = c.rides.edge(x.edgeId); if (e.foot || e.noBike || (wantUnder && !under(e))) continue; if (std::fabs(x.angle) < ba) { ba = std::fabs(x.angle); b = &e; } } return b; };
  for (auto& e : c.rides.edgeList) { if (!under(e) || done.count(e.id)) continue; Run r; std::deque<std::pair<ride::Id, bool>> way{{e.id, false}}; done.insert(e.id); r.len = e.length; r.name = e.name;
    for (int dir = 0; dir < 2; dir++) for (;;) { const auto q = dir ? way.front() : way.back(); const auto& x = c.rides.edge(q.first); const ride::Id at = (dir != 0) == q.second ? x.b : x.a; const auto* n = straight(at, q.first, true); if (!n || done.count(n->id)) break; done.insert(n->id); r.len += n->length; if (r.name.empty()) r.name = n->name; if (dir) way.push_front({n->id, n->a == at}); else way.push_back({n->id, n->b == at}); }
    r.way.assign(way.begin(), way.end()); if (r.len < least) continue; if (only) { std::stringstream in(only); std::string w; bool ok = false; while (std::getline(in, w, ',')) ok |= r.name.find(w) != std::string::npos; if (!ok) continue; } runs.push_back(r); }
  std::sort(runs.begin(), runs.end(), [](const Run& a, const Run& b) { return a.len > b.len; }); int good = 0, all = 0; const int most = std::getenv("MOST") ? std::atoi(std::getenv("MOST")) : 60; if ((int)runs.size() > most) std::printf("(%zu, the %d longest ridden)\n", runs.size(), most);
  for (size_t k = 0; k < runs.size() && (int)k < most; k++) for (int back = 0, direct = 0; back < 2; back++) { const Run& r = runs[k]; auto way = r.way; if (back) { std::reverse(way.begin(), way.end()); for (auto& q : way) q.second = !q.second; } std::set<ride::Id> in; for (auto& q : way) in.insert(q.first); const auto& e0 = c.rides.edge(way[0].first); const ride::Id door = way[0].second ? e0.b : e0.a;
      { bool wrong = false; for (auto& q : way) { const auto& e = c.rides.edge(q.first); wrong |= e.oneway && q.second != e.onewayBack; } if (wrong) continue; }
      const auto* pre = straight(door, e0.id, false); if (pre && !direct) { const bool rev = pre->a == door; const double s = std::max(1., pre->length - 35); c.nav->placeAt({pre->id, rev ? pre->length - s : s, rev}); } else c.nav->placeAt({e0.id, way[0].second ? e0.length - 1 : 1, way[0].second}); c.frame->clearRoute(); c.stream(c.nav->at());
      int inside = 0, out = 0, offLevel = 0, hidden = 0, high = 0, close = 0, eye = 0; double worst = 0, wx = 0, wz = 0, top = 0; const long l0 = c.rider->cam.lifts, f0 = c.rider->stats.falls, h0 = c.rider->stats.hits; const double in0 = c.rider->cam.insideS; std::set<ride::Id> seen; const double limit = r.len / 3.5 + 60; double t = 0;
      for (; t < limit; t += 1. / 30) { const auto& o = c.step(1. / 30); const auto id = c.nav->edge().id; if (in.count(id)) { seen.insert(id); inside++; const double hs = c.nav->elevation().y, d = std::fabs(c.rider->y - hs); if (d > .8) { static const bool tr = std::getenv("TRACE"); if (tr && offLevel % 5 == 0) { const ride::FreeGround g = c.world->ground(c.rider->x, c.rider->z, c.rider->y); std::printf("    %.1f,%.1f rider %.2f street %.2f (left %.1f of %.0f m) ground %.2f%s terrain %.2f air %d v %.1f\n", c.rider->x, c.rider->z, c.rider->y, hs, c.nav->position().s, c.nav->edge().length, g.ok ? g.y : -999., g.deck ? " deck" : "", c.cd.heightAt(c.rider->x, c.rider->z), (int)c.rider->air, c.rider->v); } offLevel++; if (d > worst) { worst = d; wx = c.rider->x; wz = c.rider->z; } } top = std::max(top, o.eye.y - c.rider->y); if (o.eye.y - c.rider->y > 4.4) high++; close += o.view < 2; eye += o.view == 0;
          bool hid = false; for (int q = 1; q < 10; q++) { const double u = q / 10.; if (c.world->blocks(o.eye.x + (c.rider->x - o.eye.x) * u, o.eye.y + (c.rider->y + 1.4 - o.eye.y) * u, o.eye.z + (c.rider->z - o.eye.z) * u)) hid = true; } hidden += hid; out = 0; } else if (inside && ++out > 90) break; }
      if (seen.empty() && !direct) { direct = 1; back--; continue; } const bool started = direct; direct = 0;   // (it took another street before the tunnel: set down at its mouth instead)
      const bool ok = seen.size() == in.size() && offLevel < 10 && hidden < inside * .03 && high == 0 && c.rider->cam.insideS - in0 < .3; all++; good += ok; const auto& m = c.rides.edge(way[way.size() / 2].first).points; const auto p = m[m.size() / 2];
      std::printf("  %s %-34s %s %4.0f m at %.0f,%.0f  %zu of %zu pieces; off its level %.1f s (%.1f m at %.0f,%.0f); eye up to %.1f m, over the roof %.1f s, close %d %%, own eyes %d %%, rider hidden %.1f s, in a wall %.1f s, lifted %ld; hits %ld falls %ld\n", ok ? started ? "ok*" : "ok " : "BAD", r.name.empty() ? "(no name)" : r.name.substr(0, 34).c_str(), back ? "back" : "out ", r.len, p.x, p.z, seen.size(), in.size(), offLevel / 30., worst, wx, wz, top, high / 30., inside ? close * 100 / inside : 0, inside ? eye * 100 / inside : 0, hidden / 30., c.rider->cam.insideS - in0, c.rider->cam.lifts - l0, c.rider->stats.hits - h0, c.rider->stats.falls - f0); }
  std::printf("%s tunnels: %d of %d rides good\n", city.c_str(), good, all); return good != all;
}
/** the streets of the ride graph that are stairs on the map (joined to a street beside them by the bake): metres of each that lie on steps with no carriageway or path there */
static int stairsTest(const std::string& city) {
  Town c(city, 1); struct S { float ax, az, bx, bz; bool steps; float half; }; std::unordered_map<int64_t, std::vector<S>> g; const auto key = [](double x, double z) { return ((int64_t)std::floor(x / 20) << 32) ^ (uint32_t)(int)std::floor(z / 20); };
  std::vector<std::pair<int, int>> all(c.have.begin(), c.have.end()); std::set<std::pair<long long, int>> seen; size_t stepEdges = 0; for (size_t a = 0; a < all.size(); a += 64) { std::vector<std::pair<int, int>> k(all.begin() + a, all.begin() + std::min(all.size(), a + 64)); for (auto& lt : c.cd.readSome(k)) if (lt.present) for (auto& e : lt.t.edges) { if (!seen.insert({(long long)e.id, (int)(e.points.empty() ? 0 : e.points[0])}).second) continue; const bool st = e.kind == "steps"; stepEdges += st;
        for (size_t q = 3; q < e.points.size(); q += 2) { const S s{(float)e.points[q - 3], (float)e.points[q - 2], (float)e.points[q - 1], (float)e.points[q], st, (float)std::max(1.2, e.width / 2)}; const int n = 1 + (int)(std::hypot(s.bx - s.ax, s.bz - s.az) / 10); std::set<int64_t> ks; for (int w = 0; w <= n; w++) for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) ks.insert(key(s.ax + (s.bx - s.ax) * w / n + dx * 6, s.az + (s.bz - s.az) * w / n + dz * 6)); for (int64_t w : ks) g[w].push_back(s); } } }
  int n = 0; double m = 0; std::string ids; for (auto& e : c.rides.edgeList) { if (e.foot || e.kind == "steps") continue; double on = 0, len = 0, rise = 0; double lo = 1e9, hi = -1e9; for (size_t i = 1; i < e.points.size(); i++) { const auto &p = e.points[i - 1], &q = e.points[i]; const double L = std::hypot(q.x - p.x, q.z - p.z); for (double d = 0.5; d < L; d += 1) { len++; const double x = p.x + (q.x - p.x) * d / L, z = p.z + (q.z - p.z) * d / L; bool st = false, road = false; auto it = g.find(key(x, z)); if (it != g.end()) for (const S& s : it->second) { const double dx = s.bx - s.ax, dz = s.bz - s.az, L2 = dx * dx + dz * dz, u = L2 > 0 ? std::clamp(((x - s.ax) * dx + (z - s.az) * dz) / L2, 0., 1.) : 0, D = std::hypot(x - s.ax - dx * u, z - s.az - dz * u); if (s.steps) st |= D < 1; else road |= D < s.half; } if (st && !road) { on++; if (e.hasHeights) { const double h = e.heights[i - 1] + (e.heights[i] - e.heights[i - 1]) * d / L; lo = std::min(lo, h); hi = std::max(hi, h); } } } }
    if (on >= 3) { n++; m += on; rise = hi - lo; std::printf("  %lld %s (%s) %.0f of %.0f m on stairs, rise %.1f, at %.0f,%.0f%s\n", (long long)e.id, e.name.c_str(), e.kind.c_str(), on, len, rise, e.points[e.points.size() / 2].x, e.points[e.points.size() / 2].z, e.noBike ? " noBike" : ""); } }
  std::printf("%s: %d streets of %zu run over stairs, %.0f m; %zu stairs on the map\n", city.c_str(), n, c.rides.edgeList.size(), m, stepEdges); return 0;
}
/** what lies at x,z: the raw ground, the ground as used, and every street of the tile and of the ride graph near */
static int pointTest(const std::string& city, int n, char** a) {
  Town c(city, 1); for (int i = 0; i < n; i++) { double x, z; if (std::sscanf(a[i], "%lf,%lf", &x, &z) != 2) continue; const ride::RideEdge* b = nullptr; double bd = 1e9, bs = 0; for (auto& e : c.rides.edgeList) { double s = 0; for (size_t k = 0; k < e.points.size(); k++) { if (k) s += std::hypot(e.points[k].x - e.points[k - 1].x, e.points[k].z - e.points[k - 1].z); const double d = std::hypot(e.points[k].x - x, e.points[k].z - z); if (d < bd) { bd = d; b = &e; bs = s; } } }
    c.nav->placeAt({b->id, std::clamp(bs, 1., b->length - 1), false}); c.stream(c.nav->at()); auto& T = *c.cd.terrain; std::printf("%.1f,%.1f raw %.2f used %.2f step %.1f\n", x, z, T.rawHeightAt(x, z), T.heightAt(x, z), T.stepAt(x, z));
    auto show = [&](const char* w, long long id, const std::string& nm, const std::string& k, double width, double walk, int flags, auto px, auto pz, auto ph, size_t m) { double d = 1e9, h = NAN; for (size_t q = 1; q < m; q++) { const double ax = px(q - 1), az = pz(q - 1), dx = px(q) - ax, dz = pz(q) - az, L2 = dx * dx + dz * dz, u = L2 > 0 ? std::clamp(((x - ax) * dx + (z - az) * dz) / L2, 0., 1.) : 0, e = std::hypot(x - ax - dx * u, z - az - dz * u); if (e < d) { d = e; h = ph(q - 1) + (ph(q) - ph(q - 1)) * u; } } if (d < 14) std::printf("  %s %lld %s (%s) %.1f m off, height %.2f, width %.1f walk %.1f flags %d\n", w, id, nm.c_str(), k.c_str(), d, h, width, walk, flags); };
    const double TS = c.cd.TILE; for (int tx = -1; tx <= 1; tx++) for (int tz = -1; tz <= 1; tz++) { std::vector<std::pair<int, int>> k = {{(int)std::floor(x / TS) + tx, (int)std::floor(z / TS) + tz}}; for (auto& lt : c.cd.readSome(k)) if (lt.present) for (auto& e : lt.t.edges) show("tile", (long long)e.id, e.name.value_or(""), e.kind, e.width, e.walk, e.bridge | e.tunnel << 1 | e.cut << 2 | e.ramp << 3 | e.foot << 4, [&](size_t q) { return e.points[2 * q]; }, [&](size_t q) { return e.points[2 * q + 1]; }, [&](size_t q) { return e.heights ? (*e.heights)[q] : NAN; }, e.points.size() / 2); }
    for (auto& e : c.rides.edgeList) if (!e.points.empty() && std::hypot(e.points[0].x - x, e.points[0].z - z) < 900) show("ride", (long long)e.id, e.name, e.kind, e.width, 0, e.bridge | e.tunnel << 1 | e.foot << 4, [&](size_t q) { return e.points[q].x; }, [&](size_t q) { return e.points[q].z; }, [&](size_t q) { return e.hasHeights ? e.heights[q] : NAN; }, e.points.size()); }
  return 0;
}
/** along the steepest piece of each named street, every metre: the street's own height, the terrain, what a wheel there rests on */
static int profileTest(const std::string& city, const std::string& names) {
  Town c(city, 1); std::stringstream in(names); std::string w; while (std::getline(in, w, ',')) { const ride::RideEdge* b = nullptr; double bg = 0; for (auto& e : c.rides.edgeList) { const double g = e.hasHeights && !e.foot && !e.bridge && e.length > 60 && e.name.rfind(w, 0) == 0 ? std::fabs(e.heights.back() - e.heights[0]) / e.length : 0; if (g > bg) { bg = g; b = &e; } } if (!b) continue;
    std::printf("%s: id %lld, %s, %.0f m, %zu points, tunnel %d passage %d, width %.1f\n", b->name.c_str(), (long long)b->id, b->kind.c_str(), b->length, b->points.size(), (int)b->tunnel, (int)b->passage, b->width); double s0 = 0, last = NAN;
    for (size_t i = 1; i < b->points.size(); i++) { const auto &p = b->points[i - 1], &q = b->points[i]; const double L = std::hypot(q.x - p.x, q.z - p.z); for (double d = 0; d < L; d += 1) { const double u = d / L, x = p.x + (q.x - p.x) * u, z = p.z + (q.z - p.z) * u, hs = b->heights[i - 1] + (b->heights[i] - b->heights[i - 1]) * u; if (std::fmod(s0 + d, 40) < 1) { c.nav->placeAt({b->id, std::min(s0 + d, b->length - 1), false}); c.stream(c.nav->at()); }
        const double T = c.cd.heightAt(x, z), nx = (q.z - p.z) / L * 2, nz = -(q.x - p.x) / L * 2; const auto g = c.rider->world.ground(x, z, hs); const bool jump = std::isfinite(last) && std::fabs(g.y - last) > .7; last = g.y;
        if (std::fabs(T - hs) > .35 || std::fabs(g.y - hs) > .35 || jump) std::printf("  %5.0f m %.1f,%.1f street %.2f terrain %.2f (2 m left %.2f right %.2f) rests on %.2f%s%s%s\n", s0 + d, x, z, hs, T, c.cd.heightAt(x - nx, z - nz), c.cd.heightAt(x + nx, z + nz), g.y, g.ok ? "" : " NOT OK", g.deck ? " deck" : "", jump ? "  JUMP" : ""); } s0 += L; } }
  return 0;
}
/** the steepest streets of the city, up and down at 160 W: both wheels on the ground, the bike's tilt the street's, the camera and its view clear, and it gets up them */
static int hillTest(const std::string& city) {
  Town c(city, 1); logTo(c); struct X { const ride::RideEdge* e; double g; }; std::vector<X> xs; std::set<std::string> names;
  for (auto& e : c.rides.edgeList) if (!e.foot && !e.bridge && !e.noBike && e.hasHeights && e.length > 60 && !e.name.empty()) xs.push_back({&e, (e.heights.back() - e.heights[0]) / e.length});
  std::sort(xs.begin(), xs.end(), [](const X& a, const X& b) { return std::fabs(a.g) > std::fabs(b.g); }); int n = 0; double tiltMost = 0, offMost = 0, lowMost = 9, upLeast = 99, downMost = 0, hidden = 0, all = 0;
  const char* only = std::getenv("ONLY");   // "Filbert,Hyde": the steepest piece of these streets
  const auto wanted = [&](const std::string& n) { std::stringstream in(only); std::string w; while (std::getline(in, w, ',')) if (n.rfind(w, 0) == 0) return true; return false; };
  for (const X& q : xs) { if (only && !wanted(q.e->name)) continue; if (!names.insert(q.e->name).second) continue; if (n++ >= 16) break; for (int down = 0; down < 2; down++) {
    const bool rev = (q.g < 0) != (down != 0); c.nav->placeAt({q.e->id, rev ? q.e->length - 2 : 2, rev}); c.frame->clearRoute(); c.stream(c.nav->at()); double tilt = 0, off = 0, low = 9, slow = 99, fast = 0; c.rider->cam.lifts = 0; int k = 0, hid = 0, on = 0, apart = 0;
    for (; k < 60 * 25; k++) { const auto& o = c.step(1. / 60); static const char* tr = std::getenv("TRACE"); if (tr && down && q.e->name.rfind(tr, 0) == 0 && k % 6 == 0) { const auto& r = *c.rider; const double hx = std::sin(r.heading) * .51, hz = std::cos(r.heading) * .51; const auto g = c.world->ground(r.x, r.z, r.y + .1); std::printf("    T %.1f %.1f,%.1f y %.2f F %.2f R %.2f air %d v %.1f mode %d | ground %.2f ok %d deck %d | terrain f %.2f r %.2f | nav %.2f edge %lld\n", k / 60., r.x, r.z, r.y, r.yF, r.yR, r.air, r.v, (int)r.mode, g.y, g.ok, g.deck, c.cd.heightAt(r.x + hx, r.z + hz), c.cd.heightAt(r.x - hx, r.z - hz), c.nav->elevation().y, (long long)c.nav->edge().id); }
      if (k < 180) continue; if (c.nav->edge().id != q.e->id) break; on++; const auto& r = *c.rider; const double fx = std::sin(r.heading) * .51, fz = std::cos(r.heading) * .51, yf = c.cd.heightAt(r.x + fx, r.z + fz), yb = c.cd.heightAt(r.x - fx, r.z - fz);
      tilt = std::max(tilt, std::fabs(o.pitch - std::atan2(yf - yb, 1.02))); const double hs = c.nav->elevation().y, err = std::min(std::fabs(r.y - (yf + yb) / 2), std::fabs(r.y - hs)); const bool level = std::fabs(hs - (yf + yb) / 2) > .6; apart += level;   // (a deck, a cut: its own height counts, not the ground's)
      if (LOG && !r.air && err > .3 && k % 6 == 0) std::printf("    %.2f s %.1f,%.1f y %.2f ground %.2f %.2f street %.2f, v %.1f mode %d\n", k / 60., r.x, r.z, r.y, yf, yb, hs, r.v, (int)r.mode);
      if (!r.air && !level) tilt = std::max(tilt, std::fabs(o.pitch - std::atan2(yf - yb, 1.02))); if (!r.air) off = std::max(off, err); if (!level) low = std::min(low, o.eye.y - c.cd.heightAt(o.eye.x, o.eye.z)); slow = std::min(slow, r.v); fast = std::max(fast, r.v);
      if (!level) for (int i = 1; i < 12; i++) { const double u = i / 12., x = o.eye.x + (o.at.x - o.eye.x) * u, z = o.eye.z + (o.at.z - o.eye.z) * u, y = o.eye.y + (o.groundY + 1.2 - o.eye.y) * u; if (y < c.cd.heightAt(x, z)) { hid++; break; } } }
    if (!on) { std::printf("  %-28s left it at once\n", q.e->name.c_str()); continue; } std::printf("  %-28s %s %3.0f %%  %4.1f s on it, %4.1f to %4.1f km/h, tilt off by %.1f deg, height by %.2f m, camera at least %.1f m up, rider hidden by the ground %d of %d, on a level of its own %d, camera lifted %ld\n", q.e->name.c_str(), down ? "down" : "up  ", std::fabs(q.g) * 100, on / 60., slow * 3.6, fast * 3.6, tilt * 57.3, off, low, hid, on, apart, c.rider->cam.lifts);
    tiltMost = std::max(tiltMost, tilt); offMost = std::max(offMost, off); lowMost = std::min(lowMost, low); hidden += hid; all += on; if (down) downMost = std::max(downMost, fast); else upLeast = std::min(upLeast, slow); } }
  std::printf("%s hills: slowest up %.1f km/h, fastest down %.1f\n", city.c_str(), upLeast * 3.6, downMost * 3.6); check(offMost < .12, "both wheels on the ground"); check(lowMost > .4, "the camera over the ground"); check(hidden < all * .01, "the ground does not hide the rider"); check(c.wallS == 0, "never inside a wall"); return bad;
}
int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IOLBF, 0);
  { const char* r = std::getenv("ENGINE_REPO"); tune::load(std::string(r ? r : "../..") + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream t; t << f.rdbuf(); o = t.str(); return true; }); }   // the numbers the game rides with, and TUNE_section_NAME=v
  const std::string what = argc > 1 ? argv[1] : ""; const std::string city = argc > 2 ? argv[2] : "paris-centre"; const double minutes = argc > 3 ? std::atof(argv[3]) : 30; const int seed = argc > 4 ? std::atoi(argv[4]) : 0;
  if (what == "body") { bodyTests(); return bad != 0; } if (what == "ride") return rideTest(city, minutes, seed) != 0;
  if (what == "person") return personTest(city, minutes, seed) != 0; if (what == "tunnels") return tunnelTest(city); if (what == "stairs") return stairsTest(city); if (what == "point") return pointTest(city, argc - 3, argv + 3); if (what == "profile") return profileTest(city, argv[3]); if (what == "hills") return hillTest(city) != 0; if (what == "bridge") return bridgeTest(city) != 0; if (what == "tour") return tourTest(city, argc > 3 ? std::atoi(argv[3]) : 0) != 0; if (what == "delivery") return deliveryTest(city, minutes) != 0;
  if (what.empty()) { bodyTests(); return everything(argv[0]) != 0; }
  return 1;
}
