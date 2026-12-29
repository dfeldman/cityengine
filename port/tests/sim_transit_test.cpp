// Compares geo::sim::Trains (life.ts's trains) + Traffic::setTransit with the TS (golden: port/golden/sim-transit.ts; the driver is the MIRROR of the golden's)
// Compares geo::sim::Traffic (+ Signals) with the TS (golden: port/golden/sim-traffic.ts) step by step: every step's summary (counts, collisions, the rider's leader / wall /
// alongside / weave answers, sums over all vehicles) and, every `every` steps, every vehicle's full state. The driver below is the MIRROR of the golden's.
//   npx vite-node port/golden/sim-traffic.ts -- cities=cite-mini,sf-mini seeds=2 steps=3000
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo -Iport/geo/ride -Iport/geo/sim -Iport/tests port/tests/sim_traffic_test.cpp -o port/build/sim_traffic_test
//   port/build/sim_traffic_test cite-mini 1
#include <cstdio>
#include "compare.hpp"
#include "ride/ridebin.hpp"
#include "sim/traffic.hpp"
#include "sim/crowd.hpp"
#include "sim/trains.hpp"

using namespace geo;
using namespace geo::sim;

static Json nzD(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
static Json arr(std::initializer_list<double> v) { Json a = Json::array(); for (double x : v) a.push(x); return a; }
static Json turnJ(const char* s) { return Json(s); }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "sf-mini";
  const int seed = argc > 2 ? std::atoi(argv[2]) : 1;
  RideGraph g = ride::loadRide("public/cities/" + city + "/v3");
  std::ifstream in("port/golden/out/sim-transit-" + city + "-" + std::to_string(seed) + ".jsonl");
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
  // ---- the transit (golden lines: stock, tiles, rails)
  const bool sfRegion = city.rfind("sf", 0) == 0;
  Trains life(sfRegion ? stockSF() : stockParis());
  life.network = false;   // (life.ts as it is)
  life.heightAt = [](double x, double z) { return 0.002 * x - 0.0015 * z + (x * x + z * z) * 1e-6; };
  int bad = 0, steps = 0, vchecks = 0;
  auto check = [&](const Json& want, const Json& got, const std::string& what) {
    const std::string d = jsonDiff(want, got);
    if (!d.empty() && bad++ < 8) std::printf("FAIL %s: %s\n", what.c_str(), d.c_str());
  };
  auto kindJ = [&](const std::optional<TrainKind>& ko) -> Json {
    if (!ko) return Json();
    const TrainKind& k = *ko;
    auto rgb = [](const Rgb& c) { return arr({c[0], c[1], c[2]}); };
    Json o = Json::object();
    o.set("cars", k.cars); o.set("pitch", k.pitch); o.set("speed", k.speed); o.set("colour", rgb(k.colour));
    o.set("shadow", arr({k.shadow[0], k.shadow[1], k.shadow[2]})); o.set("capacity", k.capacity); o.set("deck", k.deck ? Json(*k.deck) : Json()); o.set("stops", k.stops);
    o.set("liveries", Json());
    Json vs = Json::array();
    for (const TrainVariant& v : k.variants) {
      Json x = Json::object(); x.set("pitch", v.pitch); x.set("shadow", arr({v.shadow[0], v.shadow[1], v.shadow[2]}));
      if (v.liveries.empty()) x.set("liveries", Json()); else { Json l = Json::array(); for (auto& c : v.liveries) l.push(rgb(c)); x.set("liveries", l); }
      x.set("head", v.head); x.set("tail", v.tail); vs.push(x);
    }
    o.set("variants", vs);
    return o;
  };
  {
    std::string l0;
    std::getline(in, l0);
    Json want = Json::parse(l0);
    const RegionStock& st = life.stock;
    Json got = Json::object(); got.set("k", "stock"); got.set("region", sfRegion ? "sf" : "paris"); got.set("minLine", st.minLine);
    got.set("rail", kindJ(st.rail)); got.set("metro", kindJ(st.metro)); got.set("tram", kindJ(st.tram)); got.set("cable", kindJ(st.cable)); got.set("light", kindJ(st.light)); got.set("gondola", kindJ(st.gondola));
    // (the golden's per-kind `liveries` is the kind's own list: the base variant's list; the mirror's null checks only the variants' lists)
    for (const char* kn : {"rail", "metro", "tram", "cable", "light", "gondola"}) if (want[kn].isNull() == false) { const_cast<Json&>(want[kn]).set("liveries", Json()); }
    check(want, got, "stock");
    std::getline(in, l0);
    const Json tiles = Json::parse(l0);
    for (size_t ti = 0; ti < tiles["tiles"].size(); ti++) {
      const Json& t = tiles["tiles"][ti];
      std::vector<Point> stops;
      for (size_t i = 0; i < t["stops"].size(); i++) stops.push_back({t["stops"][i][0].n, t["stops"][i][1].n});
      life.addStops(stops);
      std::vector<TrainRailIn> rs;
      for (size_t i = 0; i < t["rails"].size(); i++) {
        const Json& r = t["rails"][i];
        TrainRailIn x; x.id = r["id"].n; x.kind = r["kind"].str();
        x.cable = r["cable"].b; x.light = r["light"].b; x.funicular = r["funicular"].b; x.gondola = r["gondola"].b; x.disused = r["disused"].b;
        for (size_t j = 0; j < r["points"].size(); j++) x.points.push_back(r["points"][j].n);
        if (!r["heights"].isNull()) { std::vector<double> h; for (size_t j = 0; j < r["heights"].size(); j++) h.push_back(r["heights"][j].n); x.heights = h; }
        rs.push_back(std::move(x));
      }
      life.addRails(rs, t["key"].str());
    }
    std::getline(in, l0);
    Json wantR = Json::parse(l0);
    Json rl = Json::array(), tl = Json::array();
    for (auto& r : life.rails) { Json a = Json::array(); a.push(r.kind); a.push(r.length); a.push((double)r.points.size()); Json ss = Json::array(); for (double q : r.stops) ss.push(q); a.push(ss); a.push(r.heights ? 1 : 0); rl.push(a); }
    for (auto& t : life.trains) tl.push(arr({(double)t.rail, t.s, (double)t.dir, t.speed, (double)t.variant}));
    Json gotR = Json::object(); gotR.set("k", "rails"); gotR.set("rails", rl); gotR.set("trains", tl);
    check(wantR, gotR, "rails");
  }
  // game.ts:1720 life.trackDirection, over the same edges
  life.trackDirection = [&](const std::vector<ProfPt>& pts) -> std::optional<TrackDir> {
    double n = 0;
    for (size_t i = 1; i < pts.size(); i++) n += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
    double acc = 0; Point mid{pts[0].x, pts[0].z}, dir2{0, 1};
    for (size_t i = 1; i < pts.size(); i++) {
      const double l = jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
      if (acc + l >= n / 2) { const double t = (n / 2 - acc) / jsOr1(l); mid = {pts[i - 1].x + (pts[i].x - pts[i - 1].x) * t, pts[i - 1].z + (pts[i].z - pts[i - 1].z) * t}; dir2 = {(pts[i].x - pts[i - 1].x) / jsOr1(l), (pts[i].z - pts[i - 1].z) / jsOr1(l)}; break; }
      acc += l;
    }
    const RideEdge* bestE = nullptr; double bestD = 0; Point bestQ{};
    for (const RideEdge* e : edges) {
      if (e->foot) continue;
      if (distance(e->points[0], mid) > 400 && distance(e->points.back(), mid) > 400) continue;
      for (size_t i = 1; i < e->points.size(); i++) {
        const Point a = e->points[i - 1], b = e->points[i];
        const double dx = b.x - a.x, dz = b.z - a.z;
        const double dd = dx * dx + dz * dz;
        const double t = jsMax(0, jsMin(1, ((mid.x - a.x) * dx + (mid.z - a.z) * dz) / (dd == 0 ? 1e-9 : dd)));
        const Point q{a.x + dx * t, a.z + dz * t};
        const double d = jsHypot({mid.x - q.x, mid.z - q.z});
        if (d < 12 && (!bestE || d < bestD)) { bestD = d; bestQ = q; bestE = e; }
      }
    }
    if (!bestE) return std::nullopt;
    if (bestD < 0.5) return TrackDir{std::nullopt, bestD, laneOf(*bestE), false};
    if (bestE->oneway) {
      double sx = 0, sz = 0;
      for (size_t i = 1; i < bestE->points.size(); i++) { sx += bestE->points[i].x - bestE->points[i - 1].x; sz += bestE->points[i].z - bestE->points[i - 1].z; }
      if (bestE->onewayBack) { sx = -sx; sz = -sz; }
      return TrackDir{sx * dir2.x + sz * dir2.z >= 0 ? 1 : -1, bestD, bestD, true};
    }
    const double side = (mid.x - bestQ.x) * dir2.z - (mid.z - bestQ.z) * dir2.x;
    return TrackDir{side > 0 ? 1 : -1, bestD, laneOf(*bestE), false};
  };
  std::vector<const RideEdge*> cand;
  for (const RideEdge* e : edges) if (drives(*e) && e->length >= 60) cand.push_back(e);
  const size_t draw = (size_t)std::floor(R() * (double)cand.size());
  const Trains::Rail* street = nullptr;
  for (auto& r : life.rails) if (r.kind >= 2 && r.kind <= 4) { street = &r; break; }
  if (!street && !life.rails.empty()) street = &life.rails[0];
  const ProfPt sm = street ? street->points[street->points.size() / 2] : ProfPt{0, 0};
  auto midDist = [&](const RideEdge* e) { const Point m = e->points[e->points.size() / 2]; return jsHypot({m.x - sm.x, m.z - sm.z}); };
  const RideEdge* rEdge = cand[draw];
  for (const RideEdge* e : cand) if (midDist(e) < midDist(rEdge)) rEdge = e;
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
    traffic.setTransit(life.transitBodies);
    life.riderAboard = false;
    auto hits = traffic.update(DT, &rider, at, near);
    crowd.update(DT, at, near, traffic.footprints());
    traffic.setCyclists(crowd.cycleBodies());
    {
      std::vector<Obst> vs, ws;
      for (auto& vp : traffic.all()) { const Vehicle& q = *vp; vs.push_back({q.at.x, q.at.z, q.size ? q.size->len : 4.4, q.size ? q.size->wid : 1.9}); }
      for (auto& wp : crowd.all()) ws.push_back({wp->at.x, wp->at.z});
      life.update(DT, vs, ws, at, at);
    }
    auto leader = traffic.leaderFor(rider);
    const Box ahead = boxOf(at.x + std::sin(h) * 0.5, at.z + std::cos(h) * 0.5, h, SIZE_bike);
    const Vehicle* wall = traffic.solidAt(rider, ahead);
    auto side = traffic.alongside(rider);
    auto wv = traffic.weave(rider, side.left, side.right, 0, std::nullopt, {});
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
    {
      double bx = 0, bz = 0, by = 0, bh = 0, bs = 0, bp = 0;
      for (auto& b : life.transitBodies) { bx += b.x; bz += b.z; by += b.y; bh += b.heading; bs += b.speed; bp += b.pitch; }
      double ts = 0, tv = 0, tw = 0, th = 0, tsh = 0, tsp = 0;
      for (auto& t : life.trains) { ts += t.s; tv += t.v; tw += t.wait; th += t.held; tsh += t.shift; tsp += t.spin.value_or(0); }
      double ax = 0, az = 0, ae = 0, as = 0, ab = 0;
      const auto tv2 = traffic.tramList();
      for (const Vehicle* v : tv2) { ax += v->at.x; az += v->at.z; ae += (double)v->edgeId; as += v->s; ab += (v->bumped ? 1 : 0) + (v->inBox ? std::fmod((double)v->inBox->nodeId, 1000.0) : 0); }
      const auto ti = life.trainInfo();
      double iy = 0, ihd = 0;
      for (auto& t : ti) { iy += t.y; ihd += t.heading; }
      Json o2 = Json::object();
      o2.set("k", "tr"); o2.set("i", step); o2.set("nb", (double)life.transitBodies.size()); o2.set("bsum", arr({bx, bz, by, bh, bs, bp}));
      o2.set("nt", (double)life.trains.size()); o2.set("tsum", arr({ts, tv, tw, th, tsh, tsp})); o2.set("nv", (double)tv2.size()); o2.set("vsum", arr({ax, az, ae, as, ab}));
      o2.set("info", arr({(double)ti.size(), iy, ihd})); o2.set("ids", life.transitBodies.empty() ? Json() : Json(life.transitBodies[0].id));
      std::getline(in, line);
      check(Json::parse(line), o2, "transit step " + std::to_string(step));
      if (step % (int)(meta.has("every") ? meta["every"].n : 25) == 0) {
        Json T = Json::object(); T.set("k", "T"); T.set("i", step);
        Json bj = Json::array();
        for (auto& b : life.transitBodies) { Json a = Json::array(); a.push(b.id); a.push(b.x); a.push(b.z); a.push(b.y); a.push(b.heading); a.push(b.speed); a.push(b.len); a.push(b.wid); a.push(b.kind); a.push(b.pitch); a.push(b.seed); bj.push(a); }
        T.set("b", bj);
        Json tj = Json::array();
        for (auto& t : life.trains) { Json a = Json::array(); a.push(t.rail); a.push(t.s); a.push(t.dir); a.push(t.speed); a.push(t.v); a.push(t.wait); a.push(t.last); a.push(t.variant); a.push(t.held);
          a.push(t.fixed == 2 ? Json("u") : Json((double)t.fixed)); a.push(t.shift); a.push(nzD(t.spin)); tj.push(a); }
        T.set("t", tj);
        Json mj = Json::array();
        for (const Vehicle* v : tv2) { Json a = Json::array(); a.push((double)v->edgeId); a.push(v->s); a.push(v->dir); a.push(v->at.x); a.push(v->at.z); a.push(v->heading); a.push(nzD(v->y)); a.push(v->speed); a.push(v->lane);
          if (v->inBox) a.push(arr({(double)v->inBox->nodeId, (double)v->inBox->from})); else a.push(Json()); a.push(v->bumped ? 1 : 0); a.push(v->passed ? 1 : 0); a.push(v->transit); mj.push(a); }
        T.set("m", mj);
        Json pj = Json::array();
        for (auto& t : ti) pj.push(arr({(double)t.id, (double)t.kind, t.x, t.z, t.y, t.heading, t.v, t.wait, (double)t.stops}));
        T.set("p", pj);
        std::getline(in, line);
        check(Json::parse(line), T, "transit dump @" + std::to_string(step));
      }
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
