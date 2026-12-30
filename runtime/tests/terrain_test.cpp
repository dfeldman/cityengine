// Compares geo::Terrain (+ terrain_tweaks, wall_ground, projection) with city/terrain.ts on a bake (golden: runtime/golden/terrain.ts).
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/terrain_test.cpp -o runtime/build/terrain_test
//   runtime/build/terrain_test cite-mini
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include "compare.hpp"
#include "profile/profile.hpp"
#include "terrain.hpp"

using namespace geo;

static Json arr(const std::vector<double>& v) { Json j = Json::array(); for (double x : v) j.push(x); return j; }

static Json tweakJson(const TerrainTweak& t) {
  Json o = Json::object();
  o.set("name", t.name); o.set("kind", t.kind); o.set("ring", arr(t.ring));
  Json hs = Json::array(); for (auto& h : t.holes) hs.push(arr(h));
  o.set("holes", hs);
  o.set("x0", t.x0); o.set("x1", t.x1); o.set("z0", t.z0); o.set("z1", t.z1); o.set("y", t.y); o.set("fade", t.fade);
  if (t.slope) {
    Json s = Json::object();
    s.set("x", t.slope->x); s.set("z", t.slope->z); s.set("dx", t.slope->dx); s.set("dz", t.slope->dz); s.set("l2", t.slope->l2); s.set("rise", t.slope->rise);
    o.set("slope", s);
  }
  return o;
}

static std::vector<double> nums(const Json& j) { std::vector<double> v; for (const Json& x : j.a) v.push_back(x.type == Json::Num ? x.n : std::numeric_limits<double>::quiet_NaN()); return v; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};

  // adaptIndex: terrain is m.terrain (heights is the empty array: the bin is only read by the browser's readTerrainBin, not by the golden)
  PackedTerrain pt; bool hasT = false;
  if (index["terrain"].type == Json::Obj) {
    const Json& g = index["terrain"];
    pt.x0 = g["x0"].n; pt.z0 = g["z0"].n; pt.step = g["step"].n; pt.cols = g["cols"].n; pt.rows = g["rows"].n;
    for (const Json& h : g["heights"].a) pt.heights.push_back((float)h.n);
    hasT = true;
  }
  Terrain terrain(hasT ? &pt : nullptr, index["tile"].n);
  const std::vector<TerrainTweakSpec>& specs = profile->ground.tweaks;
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
  for (const std::string& f : files) {
    const Json m = Json::parse(readFile(dir + f));
    const TileData t = adaptTile(m, idx);
    terrain.addTile(m["tx"].n, m["ty"].n, t.terrain);
  }

  std::ifstream g("runtime/golden/out/terrain-" + city + ".jsonl");
  std::string line;
  int n = 0, fails = 0;
  auto report = [&](const char* kind, const std::string& d) { if (!d.empty() && fails++ < 10) std::printf("FAIL line %d %s %s\n", n, kind, d.c_str()); };
  while (std::getline(g, line)) {
    n++;
    const Json row = Json::parse(line);
    if (row.has("setup")) {
      Json got = Json::object(), tw = Json::array();
      int since = 0;   // corrections the old game's list does not have: the Orangerie, level with its terrace (30 Dec 2026)
      for (auto& t : terrain.tweaks()) { if (t.kind == "level" && t.name.find("Orangerie") != std::string::npos) since++; else tw.push(tweakJson(t)); }
      if (profile->id == "paris" && since != 1) report("setup", "one correction for the Orangerie expected, got " + std::to_string(since));
      got.set("tile", index["tile"].n); got.set("tweaks", tw); got.set("nTiles", (double)files.size()); got.set("quayWalls", (double)qw.size());
      // the old game pressed its two holes into the ground as pits; since 29 Dec 2026 they are real holes (places/holes.json, surfaces/hole_cut.hpp)
      Json want = row["setup"]; Json keep = Json::array(); int holes = 0;
      for (const Json& t : want["tweaks"].a) {
        const std::string& name = t["name"].s; const bool hole = t["kind"].s == "pit" && (name.rfind("Canyoneaustrate", 0) == 0 || name.rfind("La Pyramide invers", 0) == 0);
        if (hole) holes++; else keep.push(t);
      }
      want.set("tweaks", keep); if (city == "cite-mini" && holes != 2) report("setup", "two pits that became holes expected in the old list");
      report("setup", jsonDiff(want, got));
    } else if (row.has("q")) {
      const double x = row["q"][0].n, z = row["q"][1].n;
      Json got = Json::object();
      got.set("q", row["q"]);
      got.set("h", terrain.heightAt(x, z)); got.set("raw", terrain.rawHeightAt(x, z)); got.set("step", terrain.stepAt(x, z)); got.set("grass", terrain.grassHeightAt(x, z));
      report("sample", jsonDiff(row, got));
    } else if (row.has("drape")) {
      std::vector<double> a = nums(row["drape"]), b = a;
      terrain.drape(a); terrain.drapeRaw(b);
      Json got = Json::object();
      got.set("drape", row["drape"]); got.set("after", arr(a)); got.set("raw", arr(b));
      report("drape", jsonDiff(row, got));
    } else if (row.has("profile")) {
      const Json& p = row["profile"];
      std::vector<ProfPt> pts;
      for (const Json& q : p["points"].a) pts.push_back({q["x"].n, q["z"].n});
      std::vector<double> hs = nums(p["heights"]);
      const ProfileOut o = profileAt(pts, &hs, p["s"].n);
      Json out = Json::object(); out.set("y", o.y); out.set("grade", o.grade);
      Json got = Json::object(); got.set("profile", p); got.set("out", out);
      report("profile", jsonDiff(row, got));
    }
  }
  std::printf("%d lines, %d failed\n", n, fails);
  return fails ? 1 : 0;
}
