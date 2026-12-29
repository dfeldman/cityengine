// geo/ride/overrides.hpp vs port/golden/overrides.ts (city/overrides.ts RIDE_OVERRIDES + what ridefile.ts rideFor hands rideGraph), eps 0.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/overrides_test.cpp -o port/build/overrides_test
//   port/build/overrides_test louvre-mini      (also tuileries-mini, seine-centre-mini, sf-mini, sausalito-mini, paris-centre, ...)
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <set>
#include "compare.hpp"
#include "game/map_graph.hpp"
#include "ride/overrides.hpp"

using namespace geo;
using namespace geo::ride;

static Json num(double v) { return Json(v); }
static Json latlon(const LatLon& p) { Json o = Json::object(); o.set("lat", p.lat); o.set("lon", p.lon); return o; }
static Json tableJson() {
  Json t = Json::object();
  for (const auto& kv : rideOverrideTable()) {
    const RideOverrideSet& s = kv.second;
    Json o = Json::object();
    Json rs = Json::array();
    for (const RoundaboutSpec& r : s.roundabouts) { Json j = Json::object(); j.set("name", r.name); j.set("lat", r.lat); j.set("lon", r.lon); j.set("r", r.r); j.set("R", r.R); rs.push(j); }
    o.set("roundabouts", rs);
    if (!s.corridors.empty()) {
      Json a = Json::array();
      for (const CorridorSpec& c : s.corridors) { Json j = Json::object(); j.set("street", c.street); j.set("from", latlon(c.from)); j.set("to", latlon(c.to)); if (c.lane) j.set("lane", *c.lane); a.push(j); }
      o.set("corridors", a);
    }
    if (!s.closed.empty()) {
      Json a = Json::array();
      for (const ClosedSpec& c : s.closed) {
        Json j = Json::object(); j.set("name", c.name); j.set("lat", c.lat); j.set("lon", c.lon); j.set("rotateDeg", c.rotateDeg); j.set("hx", c.hx); j.set("hz", c.hz);
        if (!c.names.empty()) { Json n = Json::array(); for (const std::string& s2 : c.names) n.push(s2); j.set("names", n); }
        a.push(j);
      }
      o.set("closed", a);
    }
    if (!s.walks.empty()) {
      Json a = Json::array();
      for (const WalkSpec& w : s.walks) {
        Json j = Json::object(); j.set("name", w.name); j.set("lat", w.lat); j.set("lon", w.lon); j.set("rotateDeg", w.rotateDeg);
        Json ps = Json::array();
        for (const WalkPath& p : w.paths) { Json q = Json::array(); for (const auto& xz : p) { Json c = Json::array(); c.push(xz[0]); c.push(xz[1]); q.push(c); } ps.push(q); }
        j.set("paths", ps);
        if (w.snap) j.set("snap", *w.snap);
        a.push(j);
      }
      o.set("walks", a);
    }
    if (!s.keepOut.empty()) {
      Json a = Json::array();
      for (const KeepOutSpec& k : s.keepOut) { Json j = Json::object(); j.set("name", k.name); j.set("lat", k.lat); j.set("lon", k.lon); j.set("rotateDeg", k.rotateDeg); j.set("hx", k.hx); j.set("hz", k.hz); a.push(j); }
      o.set("keepOut", a);
    }
    t.set(kv.first, o);
  }
  return t;
}
static Json flat(const RideEdge& e) { Json a = Json::array(); for (const Point& p : e.points) { a.push(p.x); a.push(p.z); } return a; }
static Json edgeRec(const RideEdge& e) {
  Json o = Json::object();
  o.set("id", (double)e.id); o.set("a", (double)e.a); o.set("b", (double)e.b); o.set("points", flat(e)); o.set("length", e.length);
  if (e.hasHeights) { Json h = Json::array(); for (double v : e.heights) h.push(v); o.set("heights", h); } else o.set("heights", Json());
  o.set("surface", e.surface.empty() ? Json() : Json(e.surface)); o.set("width", std::isnan(e.width) ? Json() : Json(e.width)); o.set("walk", std::isnan(e.walk) ? Json() : Json(e.walk));
  o.set("name", e.name.empty() ? Json() : Json(e.name)); o.set("foot", e.foot); o.set("kind", e.kind.empty() ? Json() : Json(e.kind)); o.set("trail", e.trail);
  return o;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "louvre-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  std::ifstream gf("port/golden/out/overrides-" + city + ".jsonl");
  if (!gf) { std::printf("no golden for %s\n", city.c_str()); return 2; }
  std::map<std::string, Json> G;
  std::string line;
  while (std::getline(gf, line)) { Json j = Json::parse(line); G[j["k"].s] = j; }
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = Json::parse(readFile("src/city/regions.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  // the map edges as the golden: every tile in sorted file-name order, an edge already in skipped (graph.ts addEdges)
  std::vector<std::string> files;
  if (DIR* d = opendir(dir.c_str())) {
    while (dirent* de = readdir(d)) {
      const std::string n = de->d_name;
      bool ok = n.size() > 5 && n.substr(n.size() - 5) == ".json" && n.find('_') != std::string::npos && n.find_first_not_of("-0123456789_") == n.size() - 5;
      if (ok) files.push_back(n);
    }
    closedir(d);
  }
  std::sort(files.begin(), files.end());
  std::vector<RideEdge> input;
  std::set<Id> seen;
  for (const std::string& f : files) {
    const TileData t = adaptTile(Json::parse(readFile(dir + f)), idx);
    for (const PackedEdge& pe : t.edges) { if (seen.count((Id)pe.id)) continue; seen.insert((Id)pe.id); input.push_back(game::mapEdge(pe)); }
  }
  int bad = 0;
  auto check = [&](const char* what, const Json& want, const Json& got) {
    const std::string d = jsonDiff(want, got, 0);
    if (!d.empty() && bad++ < 6) std::printf("FAIL %s: %s\n", what, d.c_str());
  };
  const Json& meta = G["meta"];
  check("table", meta["table"], tableJson());
  if ((size_t)meta["input"].n != input.size()) { std::printf("FAIL input edges: want %.0f got %zu\n", meta["input"].n, input.size()); return 1; }
  std::vector<FoundRoundabout> found;
  for (const Json& f : meta["found"].a) found.push_back({f["lat"].n, f["lon"].n, f["r"].n, f["R"].n, f["name"].type == Json::Str ? std::optional<std::string>(f["name"].s) : std::nullopt});
  const std::string region = meta["region"].type == Json::Str ? meta["region"].s : "";
  const RideGraphInputs in = rideGraphInputs(city, {meta["origin"]["lat"].n, meta["origin"]["lon"].n}, input, region,
    [](double x, double z) { return 30 + x * 0.013 - z * 0.007; }, regions, found);
  // removed / changed / added / order
  std::set<Id> outIds;
  for (const RideEdge& e : in.edges) outIds.insert(e.id);
  Json removed = Json::array();
  for (const RideEdge& e : input) if (!outIds.count(e.id)) removed.push((double)e.id);
  check("removed", G["removed"]["ids"], removed);
  std::map<Id, size_t> inputAt;
  for (size_t i = 0; i < input.size(); i++) inputAt[input[i].id] = i;
  Json changed = Json::array(), added = Json::array(), order = Json::array();
  for (const RideEdge& e : in.edges) {
    order.push((double)e.id);
    auto it = inputAt.find(e.id);
    if (it == inputAt.end()) { added.push(edgeRec(e)); continue; }
    const RideEdge& was = input[it->second];
    if (was.points.size() == e.points.size() && std::equal(was.points.begin(), was.points.end(), e.points.begin(), [](Point a, Point b) { return a.x == b.x && a.z == b.z; })) continue;
    changed.push(edgeRec(e));
  }
  check("changed", G["changed"]["edges"], changed);
  check("added", G["added"]["edges"], added);
  check("order", G["order"]["ids"], order);
  if ((size_t)in.walkWarnings != G["added"]["warns"].a.size()) { std::printf("FAIL walk warnings: want %zu got %d\n", G["added"]["warns"].a.size(), in.walkWarnings); bad++; }
  const Json& O = G["opts"];
  { Json a = Json::array(); for (const Corridor& c : in.corridors) { Json j = Json::object(); j.set("street", c.street); Json f = Json::object(); f.set("x", c.from.x); f.set("z", c.from.z); j.set("from", f); Json t = Json::object(); t.set("x", c.to.x); t.set("z", c.to.z); j.set("to", t); if (c.lane) j.set("lane", *c.lane); a.push(j); } check("corridors", O["corridors"], a); }
  { Json a = Json::array(); for (const Roundabout& r : in.roundabouts) { Json j = Json::object(); j.set("name", r.name); j.set("r", r.r); j.set("R", r.R); j.set("x", r.x); j.set("z", r.z); a.push(j); } check("roundabouts", O["roundabouts"], a); }
  { Json a = Json::array(); for (const KeepCircle& k : in.keep) { Json j = Json::object(); j.set("x", k.x); j.set("z", k.z); j.set("r", k.r); a.push(j); } check("keep", O["keep"], a); }
  if (O["oneDeck"].b != in.oneDeck) { std::printf("FAIL oneDeck\n"); bad++; }
  std::printf("overrides %s: %zu edges in, %zu removed, %zu changed, %zu added, %zu roundabouts, %zu corridors, %zu keep circles, %d warnings\n", city.c_str(), input.size(),
    removed.a.size(), changed.a.size(), added.a.size(), in.roundabouts.size(), in.corridors.size(), in.keep.size(), in.walkWarnings);
  std::printf("%s (%d mismatches)\n", bad ? "FAIL" : "PASS", bad);
  return bad ? 1 : 0;
}
