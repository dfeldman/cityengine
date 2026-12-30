// Compares geo::ride (ridebin decode, exits/rideExits/trunkName/mapEdgeAt/project/locate, nearestOnGraph, planRoute) with the TS (golden: runtime/golden/ride.ts).
//   npx vite-node runtime/golden/ride.ts -- cities=cite-mini,sf-mini seeds=10 steps=4000
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/geo/ride -Iruntime/tests runtime/tests/ride_graph_test.cpp -o runtime/build/ride_graph_test
//   runtime/build/ride_graph_test cite-mini
#include <chrono>
#include <cstdio>
#include <map>
#include "golden.hpp"
#include "ride/ridebin.hpp"
#include "ride/route.hpp"

using namespace geo;
using namespace geo::ride;

static Json nzS(const std::string& s) { return s.empty() ? Json() : Json(s); }
static Json nzD(double v) { return std::isfinite(v) ? Json(v) : Json(); }
static Json optD(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
static Json arrD(const std::vector<double>& v) { Json a = Json::array(); for (double x : v) a.push(x); return a; }
static Json exJ(const std::vector<Exit>& xs) {
  Json a = Json::array();
  for (const Exit& x : xs) { Json o = Json::object(); o.set("e", (double)x.edgeId); o.set("to", (double)x.to); o.set("t", turnName(x.turn)); o.set("a", x.angle); a.push(o); }
  return a;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const auto t0 = std::chrono::steady_clock::now();
  RideGraph g = loadRide("public/cities/" + city + "/v3");
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  golden::Lines in("runtime/tests/golden/ride-graph-" + city + ".jsonl");   // (in git: every nth record of each kind)
  if (!in) { std::printf("no golden for %s\n", city.c_str()); return 2; }
  std::map<std::string, int> counts;
  std::string line;
  int bad = 0;
  auto check = [&](const std::string& k, const Json& want, const Json& got, const std::string& what) {
    counts[k]++;
    const std::string d = jsonDiff(want, got);
    if (!d.empty() && bad++ < 8) std::printf("FAIL %s %s: %s\n", k.c_str(), what.c_str(), d.c_str());
  };
  while (in.next(line)) {
    const Json& w = in.rec(line);
    const std::string k = w["k"].s;
    if (k == "meta") {
      counts["meta"]++;
      if ((size_t)w["edges"].n != g.edgeList.size() || (size_t)w["nodes"].n != g.nodeList.size()) { std::printf("FAIL meta counts\n"); bad++; }
    } else if (k == "edge") {
      const RideEdge& e = g.edge((Id)w["id"].n);
      Json o = Json::object();
      o.set("k", "edge"); o.set("id", (double)e.id); o.set("a", (double)e.a); o.set("b", (double)e.b); o.set("length", e.length);
      o.set("width", nzD(e.width)); o.set("walk", nzD(e.walk)); o.set("surface", nzS(e.surface)); o.set("name", nzS(e.name)); o.set("kind", nzS(e.kind)); o.set("service", nzS(e.service));
      o.set("foot", e.foot); o.set("oneway", e.oneway); o.set("onewayBack", e.onewayBack); o.set("tunnel", e.tunnel); o.set("bore", e.bore); o.set("raised", e.raised);
      o.set("bridge", e.bridge); o.set("trail", e.trail); o.set("crossing", e.crossing); o.set("passage", e.passage); o.set("noBike", e.noBike); o.set("authored", e.authored); o.set("ridden", e.ridden);
      o.set("lane", optD(e.lane)); o.set("layer", optD(e.layer));
      o.set("ease", e.ease.empty() ? Json() : arrD(e.ease)); o.set("heights", e.hasHeights ? arrD(e.heights) : Json());
      Json pts = Json::array(); for (const Point& p : e.points) { pts.push(p.x); pts.push(p.z); } o.set("points", pts);
      Json ov = Json::array(); for (const OverEntry& x : e.over) { Json t = Json::array(); t.push(x.id); t.push(x.reversed ? 1 : 0); t.push(x.length); ov.push(t); } o.set("over", ov);
      check(k, w, o, "edge " + std::to_string(e.id));
    } else if (k == "node") {
      const Node& n = *g.findNode((Id)w["id"].n);
      Json o = Json::object(); o.set("k", "node"); o.set("id", (double)n.id);
      Json at = Json::array(); at.push(n.at.x); at.push(n.at.z); o.set("at", at);
      Json es = Json::array(); for (Id e : n.edges) es.push((double)e); o.set("edges", es);
      check(k, w, o, "node " + std::to_string(n.id));
    } else if (k == "exits") {
      const Id nid = (Id)w["node"].n;
      std::optional<Id> arr; if (w["arr"].type == Json::Num) arr = (Id)w["arr"].n;
      Json o = Json::object(); o.set("k", "exits"); o.set("node", (double)nid); o.set("arr", arr ? Json((double)*arr) : Json());
      o.set("ride", exJ(rideExits(g, nid, arr))); o.set("plain", exJ(exits(g, nid, arr)));
      check(k, w, o, "node " + std::to_string(nid) + " arr " + (arr ? std::to_string(*arr) : "null"));
    } else if (k == "trunk") {
      const std::string nm = w["name"].s;
      const auto v = trunkName(nm);
      Json o = Json::object(); o.set("k", "trunk"); o.set("name", nm); o.set("v", v ? Json(*v) : Json());
      check(k, w, o, "'" + nm + "'");
    } else if (k == "mapEdgeAt") {
      Json o = Json::object(); o.set("k", k); o.set("edge", w["edge"].n); o.set("s", w["s"].n); o.set("v", mapEdgeAt(g.edge((Id)w["edge"].n), w["s"].n));
      check(k, w, o, std::to_string((long)w["edge"].n));
    } else if (k == "project") {
      const RideEdge& e = g.edge((Id)w["edge"].n);
      const Projected r = project(e.points, {w["p"][0].n, w["p"][1].n});
      Json o = Json::object(); o.set("k", k); o.set("edge", w["edge"].n); o.set("p", w["p"]);
      Json rr = Json::array(); rr.push(r.d); rr.push(r.s); rr.push(r.t); o.set("r", rr);
      check(k, w, o, std::to_string((long)w["edge"].n));
    } else if (k == "locate") {
      auto mp = [&](Id id) -> const std::vector<Point>* { const RideEdge* e = g.findEdge(id); return e ? &e->points : nullptr; };
      const auto l = locate(g, mp, (Id)w["edge"].n, w["s"].n);
      Json o = Json::object(); o.set("k", k); o.set("edge", w["edge"].n); o.set("s", w["s"].n);
      if (l) { Json r = Json::array(); r.push((double)l->edgeId); r.push(l->s); r.push(l->reversed); o.set("r", r); } else o.set("r", Json());
      check(k, w, o, std::to_string((long)w["edge"].n));
    } else if (k == "nearest") {
      const bool skip = w["skip"].b;
      const auto r = nearestOnGraph(g, {w["p"][0].n, w["p"][1].n}, skip ? SkipFn([](const RideEdge& e) { return e.name.rfind("R", 0) == 0; }) : SkipFn());
      Json o = Json::object(); o.set("k", k); o.set("p", w["p"]); o.set("skip", skip);
      if (r) o.set("r", arrD({(double)r->edgeId, r->s, r->at.x, r->at.z, r->d})); else o.set("r", Json());
      check(k, w, o, "");
    } else if (k == "route") {
      Position from{(Id)w["from"][0].n, w["from"][1].n, w["from"][2].b};
      const Point to{w["to"][0].n, w["to"][1].n};
      const bool tour = w["tour"].b;
      const auto r = tour ? planRoute(g, from, to, nearestOnGraph(g, to, isTunnel), tourEdgeCost) : planRoute(g, from, to, nearestOnGraph(g, to));
      Json o = Json::object(); o.set("k", k); o.set("from", w["from"]); o.set("to", w["to"]); o.set("tour", tour);
      if (r) {
        Json rj = Json::object();
        rj.set("target", arrD({(double)r->target.edgeId, r->target.s, r->target.at.x, r->target.at.z}));
        rj.set("turnRound", r->turnRound);
        Json ns = Json::array(); for (Id n : r->nodes) ns.push((double)n); rj.set("nodes", ns);
        std::vector<std::pair<Id, Id>> lv(r->leave.begin(), r->leave.end()); std::sort(lv.begin(), lv.end());
        Json la = Json::array(); for (auto& p : lv) la.push(arrD({(double)p.first, (double)p.second})); rj.set("leave", la);
        Json ln = Json::array(); for (const Point& p : r->line) { ln.push(p.x); ln.push(p.z); } rj.set("line", ln);
        rj.set("length", r->length);
        o.set("r", rj);
      } else o.set("r", Json());
      check(k, w, o, "");
    } else if (k == "end") {
      counts["end"]++;
    }
  }
  std::printf("ride_graph %s: decode %.1f ms, %zu edges, %zu nodes;", city.c_str(), ms, g.edgeList.size(), g.nodeList.size());
  for (auto& kv : counts) std::printf(" %s=%d", kv.first.c_str(), kv.second);
  std::printf("\n%s (%d mismatches)\n", bad ? "FAIL" : "PASS", bad);
  return bad ? 1 : 0;
}
