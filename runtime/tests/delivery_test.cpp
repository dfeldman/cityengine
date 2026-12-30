// Test for game/delivery.hpp + game/deliveries.hpp against runtime/golden/delivery.ts: the delivery game's chosen jobs, destinations (streetPoint) and planned routes over a sequence of
// accept / pickup / deliver / spill events on a mini city, compared EXACTLY (eps 0). The driver below is the MIRROR of golden/delivery.ts.
//   npx vite-node runtime/golden/delivery.ts   then
//   clang++ -std=c++17 -O2 -ffp-contract=off -w -Iruntime/base -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/tests runtime/tests/delivery_test.cpp -o runtime/build/delivery_test && runtime/build/delivery_test cite-mini
#include <cstdio>
#include "city_data.hpp"
#include "game/deliveries.hpp"
#include "game/map_graph.hpp"
#include "ride/ridebin.hpp"
#include "golden.hpp"

using namespace geo;
using namespace geo::game;

static Json xz(Point p) { Json o = Json::object(); o.set("x", p.x); o.set("z", p.z); return o; }
static Json optN(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
static Json stopJ(const Stop& s) {
  Json o = Json::object();
  o.set("buildingId", s.buildingId); o.set("x", s.x); o.set("z", s.z); o.set("label", s.label); o.set("far", s.far); o.set("height", optN(s.height)); o.set("baseY", optN(s.baseY));
  Json r = Json::array(); for (double v : s.ring) r.push(v);
  o.set("ring", r);
  return o;
}
static Json jobJ(const Job& j) {
  Json o = Json::object();
  o.set("id", j.id); o.set("pickup", stopJ(j.pickup)); o.set("dropoff", stopJ(j.dropoff)); o.set("metres", j.metres);
  o.set("source", j.source ? Json(j.source->id) : Json()); o.set("item", j.item ? Json(j.item->name) : Json());
  return o;
}
static const char* KIND[] = {"offer", "offerExpired", "declined", "accepted", "pickedUp", "delivered", "stopMoved", "spoiled", "forfeit", "eaten"};

static int runOne(const std::string& city, bool kitchensOn) {
  const std::string tag = city + (kitchensOn ? "-k" : "-b");
  golden::Lines in("runtime/tests/golden/delivery-" + tag + ".jsonl");
  if (!in) { std::printf("no golden for %s\n", tag.c_str()); return 2; }
  CityData cd;  // (no tilePreparer: the golden reads adaptTile's tiles)
  cd.load(".", city, 0, 0, 60);
  const std::string dir = "public/cities/" + city + "/v3";
  ride::RideGraph rides = ride::loadRide(dir);
  ride::RideGraph map = mapGraph(cd.tiles);
  const Json idx = Json::parse(cityReadFile(dir + "/index.json"));
  std::string line;
  in.next(line);
  const Json& meta = in.rec(line);
  const double SEED = meta["seed"].n; const int JOBS = (int)meta["jobs"].n; const double DT = meta["dt"].n;
  DeliveryGlue glue(cd.tiles, map, rides, idx, [](double, double) { return 0.0; });
  DeliveryDriver drv(glue, DeliveryDriver::config(glue, idx, *profile::load(".", idx["id"].s), ".", kitchensOn, 12.0), SEED);
  int bad = 0, lines = 0;
  auto check = [&](const Json& want, const Json& got, const char* what) {
    const std::string d = jsonDiff(want, got, 0);
    lines++;
    if (!d.empty()) { if (bad++ < 5) std::printf("  MISMATCH %s: %s\n", what, d.c_str()); }
  };
  { // meta: the data the glue was built from
    Json got = Json::object();
    size_t nb = 0; for (const TileData& t : cd.tiles) nb += t.buildings.size();
    got.set("buildings", (double)nb); got.set("mapEdges", (double)map.edgeList.size()); got.set("mapNodes", (double)map.nodeList.size());
    got.set("junctionCells", (double)glue.junctionCells()); got.set("sources", (double)drv.delivery.cfg.sources.size());
    Json cr = Json::array();
    if (geo::ride::NO_MOTORWAY && !drv.delivery.cfg.crossings.empty()) std::printf("FAIL a job over the motorway bridge\n");   // (the port keeps the bike off motorways: no such jobs; the list itself is still compared)
    const std::vector<Crossing> crossings = meta["crossings"].a.empty() ? std::vector<Crossing>{} : crossingsOf(profile::load(".", "san-francisco")->places<places::DeliveryCrossings>(), Projection(LatLon{idx["origin"]["lat"].n, idx["origin"]["lon"].n}));
    for (const Crossing& c : crossings) {
      Json o = Json::object(); o.set("name", c.name); o.set("chance", c.chance);
      Json f = Json::object(); f.set("x", c.from.x); f.set("z", c.from.z); f.set("r", c.from.r); o.set("from", f);
      Json pl = Json::array(); for (auto& p : c.places) { Json q = Json::object(); q.set("name", p.name); q.set("x", p.x); q.set("z", p.z); pl.push(q); }
      o.set("places", pl); cr.push(o);
    }
    got.set("crossings", cr);
    Json want = Json::object();
    for (const char* k : {"buildings", "mapEdges", "mapNodes", "junctionCells", "sources", "crossings"}) want.set(k, meta[k]);
    check(want, got, "meta");
  }
  // ---- the driver (MIRROR of golden/delivery.ts) ----
  Point at; { const ride::RideEdge& e = rides.edgeList[(rides.edgeList.size() * 1) / 2]; at = e.points[0]; }
  // (JS: [...keys()][floor(size / 2)]: the Map's insertion order = edgeList order)
  int finished = 0, pickups = 0, quiet = 0, step = 0;
  Json go;  // set by setRoute, taken by onEvent
  drv.setRoute = [&](std::optional<Point> d) {
    if (!d) { go = Json(); return; }
    const auto on = ride::nearestOnGraph(rides, at);
    std::optional<ride::Route> route;
    if (on) route = ride::planRoute(rides, ride::Position{on->edgeId, on->s, false}, *d, ride::nearestOnGraph(rides, *d));
    Json g = Json::object(); g.set("dest", xz(*d));
    if (on) { Json f = Json::object(); f.set("edgeId", (double)on->edgeId); f.set("s", on->s); g.set("from", f); } else g.set("from", Json());
    if (route) {
      Json r = Json::object();
      r.set("length", route->length); r.set("turnRound", route->turnRound);
      Json nodes = Json::array(); for (ride::Id n : route->nodes) nodes.push((double)n);
      r.set("nodes", nodes);
      std::vector<std::pair<ride::Id, ride::Id>> lv(route->leave.begin(), route->leave.end());
      std::sort(lv.begin(), lv.end());
      Json l = Json::array(); for (auto& kv : lv) { Json p = Json::array(); p.push((double)kv.first); p.push((double)kv.second); l.push(p); }
      r.set("leave", l);
      Json t = Json::object(); t.set("edgeId", (double)route->target.edgeId); t.set("s", route->target.s); t.set("at", xz(route->target.at)); r.set("target", t);
      Json ln = Json::array(); for (const Point& q : route->line) ln.push(xz(q));
      r.set("line", ln);
      g.set("route", r);
    } else g.set("route", Json());
    go = g;
    at = *d;  // the rider arrives
  };
  drv.onEvent = [&](const DeliveryEvent& ev, std::optional<Point>) {
    quiet = 0;
    Json rec = Json::object();
    const bool wasDelivered = ev.kind == DeliveryEvent::delivered;
    rec.set("k", "ev"); rec.set("step", step); rec.set("kind", KIND[ev.kind]); rec.set("job", jobJ(ev.job));
    rec.set("level", wasDelivered ? DeliveryDriver::levelFor(drv.delivered - 1) : drv.delivery.level);
    if (ev.kind == DeliveryEvent::accepted || ev.kind == DeliveryEvent::pickedUp) rec.set("go", go);
    else if (ev.kind == DeliveryEvent::stopMoved) { if (!go.isNull()) rec.set("go", go); rec.set("stop", ev.dropoffStop ? "dropoff" : "pickup"); }
    else if (wasDelivered) { rec.set("seconds", ev.seconds); rec.set("bumps", ev.bumps); rec.set("delivered", drv.delivered); rec.set("levelAfter", drv.delivery.level); finished++; }
    else if (ev.kind == DeliveryEvent::spoiled) finished++;
    go = Json();
    in.next(line);
    check(in.rec(line), rec, (std::string(KIND[ev.kind]) + " step " + std::to_string(step)).c_str());
    if (ev.kind == DeliveryEvent::pickedUp) { pickups++; if (pickups % 3 == 0) drv.collided(); }
  };
  for (step = 0; step < 400000 && finished < JOBS; step++) {
    drv.update(DT, at, false);
    quiet++;
    if (quiet > 600 && drv.delivery.target()) { const Stop* s = drv.delivery.target(); at = {s->x, s->z}; quiet = 0; }
  }
  in.next(line);
  { const Json& w = in.rec(line); Json g = Json::object(); g.set("k", "end"); g.set("level", drv.delivery.level); g.set("delivered", drv.delivered); g.set("finished", finished); check(w, g, "end"); }
  std::printf("delivery %s: %d checks, %d jobs finished (%d delivered), %d mismatches\n", tag.c_str(), lines, finished, drv.delivered, bad);
  return bad ? 1 : 0;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  int rc = runOne(city, true);
  rc |= runOne(city, false);
  std::printf(rc ? "FAIL\n" : "PASS\n");
  return rc;
}
