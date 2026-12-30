// Compares geo::City (city_state.hpp, BUILDSTEPS-MAP J0) with a fresh render/city.ts City: the state ingest() leaves, the pure queries,
// lightsIn, and the forget -> light re-ingest scenario. Golden: runtime/golden/city-state.mjs (needs the :5291 recorder server).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/city_state_test.cpp -o runtime/build/city_state_test
//   runtime/build/city_state_test cite-mini      (run from the repo root; golden runtime/tests/golden/city-state-<city>.jsonl)
#include <cstdio>
#include <fstream>
#include "city_state.hpp"
#include "golden.hpp"
#include "compare.hpp"
#include "ts_ground.hpp"

using namespace geo;

static int fails = 0, checks = 0;
// element-wise exact compare of two arrays (counts every differing element, prints the first few)
static double EPS = 0;  // 0: bit-exact
/** a list as at most GROUPS digests of consecutive entries, each under the key it starts with: the golden says where it differs without holding it */
static Json groups(const Json& j) {
  constexpr size_t GROUPS = 8;
  Json out = Json::array();
  const size_t n = j.a.size(), step = std::max<size_t>(1, (n + GROUPS - 1) / GROUPS);
  for (size_t i = 0; i < n; i += step) {
    Json part = Json::array();
    for (size_t k = i; k < std::min(n, i + step); k++) part.push(j.a[k]);
    const Json& first = j.a[i];
    const Json label = first.type == Json::Arr && !first.a.empty() && first.a[0].type != Json::Arr ? first.a[0] : Json((double)i);
    out.push(label.dump() + " " + digest(part));
  }
  return out;
}

static golden::Lines* GOLD = nullptr;
static std::map<std::string, const Json*> SUMS;
static void cmp(const std::string& name, const Json&, const Json& got) {
  const Json now = got.type == Json::Arr ? groups(got) : Json(digest(got));
  checks += std::max<int>(1, (int)now.a.size());
  const auto it = SUMS.find(name);
  if (it == SUMS.end()) {
    if (remaking()) { Json r = Json::object(); r.set("sum", name); r.set("n", (double)got.a.size()); r.set("v", now); GOLD->add(r); return; }
    fails++; std::printf("FAIL %s: not in the golden\n", name.c_str()); return;
  }
  const std::string d = jsonDiff((*it->second)["v"], now, 0);
  if (!d.empty()) { fails++; std::printf("FAIL %s %s\n", name.c_str(), d.c_str()); }
}

static Json N(double v) { return std::isfinite(v) ? Json(v) : Json(); }
static Json NO(const std::optional<double>& v) { return v ? N(*v) : Json(); }
static Json B(bool v) { return Json(v ? 1 : 0); }
static Json arrD(const std::vector<double>& v) { Json j = Json::array(); for (double x : v) j.push(N(x)); return j; }
template <class M, class F> static Json mapDump(const M& m, F f) {
  Json j = Json::array();
  for (auto& kv : m) { Json p = Json::array(); if constexpr (std::is_same_v<std::decay_t<decltype(kv.first)>, std::string>) p.push(kv.first); else p.push(N(kv.first)); p.push(f(kv.second)); j.push(p); }
  return j;
}
static Json ringFlat(const std::vector<XZ>& r) { Json j = Json::array(); for (auto& p : r) { j.push(N(p.x)); j.push(N(p.z)); } return j; }

static std::map<std::string, Json> G;
static const Json& want(const std::string& s) { static Json none; auto it = G.find(s); return it == G.end() ? none : it->second; }

static void dumpState(City& c, const std::string& stage) {
  auto S = [&](const char* n) { return stage + ":" + n; };
  Json ing = Json::array(); for (auto& k : c.ingested) ing.push(k); cmp(S("ingested"), want(S("ingested")), ing);
  Json lg = Json::array(); for (auto& k : c.light) lg.push(k); cmp(S("light"), want(S("light")), lg);
  cmp(S("edgesIn"), want(S("edgesIn")), mapDump(c.edgesIn, [](const std::vector<PackedEdge>& l) { Json j = Json::array(); for (auto& e : l) { Json r = Json::array(); r.push(N(e.id)); r.push(N(e.a)); r.push(N(e.b)); r.push(N((double)e.points.size())); r.push(N(e.points[0])); r.push(N(e.points[1])); j.push(r); } return j; }));
  {
    Json j = Json::array();
    for (auto& kv : c.nodes) {
      const Junction& n = kv.second;
      Json r = Json::array(); r.push(N(kv.first)); r.push(N(n.at.x)); r.push(N(n.at.z)); r.push(N(n.radius)); r.push(N(n.walk)); r.push(N(n.edges)); r.push(B(n.park));
      Json arms = Json::array();
      for (auto& a : n.arms) { Json x = Json::array(); x.push(N(a.ux)); x.push(N(a.uz)); x.push(N(a.half)); x.push(B(a.foot)); x.push(a.surface); x.push(B(a.raised)); x.push(N(a.edgeId)); arms.push(x); }
      r.push(arms); j.push(r);
    }
    cmp(S("nodes"), want(S("nodes")), j);
  }
  cmp(S("nodesIn"), want(S("nodesIn")), mapDump(c.nodesIn, [](const std::vector<double>& l) { return arrD(l); }));
  {
    Json j = Json::array();
    for (auto& kv : c.outlines) { const Outline& o = kv.second; Json r = Json::array(); r.push(N(kv.first)); r.push(N(o.x0)); r.push(N(o.x1)); r.push(N(o.z0)); r.push(N(o.z1)); r.push(NO(o.lid)); r.push(ringFlat(o.ring)); j.push(r); }
    cmp(S("outlines"), want(S("outlines")), j);
    Json k = Json::array();
    for (auto& kv : c.bentOutlines) { const BentOutline& o = kv.second; Json r = Json::array(); r.push(N(kv.first)); r.push(N(o.x0)); r.push(N(o.x1)); r.push(N(o.z0)); r.push(N(o.z1)); r.push(ringFlat(o.ring)); k.push(r); }
    cmp(S("bentOutlines"), want(S("bentOutlines")), k);
    Json l = Json::array();
    for (auto& o : c.lidList) { Json r = Json::array(); r.push(N(o.id)); r.push(N(o.y)); r.push(N(o.x0)); r.push(N(o.x1)); r.push(N(o.z0)); r.push(N(o.z1)); r.push(N((double)o.ring.size())); l.push(r); }
    cmp(S("lidList"), want(S("lidList")), l);
    Json rl = Json::array();
    for (auto& kv : c.railLeaps) { Json r = Json::array(); r.push(N(kv.first)); r.push(N((double)kv.second.size())); rl.push(r); }
    cmp(S("railLeaps"), want(S("railLeaps")), rl);
  }
  auto pairs = [](auto f) { return [f](const auto& l) { Json j = Json::array(); for (auto& p : l) j.push(f(p)); return j; }; };
  cmp(S("signalGrid"), want(S("signalGrid")), mapDump(c.signalGrid, pairs([](const PackedFurniture& p) { Json r = Json::array(); r.push(N(p.x)); r.push(N(p.z)); return r; })));
  cmp(S("pointsIn"), want(S("pointsIn")), mapDump(c.pointsIn, pairs([](const PackedFurniture& p) { Json r = Json::array(); r.push(N(p.x)); r.push(N(p.z)); r.push(p.kind); return r; })));
  cmp(S("shopsIn"), want(S("shopsIn")), mapDump(c.shopsIn, pairs([](const XZ& p) { Json r = Json::array(); r.push(N(p.x)); r.push(N(p.z)); return r; })));
  cmp(S("tramsIn"), want(S("tramsIn")), mapDump(c.tramsIn, pairs([](const TramSeg& s) { Json r = Json::array(); r.push(N(s.ax)); r.push(N(s.az)); r.push(N(s.bx)); r.push(N(s.bz)); r.push(B(s.cable)); return r; })));
  cmp(S("tracksIn"), want(S("tracksIn")), mapDump(c.tracksIn, pairs([](const TrackSeg& s) { Json r = Json::array(); r.push(N(s.ax)); r.push(N(s.az)); r.push(N(s.bx)); r.push(N(s.bz)); return r; })));
  cmp(S("railsIn"), want(S("railsIn")), mapDump(c.railsIn, pairs([](const PackedRail& r) { return N(r.id); })));
  cmp(S("areasIn"), want(S("areasIn")), mapDump(c.areasIn, pairs([](const AreaIn& a) {
    Json r = Json::array(); r.push(a.kind); r.push(NO(a.level)); r.push(N((double)a.ring.size())); r.push(N(a.ring.empty() ? NAN : a.ring[0]));
    if (a.tint) r.push(arrD({(*a.tint)[0], (*a.tint)[1], (*a.tint)[2]})); else r.push(Json());
    if (a.surface) r.push(*a.surface); else r.push(Json());
    return r; })));
  cmp(S("courtsIn"), want(S("courtsIn")), mapDump(c.courtsIn, [](const std::vector<PackedCourt>& l) { return N((double)l.size()); }));
  cmp(S("buildingsIn"), want(S("buildingsIn")), mapDump(c.buildingsIn, [](const std::vector<PackedBuilding>& l) { return N((double)l.size()); }));
  cmp(S("plantingsIn"), want(S("plantingsIn")), mapDump(c.plantingsIn, [](const std::vector<double>& l) { return N((double)l.size()); }));
  { Json j = Json::array(); for (double v : c.raisedIds) j.push(N(v)); cmp(S("raisedIds"), want(S("raisedIds")), j); }
  { Json j = Json::array(); for (double v : c.edgeSeen) j.push(N(v)); cmp(S("edgeSeen"), want(S("edgeSeen")), j); }
  { Json j = Json::array(); for (double v : c.railSeen) j.push(N(v)); cmp(S("railSeen"), want(S("railSeen")), j); }
  cmp(S("gradeIn"), want(S("gradeIn")), mapDump(c.gradeIn, [](const std::vector<double>& l) { return arrD(l); }));
  { Json j = Json::array(); for (auto& kv : c.gradeRefs) { Json r = Json::array(); r.push(N(kv.first)); r.push(N(kv.second)); j.push(r); } cmp(S("gradeRefs"), want(S("gradeRefs")), j); }
}

int main(int argc, char** argv) { tsGround();
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  golden::Lines gf("runtime/tests/golden/city-state-" + city + ".jsonl");
  if (!gf) { std::printf("no golden for %s\n", city.c_str()); return 2; }
  std::string line;
  while (gf.next(line)) { const Json& j = gf.rec(line); if (j.has("sum")) SUMS[j["sum"].s] = &j; else G[j["sec"].s] = j["v"]; }
  GOLD = &gf;
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = tsProfile(city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);

  // the tiles, in the golden's order
  std::vector<std::string> order;
  for (const Json& k : want("meta")["order"].a) order.push_back(k.s);
  auto adapt = [&](const std::string& k) {
    const auto [tx, tz] = keyTile(k);
    return adaptTile(Json::parse(readFile(dir + jsNumberToString(tx) + "_" + jsNumberToString(tz) + ".json")), idx);
  };
  for (const std::string& k : order) { TileData t = adapt(k); c.ingest(t); }
  dumpState(c, "full");

  // the queries, on the golden's points
  std::vector<XZ> pts;
  for (const Json& p : want("pts").a) pts.push_back({p[0].n, p[1].n});
  auto Q = [&](const char* name, auto f) {
    Json j = Json::array();
    for (auto& p : pts) j.push(f(p.x, p.z));
    cmp(std::string("q.") + name, want("q")[name], j);
  };
  Q("waterLevelAt", [&](double x, double z) { return NO(c.waterLevelAt(x, z)); });
  Q("dryAt", [&](double x, double z) { return B(c.dryAt(x, z)); });
  Q("inWholeWater", [&](double x, double z) { return B(c.inWholeWater(x, z)); });
  Q("gradeAt", [&](double x, double z) { return NO(c.gradeAt(x, z)); });
  Q("deckAt", [&](double x, double z) { return NO(c.deckAt(x, z)); });
  Q("heightAt", [&](double x, double z) { return N(c.terrain->heightAt(x, z)); });
  Q("rawHeightAt", [&](double x, double z) { return N(c.terrain->rawHeightAt(x, z)); });
  Q("onOutline", [&](double x, double z) { return B(c.onOutline(x, z)); });
  Q("lidOver", [&](double x, double z) { return NO(c.lidOver(x, z, 0)); });
  Q("trackNear", [&](double x, double z) { return B(c.trackNear(x, z, 8)); });
  // Math.atan2 in V8 vs libm differs in the last ulp on ~0.1% of inputs: 2e-15 relative (a few ulp) for the bearings only
  EPS = 2e-15;
  Q("streetBearing", [&](double x, double z) { return N(c.streetBearing(x, z)); });
  Q("streetBearingP", [&](double x, double z) { return N(c.streetBearing(x, z, true)); });
  EPS = 0;
  Q("edgesNear", [&](double x, double z) { return arrD(c.edgesNear(x, z)); });
  Q("nearQuayWall", [&](double x, double z) { return B(c.nearQuayWall(x, z, 6)); });
  Q("nearWallOrCut", [&](double x, double z) { return B(c.nearWallOrCut(x, z)); });
  std::vector<const PackedEdge*> E;
  for (auto& kv : c.edgesIn) for (auto& e : kv.second) E.push_back(&e);
  auto QE = [&](const char* name, auto f) {
    Json j = Json::array();
    for (auto* e : E) j.push(f(*e));
    cmp(std::string("qe.") + name, want("qe")[name], j);
  };
  QE("ids", [&](const PackedEdge& e) { return N(e.id); });
  QE("onModelLevel", [&](const PackedEdge& e) { return B(c.onModelLevel(e)); });
  QE("structured", [&](const PackedEdge& e) { return B(c.structured(e)); });
  QE("overTracks", [&](const PackedEdge& e) { return B(c.overTracks(e)); });
  QE("bridgeWidthAt", [&](const PackedEdge& e) { return N(c.bridgeWidthAt(e)); });
  QE("flushRamp", [&](const PackedEdge& e) { return B(c.flushRamp(e, false)); });
  QE("flushRampLid", [&](const PackedEdge& e) { return B(c.flushRamp(e, true)); });
  QE("cutbackA", [&](const PackedEdge& e) { return N(c.cutback(e.a)); });
  QE("cutbackB", [&](const PackedEdge& e) { return N(c.cutback(e.b)); });
  {
    Json j = Json::array();
    for (const std::string& k : order) { Json r = Json::array(); r.push(k); Json l = Json::array(); for (double id : c.lightsIn(k)) l.push(N(id)); r.push(l); j.push(r); }
    cmp("lightsIn", want("lightsIn"), j);
    Json rd = Json::array();
    std::vector<std::string> ks = order; ks.push_back("9999,9999"); ks.push_back("-9999,3");
    for (auto& k : ks) { Json r = Json::array(); r.push(k); r.push(B(c.ready(k))); r.push(B(c.has(k))); rd.push(r); }
    cmp("ready", want("ready"), rd);
    std::set<std::string> have(order.begin(), order.end());
    c.exists = [&](const std::string& k) { return have.count(k) > 0; };
    Json r2 = Json::array();
    std::vector<std::string> k2 = order; k2.push_back("9999,9999");
    for (auto& k : k2) { Json r = Json::array(); r.push(k); r.push(B(c.ready(k))); r2.push(r); }
    cmp("readyExists", want("readyExists"), r2);
    c.exists = nullptr;
  }
  // the scenario: forget two tiles, ingest them again (the light path)
  std::vector<std::string> gone;
  for (const Json& k : want("scenario")["gone"].a) gone.push_back(k.s);
  for (auto& k : gone) c.forget(k);
  dumpState(c, "forgot");
  auto stageQ = [&](const char* stage) {
    Json rd = Json::array(), hs = Json::array(), ga = Json::array(), ht = Json::array();
    for (auto& k : order) { rd.push(B(c.ready(k))); hs.push(B(c.has(k))); }
    for (auto& p : pts) { ga.push(NO(c.gradeAt(p.x, p.z))); ht.push(N(c.terrain->heightAt(p.x, p.z))); }
    const Json& w = want(std::string(stage) + ":q");
    cmp(std::string(stage) + ".ready", w["ready"], rd); cmp(std::string(stage) + ".has", w["has"], hs);
    cmp(std::string(stage) + ".gradeAt", w["gradeAt"], ga); cmp(std::string(stage) + ".heightAt", w["heightAt"], ht);
  };
  stageQ("forgot");
  for (auto& k : gone) { TileData t = adapt(k); c.ingest(t); }
  dumpState(c, "back");
  stageQ("back");
  std::printf("%s: %d checks, %d failures\n", city.c_str(), checks, fails);
  return fails ? 1 : 0;
}
