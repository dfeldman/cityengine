// Compares geo::sim::Traffic (+ Signals) with the TS (golden: runtime/golden/sim-traffic.ts) step by step: every step's summary (counts, collisions, the rider's leader / wall /
// alongside / weave answers, sums over all vehicles) and, every `every` steps, every vehicle's full state. The driver below is the MIRROR of the golden's.
//   npx vite-node runtime/golden/sim-traffic.ts -- cities=cite-mini,sf-mini seeds=2 steps=3000
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/tests runtime/tests/sim_traffic_test.cpp -o runtime/build/sim_traffic_test
//   runtime/build/sim_traffic_test cite-mini 1
#include <cstdio>
#include "compare.hpp"
#include "ride/ridebin.hpp"
#include "sim/traffic.hpp"
#include "sim/crowd.hpp"
#include "parking.hpp"

using namespace geo;
using namespace geo::sim;

static Json nzD(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
static Json arr(std::initializer_list<double> v) { Json a = Json::array(); for (double x : v) a.push(x); return a; }
static Json turnJ(const char* s) { return Json(s); }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const int seed = argc > 2 ? std::atoi(argv[2]) : 1;
  RideGraph g = ride::loadRide("public/cities/" + city + "/v3");
  std::ifstream in("runtime/golden/out/sim-traffic-" + city + "-" + std::to_string(seed) + ".jsonl");
  if (!in) { std::printf("no golden for %s %d\n", city.c_str(), seed); return 2; }
  std::string line;
  std::getline(in, line);
  const Json meta = Json::parse(line);
  const double DT = meta["dt"].n;
  const int STEPS = (int)meta["steps"].n;

  // ---- MIRROR of golden/sim-traffic.ts
  Mulberry R((double)seed * 7919);
  std::vector<const RideEdge*> edges;
  for (const RideEdge& e : g.edgeList) edges.push_back(&e);
  Signals signals(g, [](Id id) { return std::fmod((double)id, 3.0) == 0; });
  TrafficOptions opt;
  opt.signals = &signals;
  opt.carFree = [](const RideEdge& e) { return std::fmod((double)e.id, 53.0) == 0; };
  opt.closed = [](const RideEdge& e) { return std::fmod((double)e.id, 61.0) == 7; };
  opt.edgeFactor = [](const RideEdge& e) { return std::fmod((double)e.id, 7.0) == 0 ? 0.5 : 1.0; };
  opt.twoWheelers = SHARES_FEW;
  Traffic traffic(g, TRAFFIC_dense, opt);
  Crowd crowd(g, CROWD_busy); crowd.G.runSpread = 0;   // (the old game's paces, to compare with it)
  std::vector<const RideEdge*> cand;
  for (const RideEdge* e : edges) if (drives(*e) && e->length >= 60) cand.push_back(e);
  const RideEdge* rEdge = cand[(size_t)std::floor(R() * (double)cand.size())];
  int rDir = 1;
  double rs = 10;
  struct Plan { Turn turn; Id edgeId; };
  auto plan = [&]() -> std::optional<Plan> {
    const Id node = rDir > 0 ? rEdge->b : rEdge->a;
    auto xs = ride::exits(g, node, rEdge->id);
    if (xs.empty()) return std::nullopt;
    const Exit& x = xs[(size_t)std::floor(R() * (double)xs.size())];
    return Plan{x.turn, x.edgeId};
  };
  auto rplan = plan();
  // MIRROR of golden stallsFor
  auto stallsFor = [&](const std::vector<const RideEdge*>& nearE, Point at) {
    std::vector<Stall> out;
    for (const RideEdge* e : nearE) {
      if (e->length < 5) continue;
      const int n = (int)std::floor(e->length / 6);
      for (int i = 0; i < n; i++) {
        const Point a = pointAlong(e->points, i * 6 + 3), b = pointAlong(e->points, i * 6 + 4);
        const double h = std::atan2(b.x - a.x, b.z - a.z);
        const bool kerb = i % 11 != 5; const double off = kerb ? 3.2 : 0.5;
        const double x = a.x + std::cos(h) * off, z = a.z - std::sin(h) * off;
        if (jsHypot({x - at.x, z - at.z}) >= 80) continue;
        Stall s; s.x = x; s.z = z; s.heading = kerb ? h : h + 1.5707963267948966; s.id = e->id * 1000.0 + i; if (i % 13 == 7) s.y = 5; s.kerb = kerb;
        out.push_back(s);
      }
    }
    return out;
  };
  int bad = 0, steps = 0, vchecks = 0;
  auto check = [&](const Json& want, const Json& got, const std::string& what) {
    const std::string d = jsonDiff(want, got);
    if (!d.empty() && bad++ < 8) std::printf("FAIL %s: %s\n", what.c_str(), d.c_str());
  };
  for (int step = 0; step < STEPS; step++) {
    const bool stand = step % 600 >= 500;
    const double speed = stand ? 0 : 5;
    if (!stand) {
      rs += rDir * speed * DT;
      const double over = rDir > 0 ? rs - rEdge->length : -rs;
      if (over > 0) {
        if (rplan) {
          const RideEdge* n = &g.edge(rplan->edgeId);
          const Id node = rDir > 0 ? rEdge->b : rEdge->a;
          rDir = n->a == node ? 1 : -1;
          rEdge = n;
          rs = rDir > 0 ? over : n->length - over;
        } else { rDir = -rDir; rs = rDir > 0 ? 0 : rEdge->length; }
        rplan = plan();
      }
    }
    const Point c0 = pointAlong(rEdge->points, jsMax(0, jsMin(rEdge->length, rs)));
    const Point c1 = pointAlong(rEdge->points, jsMax(0, jsMin(rEdge->length, rs + rDir * 1.5)));
    double h = std::atan2(c1.x - c0.x, c1.z - c0.z);
    if (!(std::fabs(c1.x - c0.x) + std::fabs(c1.z - c0.z) > 1e-6)) h = 0;
    const Point at{c0.x + std::cos(h) * 1.5, c0.z - std::sin(h) * 1.5};
    RiderNow rider;
    rider.at = at; rider.heading = h; rider.speed = speed; rider.edgeId = rEdge->id; rider.s = rs; rider.dir = rDir;
    rider.grade = std::fmod((double)rEdge->id, 5.0) == 0 ? -0.06 : 0;
    rider.box = boxOf(at.x, at.z, h, SIZE_bike);
    if (rplan) rider.turn = rplan->turn;
    std::vector<const RideEdge*> near;
    for (const RideEdge* e : edges) if (distance(e->points[0], at) < 400 || distance(e->points.back(), at) < 400) near.push_back(e);
    auto hits = traffic.update(DT, &rider, at, near);
    crowd.update(DT, at, near, traffic.footprints());
    traffic.setCyclists(crowd.cycleBodies());
    if (step % 20 == 0) traffic.setParked(stallsFor(near, at));  // MIRROR (the golden)
    auto leader = traffic.leaderFor(rider);
    const Box ahead = boxOf(at.x + std::sin(h) * 0.5, at.z + std::cos(h) * 0.5, h, SIZE_bike);
    const Vehicle* wall = traffic.solidAt(rider, ahead);
    auto side = traffic.alongside(rider);
    auto wv = traffic.weave(rider, side.left, side.right, 0, std::nullopt, {});
    const double nudged = (step % 7) * 0.1 - 0.2;
    const auto park = traffic.parkedLine(rider, nudged);
    const int sq = step % 137 == 100 ? traffic.squeezeAround(rider) : -1;
    const bool creep = traffic.creeping(rider.box);
    double sS = 0, sSp = 0, sX = 0, sZ = 0, sH = 0, sId = 0;
    for (auto& vp : traffic.all()) {
      const Vehicle& v = *vp;
      sS += v.s; sSp += v.speed; sX += v.at.x; sZ += v.at.z; sH += v.heading;
      sId += v.id * std::fmod((double)v.edgeId, 1000.0);
    }
    Json o = Json::object();
    o.set("k", "s"); o.set("i", step); o.set("t", traffic.time()); o.set("n", (double)traffic.all().size());
    Json hj = Json::array(); for (auto& h2 : hits) hj.push(arr({(double)h2.vehicleId, (double)h2.nodeId})); o.set("hits", hj);
    o.set("leader", leader ? arr({leader->gap, leader->speed}) : Json());
    o.set("wall", wall ? Json((double)wall->id) : Json());
    o.set("side", arr({side.left, side.right}));
    o.set("weave", nzD(wv));
    o.set("sums", arr({sS, sSp, sX, sZ, sH, sId}));
    o.set("park", nzD(park)); o.set("sq", sq >= 0 ? Json((double)sq) : Json()); o.set("creep", creep ? 1 : 0); o.set("np", (double)traffic.parkedList().size());
    std::getline(in, line);
    Json w = Json::parse(line);
    check(w, o, "step " + std::to_string(step));
    steps++;
    {
      double cS = 0, cX = 0, cZ = 0, cP = 0, cY = 0;
      for (auto& wp : crowd.all()) { const Walker& q = *wp; cS += q.s; cX += q.at.x; cZ += q.at.z; cP += q.phase; cY += q.dodge + q.id * 1e-3; }
      Json c = Json::object(); c.set("k", "c"); c.set("i", step); c.set("n", (double)crowd.all().size()); c.set("sums", arr({cS, cX, cZ, cP, cY}));
      std::getline(in, line);
      check(Json::parse(line), c, "crowd step " + std::to_string(step));
    }
    if (step % (int)(meta.has("every") ? meta["every"].n : 25) == 0) {
      {
        std::getline(in, line);
        const Json ww = Json::parse(line);
        Json list = Json::array();
        static const char* KN[] = {"walk", "run", "cycle"};
        for (auto& wp : crowd.all()) {
          const Walker& q = *wp;
          Json a = Json::array();
          a.push(q.id); a.push((double)q.edgeId); a.push(q.s); a.push(q.dir); a.push(q.side); a.push(q.speed); a.push(q.height); a.push(q.phase);
          a.push(q.look.skin); a.push(q.look.hair); a.push(q.look.top); a.push(q.look.bottom);
          a.push(q.at.x); a.push(q.at.z); a.push(q.heading); a.push(nzD(q.y)); a.push(nzD(q.level)); a.push(q.park ? 1 : 0); a.push(KN[(int)q.kind]);
          a.push(q.leader ? Json((double)*q.leader) : Json()); a.push(q.back); a.push(q.across); a.push(q.dodge); a.push(nzD(q.offNow)); a.push(nzD(q.nx)); a.push(nzD(q.nz));
          a.push(q.yielding ? 1 : 0); a.push(nzD(q.yieldSide)); a.push(nzD(q.verge)); a.push(nzD(q.keepNow)); a.push(nzD(q.formNow));
          a.push(q.dog ? arr({q.dog->seed, (double)q.dog->side, q.dog->across}) : Json());
          a.push(q.dog ? arr({q.dogAt.x, q.dogAt.z}) : Json()); a.push(q.dog ? Json(q.dogLead) : Json());
          a.push(q.chair ? 1 : 0); a.push(q.pram ? 1 : 0); a.push(q.skate ? 1 : 0);
          list.push(a);
        }
        Json wj = Json::object(); wj.set("k", "w"); wj.set("i", step); wj.set("w", list);
        check(ww, wj, "walkers @" + std::to_string(step));
      }
      {
        std::getline(in, line);
        Json list = Json::array();
        for (Vehicle* pp : traffic.parkedList()) {
          const Vehicle& q = *pp;
          Json a = Json::array();
          a.push(pp->at.x); a.push(q.at.z); a.push(q.heading); a.push(nzD(q.y)); a.push(q.why.empty() ? Json() : Json(q.why)); a.push(q.passed ? 1 : 0); a.push(q.bumped ? 1 : 0);
          list.push(a);
        }
        Json pj = Json::object(); pj.set("k", "p"); pj.set("i", step); pj.set("p", list);
        // (the golden's rows lead with the stall id: compared without it, in the same order)
        Json want = Json::parse(line); Json w2 = Json::array();
        for (size_t k = 0; k < want["p"].a.size(); k++) { Json r = Json::array(); for (size_t m = 1; m < want["p"].a[k].a.size(); m++) r.push(want["p"].a[k].a[m]); w2.push(r); }
        Json wj = Json::object(); wj.set("k", "p"); wj.set("i", step); wj.set("p", w2);
        check(wj, pj, "parked @" + std::to_string(step));
      }
      std::getline(in, line);
      const Json wv2 = Json::parse(line);
      Json v = Json::object(); v.set("k", "v"); v.set("i", step);
      Json list = Json::array();
      for (auto& vp : traffic.all()) {
        const Vehicle& q = *vp;
        Json a = Json::array();
        a.push(q.id); a.push((double)q.edgeId); a.push(q.s); a.push(q.dir); a.push(q.speed); a.push(q.lane); a.push(q.at.x); a.push(q.at.z); a.push(q.heading); a.push(q.waiting ? 1 : 0);
        a.push(nzD(q.still)); a.push(q.why.empty() ? Json() : Json(q.why)); a.push(q.refused.empty() ? Json() : Json(q.refused));
        auto nx = [&](const std::optional<Next>& n) { if (!n) return Json(); Json x = Json::array(); x.push((double)n->edgeId); x.push(n->dir); x.push(turnJ(ride::turnName(n->turn))); return x; };
        auto ib = [&](const std::optional<InBox>& n) { if (!n) return Json(); Json x = Json::array(); x.push((double)n->nodeId); x.push((double)n->from); x.push(turnJ(ride::turnName(n->turn))); return x; };
        a.push(nx(q.next)); a.push(ib(q.inBox)); a.push(ib(q.prevBox));
        a.push(nzD(q.stoppedAt)); a.push(nzD(q.pass)); a.push(nzD(q.lookOff)); a.push(q.bumped ? 1 : 0); a.push(q.passed ? 1 : 0); a.push(nzD(q.y)); a.push(nzD(q.slope)); a.push(nzD(q.level));
        a.push(q.kind == VehicleKind::Bus ? 1 : 0); a.push(q.taxi ? 1 : 0);
        static const char* RN[] = {"kick", "vespa", "moto", "cruiser"};
        a.push(q.ride == TwoWheel::None ? Json() : Json(RN[(int)q.ride]));
        a.push(arr({q.colour[0], q.colour[1], q.colour[2]})); a.push(q.cruise);
        list.push(a);
      }
      v.set("v", list);
      check(wv2, v, "vehicles @" + std::to_string(step));
      vchecks++;
    }
  }
  std::printf("%s seed %d: %d steps, %d full-state dumps, %d mismatches%s\n", city.c_str(), seed, steps, vchecks, bad, bad ? " FAIL" : " ok");
  return bad ? 1 : 0;
}
