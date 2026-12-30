// stairway test: runtime/geo/landmarks/stairway.hpp + sf_lyon_steps.hpp (render/landmarks/stairway.ts, sf/lyon-steps.ts, sf/stairways.ts, stairs.ts QUAY_STAIR_STYLE)
// against golden/out/stairway.jsonl (golden/stairway.ts): the meshes (every stream, 1e-9) and the flights / landings the decorators read.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/stairway_test.cpp -o runtime/build/stairway_test ; runtime/build/stairway_test
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "landmarks/sf_lyon_steps.hpp"

using namespace geo;
using namespace geo::stairway_kit;

static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json meshJson(const MeshBuilder& m) {
  Json o = Json::object();
  o.set("P", numArr(m.positions)); o.set("N", numArr(m.normals)); o.set("U", numArr(m.uvs)); o.set("C", numArr(m.colors));
  Json I = Json::array(); for (uint32_t i : m.indices) I.push(Json((double)i)); o.set("I", I);
  return o;
}
static Json p2(const P2& p) { Json o = Json::object(); o.set("x", p.x); o.set("z", p.z); return o; }
static Json resJson(const StairwayResult& r) {
  Json fl = Json::array(), ld = Json::array();
  for (const auto& f : r.flights) {
    Json o = Json::object();
    o.set("foot", p2(f.foot)); o.set("head", p2(f.head)); o.set("y0", f.y0); o.set("y1", f.y1); o.set("tx", f.tx); o.set("tz", f.tz); o.set("nx", f.nx); o.set("nz", f.nz);
    o.set("half", f.half); o.set("run", f.run); o.set("steps", f.steps); o.set("riser", f.riser); o.set("copingY", f.copingY);
    fl.push(o);
  }
  for (const auto& l : r.landings) {
    Json o = Json::object();
    o.set("at", p2(l.at)); o.set("y", l.y); o.set("tx", l.tx); o.set("tz", l.tz); o.set("nx", l.nx); o.set("nz", l.nz); o.set("half", l.half); o.set("halfLong", l.halfLong);
    o.set("end", l.terrace ? Json(std::string("terrace")) : Json());
    ld.push(o);
  }
  Json o = Json::object(); o.set("flights", fl); o.set("landings", ld);
  return o;
}

int main(int argc, char** argv) {
  tune::apply({{"tower.TOWER_SHEETS", 0}});   // (curtain walls of flat strips, as the old game has them)
  const std::string path = argc > 1 ? argv[1] : "runtime/tests/golden/stairway.jsonl";
  golden::Lines gf(path);
  if (!gf) { std::printf("FAIL no golden %s\n", path.c_str()); return 1; }
  std::string line;
  long cases = 0, bad = 0, verts = 0;
  auto fail = [&](const std::string& n, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s: %s\n", n.c_str(), d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string name = g["name"].s;
    cases++;
    if (name == "sfTable") {
      const auto t = lyon::SF_STAIRWAYS();
      const auto it = t.find("Lyon Street");
      if (it == t.end() || it->second.width.value_or(-1) != g["width"].n || !it->second.decorate) fail(name, "table");
      continue;
    }
    MeshBuilder m;
    StairwayResult res;
    if (name == "lyonStreetSteps") lyon::lyonStreetSteps(m);
    else {
      std::vector<StairPoint> pts;
      for (const Json& p : g["path"].a) pts.push_back({p["x"].n, p["z"].n, p["y"].n});
      const std::string sn = g["style"].s;
      StairwayStyle st;
      if (sn == "lyon") st = lyon::LYON_STYLE();
      else if (sn == "quay") st = lyon::QUAY_STAIR_STYLE();
      else if (sn == "centre") { st.riser = 0.15; st.maxRisers = 6; st.centreRail = true; st.cheek = 0; st.newels = true; st.landing = 2.4; st.material = "granite"; }
      res = stairway(m, pts, g["width"].n, st);
      if (g["decorate"].b) lyon::decorateLyon(m, res);
      if (std::string d = jsonDiff(g["res"], resJson(res)); !d.empty()) fail(name, "res " + d);
    }
    verts += m.vertexCount();
    if (std::string d = jsonDiff(g["mesh"], meshJson(m)); !d.empty()) fail(name, d);
  }
  std::printf("stairway       %ld cases  %ld vertices  %ld failed\n", cases, verts, bad);
  return bad ? 1 : 0;
}
