// Runs geo::ride::RiderFrame (Navigator + Ride + planRoute + drawn point + chase camera) from the same seeded driver as port/golden/ride.ts and
// compares every step with the TS (golden: ride-run-<city>.jsonl). The driver below is the MIRROR of the one in golden/ride.ts.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo -Iport/geo/ride -Iport/tests port/tests/ride_run_test.cpp -o port/build/ride_run_test
//   port/build/ride_run_test cite-mini
#include <cstdio>
#include <map>
#include "compare.hpp"
#include "ride/ridebin.hpp"
#include "ride/frame.hpp"
#include "ride/model_walks.hpp"
#include "terrain_tweaks.hpp"

using namespace geo;
using namespace geo::ride;

// golden/ride.ts mulberry32 (integer ops only)
struct Mulberry {
  uint32_t a;
  explicit Mulberry(double seed) : a((uint32_t)toInt32(seed)) {}
  double operator()() {
    a = a + 0x6D2B79F5u;
    uint32_t t = a;
    t = (uint32_t)imul((double)(int32_t)(t ^ (t >> 15)), (double)(int32_t)(t | 1));
    t ^= t + (uint32_t)imul((double)(int32_t)(t ^ (t >> 7)), (double)(int32_t)(t | 61));
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};

static Json nzJ(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
static Json arrD(std::initializer_list<double> v) { Json a = Json::array(); for (double x : v) a.push(x); return a; }
static Json xz(Point p) { Json o = Json::object(); o.set("x", p.x); o.set("z", p.z); return o; }
static Json xyz(Vec3 p) { Json o = Json::object(); o.set("x", p.x); o.set("y", p.y); o.set("z", p.z); return o; }
static Json optId(const std::optional<Id>& v) { return v ? Json((double)*v) : Json(); }

int main(int argc, char** argv) {
  tune::apply({{"route.AGAINST_BIG", 1}, {"route.AGAINST_SMALL", 1}, {"navigate.GPS_WAY_KEPT", 0}, {"frame.AGAIN_COST", 1}});   // a guided ride keeps to one-way streets since commit cc11945e (24 December); the TypeScript did not: compared without that rule
  // likewise since commit e7ec85b7 the GPS's way is kept among a node's exits (Navigator::exitsAt, GPS_WAY_KEPT)
  // and since commit 0b35eba7 a street ridden round to again and again gets dearer (RiderFrame, AGAIN_COST)

  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  RideGraph g = loadRide("public/cities/" + city + "/v3");
  {  // game.ts:474-487 (golden/ride.ts mirrors it before the runs): the graph's foot walks near a model take its levels; a city with no modelWalks is untouched
    const Json index = Json::parse(readFile("public/cities/" + city + "/v3/index.json"));
    const Json regions = Json::parse(readFile("src/city/regions.json"));
    liftRideWalks(g, modelWalkSpecs(regionField(regions, index["region"].type == Json::Str ? index["region"].s : "", "modelWalks")), Projection({index["origin"]["lat"].n, index["origin"]["lon"].n}));
  }
  std::ifstream in("port/golden/out/ride-run-" + city + ".jsonl");
  if (!in) { std::printf("no golden for %s\n", city.c_str()); return 2; }
  const auto& edges = g.edgeList;
  const auto& nodes = g.nodeList;
  const Turn TURNS[3] = {Turn::Left, Turn::Straight, Turn::Right};
  std::string line;
  int bad = 0, steps = 0, runs = 0;
  double maxDiff = 0;
  std::map<std::string, double> cov;
  while (std::getline(in, line)) {
    const Json w = Json::parse(line);
    const std::string k = w["k"].s;
    if (k == "coverage") continue;
    if (k == "runend") continue;
    if (k != "run") { std::printf("unexpected line %s\n", k.c_str()); bad++; break; }
    runs++;
    const int seed = (int)w["seed"].n;
    const int STEPS = (int)w["steps"].n;
    const double DT = w["dt"].n;
    Mulberry rr(seed * 7919.0 + (double)city.size());
    const bool fast = seed % 2 == 0, gps = seed % 3 != 0, tourMode = seed % 2 == 1;
    const RideEdge* e0 = &edges[(size_t)std::floor(rr() * edges.size())];
    Position start{e0->id, rr() * e0->length, rr() < 0.5};
    auto pick = [&](const std::function<bool(const RideEdge&)>& f) {
      std::vector<const RideEdge*> c;
      for (const RideEdge& e : edges) if (f(e)) c.push_back(&e);
      if (c.empty()) return;
      e0 = c[(size_t)std::floor(rr() * c.size())];
      start = {e0->id, rr() * e0->length, rr() < 0.5};
    };
    auto deg = [&](Id id) { return g.findNode(id)->edges.size(); };
    if (seed % 5 == 0) {
      pick([&](const RideEdge& e) { return deg(e.a) == 1 || deg(e.b) == 1; });
      const bool toB = deg(e0->b) == 1;
      start = {e0->id, toB ? e0->length * 0.8 : e0->length * 0.2, !toB};
    } else if (seed % 5 == 1) pick([](const RideEdge& e) { return !e.ease.empty(); });
    else if (seed % 5 == 2) pick([](const RideEdge& e) { return e.lane.has_value(); });
    else if (seed % 5 == 3 && std::any_of(edges.begin(), edges.end(), [](const RideEdge& e) { return e.onModel; })) pick([](const RideEdge& e) { return e.onModel; });
    {
      Json o = Json::object();
      o.set("k", "run"); o.set("city", city); o.set("seed", seed); o.set("fast", fast); o.set("gps", gps); o.set("tourMode", tourMode);
      Json sp = Json::object(); sp.set("edgeId", (double)start.edgeId); sp.set("s", start.s); sp.set("reversed", start.reversed);
      o.set("start", sp);
      const double speedup = seed % 4 == 3 ? 2.5 : 1;
      o.set("speedup", speedup); o.set("dt", DT); o.set("steps", STEPS);
      Json ww = w; ww.o.erase(std::remove_if(ww.o.begin(), ww.o.end(), [](auto& kv) { return kv.first == "mtimes"; }), ww.o.end());
      const std::string d = jsonDiff(ww, o);
      if (!d.empty()) { std::printf("FAIL run header seed %d: %s\n", seed, d.c_str()); bad++; }
    }
    Navigator nav(g, start, rideExitsOf);
    nav.fast = fast;
    RiderFrame frame(g, nav);
    frame.ride.speedup = seed % 4 == 3 ? 2.5 : 1;
    frame.tourMode = tourMode;
    double pwr = 0; int holdLeft = 0;
    for (int i = 0; i < STEPS; i++) {
      const double now = i * DT * 1000;
      // ---- the driver (MIRROR of golden/ride.ts) ----
      if (i % 40 == 0) { const double a = rr(), b = rr(); pwr = a < 0.08 ? 0 : a < 0.12 ? -60 : 120 + b * 250; }
      const double u = rr();
      std::string did;
      if (u < 0.003) { const int kk = (int)std::floor(rr() * 3); nav.request(TURNS[kk]); frame.ownChoiceAt = nav.next().nodeId; did = "request"; }
      else if (u < 0.004) { nav.cycle(rr() < 0.5 ? -1 : 1); did = "cycle"; }
      else if (u < 0.0045) { nav.turnAround(); did = "turnAround"; }
      else if (u < 0.007) { nav.nudge((int)std::floor(rr() * 3) - 1); did = "nudge"; }
      else if (u < 0.009) { const double ww2 = rr(); nav.weaveTo(ww2 < 0.3 ? std::optional<double>() : std::optional<double>((rr() - 0.5) * 4)); did = "weave"; }
      else if (u < 0.01) { const double a = rr(), b = rr(); nav.fence(a < 0.5 ? std::optional<double>() : std::optional<double>(-1), b < 0.5 ? std::optional<double>() : std::optional<double>(1.5)); did = "fence"; }
      if (fast) {
        if (i % 25 == 0) { nav.hold((int)std::floor(rr() * 3) - 1); did += "+hold"; }
        if (rr() > 0.97) { nav.tap(rr() < 0.5 ? -1 : 1); did += "+tap"; }
      }
      if (gps && !frame.destination && !frame.tour) {
        const int n = 1 + (int)std::floor(rr() * 3);
        std::vector<Point> left;
        for (int q = 0; q < n; q++) { const Node& nd = nodes[(size_t)std::floor(rr() * nodes.size())]; left.push_back({nd.at.x, nd.at.z}); }
        frame.tour = RiderFrame::Tour{left, n};
        frame.nextWaypoint();
        frame.routedAt = now;
        did += "+goto";
      }
      const double lq = rr();
      std::optional<Leader> leader;
      if (lq < 0.03) { const double sp = 2 + rr() * 3; const double gp = rr() * 25; leader = Leader{sp, gp}; }
      if (holdLeft > 0) holdLeft--;
      else if (rr() < 0.004) holdLeft = 20 + (int)std::floor(rr() * 40);
      const bool hold = holdLeft > 0;
      const double wq = rr();
      FrameIn fin;
      fin.wall = wq < 0.001; fin.wallStill = rr() < 0.5;
      const Point c0 = nav.at();
      fin.dt = DT; fin.now = now; fin.power = pwr; fin.hold = hold; fin.leader = leader;
      fin.usualRoom = 7.5 - 4 * (0.5 + 0.5 * std::sin(0.05 * c0.x));
      fin.through = jsMax(0, std::sin(0.1 * c0.z)) * 0.5;
      if (std::sin(0.07 * c0.x) > 0.8) fin.vaultH = 3.2;
      fin.surfaceOf = [](double id) -> std::optional<std::string> { return std::fmod(id, 7) == 0 ? std::optional<std::string>("cobblestone") : std::fmod(id, 11) == 0 ? std::optional<std::string>("gravel") : std::nullopt; };
      fin.heightAt = [](double x, double z) { return 28 + 3 * std::sin(x * 0.02) + 2 * std::cos(z * 0.03); };
      const FrameOut f = frame.step(fin);
      const Junction j = nav.next();
      // ---- the dump, in the golden's shape ----
      Json o = Json::object();
      o.set("k", "step"); o.set("i", i); o.set("did", did);
      { Json x = Json::object(); x.set("pwr", pwr); x.set("hold", hold);
        if (leader) { Json l = Json::object(); l.set("speed", leader->speed); l.set("gap", leader->gap); x.set("leader", l); } else x.set("leader", Json());
        x.set("wall", [&] { Json a = Json::array(); a.push(fin.wall); a.push(fin.wallStill); return a; }());
        x.set("usualRoom", fin.usualRoom); x.set("through", fin.through); x.set("vaultH", nzJ(fin.vaultH)); o.set("in", x); }
      {
        Json n = Json::object();
        n.set("edgeId", (double)nav.position().edgeId); n.set("s", nav.position().s); n.set("reversed", nav.position().reversed);
        n.set("requested", turnName(nav.requested())); n.set("isCommitted", nav.isCommitted()); n.set("requestedEdge", optId(nav.requestedEdge()));
        n.set("travelled", nav.travelled); n.set("sideOffset", nav.sideOffset()); n.set("lastJunction", optId(nav.lastJunction())); n.set("turnedAroundAt", optId(nav.turnedAroundAt));
        n.set("at", xz(nav.at())); n.set("ridePoint", xz(nav.ridePoint())); n.set("heading", nav.heading());
        { const Elevation el = nav.elevation(); Json x = Json::object(); x.set("y", el.y); x.set("grade", el.grade); n.set("elevation", x); }
        n.set("mapEdge", nav.mapEdgeId()); n.set("preferShift", nav.preferShift());
        { const auto r = nav.room(); Json x = Json::object(); x.set("left", r.left); x.set("right", r.right); n.set("room", x); }
        Json nx = Json::object();
        nx.set("nodeId", (double)j.nodeId); nx.set("ahead", j.ahead); nx.set("deadEnd", j.deadEnd); nx.set("passThrough", j.passThrough);
        { std::vector<std::string> ts; for (int t = 0; t < 3; t++) if (j.turns & (1u << t)) ts.push_back(turnName((Turn)t)); std::sort(ts.begin(), ts.end());
          Json a = Json::array(); for (auto& s : ts) a.push(s); nx.set("turns", a); }
        { Json a = Json::array(); for (const Exit& x : j.exits) { Json t = Json::array(); t.push((double)x.edgeId); t.push(turnName(x.turn)); t.push(x.angle); a.push(t); } nx.set("exits", a); }
        { Json nm = Json::object(); bool have[3] = {false, false, false}; for (const Exit& x : j.exits) have[(int)x.turn] = true;
          for (int t = 0; t < 3; t++) if (have[t]) nm.set(turnName((Turn)t), j.names[t].empty() ? Json() : Json(j.names[t])); nx.set("names", nm); }
        n.set("next", nx);
        n.set("arc", nav.arcAheadView() ? 1 : 0); n.set("jog", nav.hasJog() ? 1 : 0);
        o.set("nav", n);
      }
      {
        Json x = Json::object();
        Json cr = Json::array(); for (Id c : f.crossed) cr.push((double)c); x.set("crossed", cr);
        x.set("walled", f.walled); x.set("speed", f.state.speed); x.set("grade", f.state.grade); x.set("braking", f.state.braking); x.set("coasting", f.state.coasting);
        x.set("working", f.state.working); x.set("crank", f.state.crank); x.set("reverse", f.state.reverse); x.set("limit", f.limit);
        x.set("at", xz(f.at)); x.set("heading", f.heading); x.set("lean", f.lean); x.set("groundY", f.groundY);
        { Json p = Json::object(); p.set("heading", f.pose.heading); p.set("lean", f.pose.lean); p.set("steer", f.pose.steer); x.set("pose", p); }
        x.set("eye", xyz(f.eye)); x.set("target", xyz(f.target));
        x.set("camHeading", f.camHeading); x.set("camBack", f.camBack); x.set("camHeight", f.camHeight); x.set("tuck", f.tuck);
        x.set("radius", nzJ(f.radius)); x.set("uTurning", f.uTurning);
        o.set("f", x);
      }
      o.set("dest", frame.destination ? xz(*frame.destination) : Json());
      if (frame.route) { Json r = Json::object(); r.set("len", frame.route->length); r.set("nodes", (double)frame.route->nodes.size()); r.set("turnRound", frame.route->turnRound); o.set("route", r); } else o.set("route", Json());
      // the golden line is read in lockstep
      if (!std::getline(in, line)) { std::printf("golden ended early\n"); bad++; break; }
      const Json want = Json::parse(line);
      if (want["k"].s != "step") { std::printf("FAIL seed %d step %d: golden line is %s\n", seed, i, want["k"].s.c_str()); bad++; break; }
      const std::string d = jsonDiff(want, o);
      steps++;
      if (!d.empty()) { if (bad++ < 5) std::printf("FAIL seed %d step %d: %s\n", seed, i, d.c_str()); if (bad >= 5) break; }
    }
    cov["replans"] += frame.replans; cov["arrivals"] += frame.arrivals; cov["uTurns"] += frame.uTurns; cov["walls"] += frame.walls;
    if (bad >= 5) break;
  }
  (void)maxDiff;
  std::printf("ride_run %s: %d runs, %d steps compared; replans=%.0f arrivals=%.0f uTurns=%.0f walls=%.0f\n", city.c_str(), runs, steps, cov["replans"], cov["arrivals"], cov["uTurns"], cov["walls"]);
  std::printf("%s (%d mismatches)\n", bad ? "FAIL" : "PASS", bad);
  return bad ? 1 : 0;
}
