// Compares geo::StreetGrade (+ Terrain with its grade/grass/cut hooks) and geo::Carriageways with city/grade.ts and city/carriageways.ts (golden: port/golden/grade.ts).
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/grade_test.cpp -o port/build/grade_test
//   port/build/grade_test cite-mini
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <map>
#include <set>
#include "compare.hpp"
#include "terrain.hpp"
#include "grade.hpp"
#include "carriageways.hpp"
#include "ts_ground.hpp"

using namespace geo;

static Json optJ(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
static Json ptJ(const CwPoint& p) { Json o = Json::object(); o.set("x", p.x); o.set("z", p.z); return o; }
static Json segJ(const CwSeg& s) {
  Json o = Json::object();
  o.set("ax", s.ax); o.set("az", s.az); o.set("bx", s.bx); o.set("bz", s.bz); o.set("half", s.half); o.set("walk", s.walk); o.set("edge", s.edge);
  if (s.name) o.set("name", *s.name);
  if (s.oneway) o.set("oneway", true);
  return o;
}

int main(int argc, char** argv) { tsGround();
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = Json::parse(readFile("src/city/regions.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};

  PackedTerrain pt; bool hasT = false;
  if (index["terrain"].type == Json::Obj) {
    const Json& g = index["terrain"];
    pt.x0 = g["x0"].n; pt.z0 = g["z0"].n; pt.step = g["step"].n; pt.cols = g["cols"].n; pt.rows = g["rows"].n;
    for (const Json& h : g["heights"].a) pt.heights.push_back((float)h.n);
    hasT = true;
  }
  Terrain terrain(hasT ? &pt : nullptr, index["tile"].n);
  StreetGrade grade;
  // city.ts:2559-2561
  terrain.setGrade([&](double x, double z) { return grade.at(x, z); });
  terrain.grass = [&](double x, double z, double r) { return grade.grassAt(x, z, r); };
  terrain.setCut([&](double x, double z) { return grade.cutAt(x, z); });
  const std::string rid = index["region"].type == Json::Str ? index["region"].s : "";
  std::vector<TerrainTweakSpec> specs = levelPlanTweaks(regionField(regions, rid, "levelPlans"));
  { auto more = specsFromJson(regionField(regions, rid, "terrainTweaks")); specs.insert(specs.end(), more.begin(), more.end()); }
  if (index["origin"].type == Json::Obj) {
    Projection proj({index["origin"]["lat"].n, index["origin"]["lon"].n});
    terrain.setTweaks(prepareTweaks(specs, proj, [&](double x, double z) { return terrain.rawHeightAt(x, z); }));
  }
  std::vector<QuayWall> qw;
  for (const Json& w : index["legacy"]["quayWalls"].a) {
    QuayWall q; q.ax = w["ax"].n; q.az = w["az"].n; q.bx = w["bx"].n; q.bz = w["bz"].n;
    if (w["parapet"].type == Json::Num) q.parapet = w["parapet"].n;
    qw.push_back(q);
  }
  WallGround wg(qw);
  if (WG_ON && !qw.empty()) terrain.setWalls(&wg);

  std::vector<std::string> files;
  if (DIR* d = opendir(dir.c_str())) {
    while (dirent* e = readdir(d)) {
      const std::string f = e->d_name;
      size_t p = f.find('_');
      if (f.size() > 5 && f.substr(f.size() - 5) == ".json" && p != std::string::npos && f.find_first_not_of("-0123456789_") == f.size() - 5) files.push_back(f);
    }
    closedir(d);
  }
  std::sort(files.begin(), files.end());

  // golden/grade.ts:46-58
  std::map<std::string, std::vector<PackedEdge>> byTile;
  std::vector<PackedEdge> filed;
  std::set<double> seen;
  for (const std::string& f : files) {
    const Json m = Json::parse(readFile(dir + f));
    TileData t = adaptTile(m, idx);
    terrain.addTile(m["tx"].n, m["ty"].n, t.terrain);
    for (const PackedEdge& e : t.edges) {
      if (!onSurface(e)) continue;
      if (grade.add(e)) terrain.invalidateHeights();
      if (!seen.count(e.id)) { seen.insert(e.id); filed.push_back(e); }
    }
    byTile[std::to_string((long long)m["tx"].n) + "," + std::to_string((long long)m["ty"].n)] = std::move(t.edges);
  }

  std::ifstream g("port/golden/out/grade-" + city + ".jsonl");
  std::string line;
  int n = 0, fails = 0;
  auto report = [&](const char* kind, const std::string& d) { if (!d.empty() && fails++ < 10) std::printf("FAIL line %d %s %s\n", n, kind, d.c_str()); };
  while (std::getline(g, line)) {
    n++;
    const Json row = Json::parse(line);
    if (row.has("setup")) {
      Json got = Json::object();
      Json tl = Json::array(); for (auto& f : files) tl.push(f);
      got.set("tiles", tl); got.set("filedIds", (double)filed.size());
      report("setup", jsonDiff(row["setup"], got));
    } else if (row.has("removed")) {
      Json got = Json::object(), rm = Json::array();
      for (size_t i = 0; i < filed.size(); i++) if (i % 50 == 0) { rm.push(filed[i].id); if (grade.remove(filed[i].id)) terrain.invalidateHeights(); }
      got.set("removed", rm);
      report("removed", jsonDiff(row, got));
    } else if (row.has("phase")) {
      const double x = row["q"][0].n, z = row["q"][1].n;
      Json got = Json::object();
      const double hraw = terrain.rawHeightAt(x, z);
      got.set("phase", row["phase"]); got.set("q", row["q"]);
      got.set("grade", optJ(grade.at(x, z))); got.set("cut", optJ(grade.cutAt(x, z))); got.set("deck", optJ(grade.deckAt(x, z)));
      got.set("grass", grade.grassAt(x, z, hraw)); got.set("h", terrain.heightAt(x, z)); got.set("hraw", hraw); got.set("gh", terrain.grassHeightAt(x, z));
      report("sample", jsonDiff(row, got));
    } else if (row.has("cw")) {
      std::vector<PackedEdge> edges; std::set<double> ids; Json idl = Json::array();
      for (const Json& k : row["cw"]["hood"].a) {
        auto it = byTile.find(k.s);
        if (it == byTile.end()) continue;
        for (const PackedEdge& e : it->second) if (!ids.count(e.id)) { ids.insert(e.id); edges.push_back(e); }
      }
      for (const PackedEdge& e : edges) idl.push(e.id);
      report("cw ids", jsonDiff(row["cw"]["ids"], idl));
      const Carriageways cw(edges);
      int qi = 0;
      for (const Json& q : row["qs"].a) {
        const double x = q["q"][0].n, z = q["q"][1].n;
        Json got = Json::object(), nr = Json::array();
        for (const CwNear& c : cw.near(x, z)) { Json o = Json::object(); o.set("s", segJ(*c.s)); o.set("d", c.d); o.set("t", c.t); o.set("side", c.side); nr.push(o); }
        auto why = [](const char* w) { return w ? Json(w) : Json(); };
        got.set("q", q["q"]); got.set("near", nr);
        got.set("why", why(cw.whyNoFurniture(x, z))); got.set("why8", why(cw.whyNoFurniture(x, z, 8)));
        got.set("pav", ptJ(cw.toPavement(x, z))); got.set("side", ptJ(cw.toRoadside(x, z)));
        got.set("onPav", cw.onPavement(x, z)); got.set("inside", cw.inside(x, z)); got.set("inside0", cw.inside(x, z, 0)); got.set("paving", cw.onPaving(x, z));
        report(("cw query " + std::to_string(qi++)).c_str(), jsonDiff(q, got));
      }
    }
  }
  std::printf("%d lines, %d failed\n", n, fails);
  return fails ? 1 : 0;
}
