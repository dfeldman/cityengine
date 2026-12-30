// Compares runtime/geo/roses.hpp (roses.ts) and runtime/geo/flower_gardens.hpp (flower-gardens.ts) with the golden from runtime/golden/roses.ts.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/roses_test.cpp -o runtime/build/roses_test && runtime/build/roses_test [golden.jsonl]
// Floats within EPS (1e-9), indices exact. Prints the first FAIL_SHOW mismatches, a per-kind tally and `N cases, F failed`; exit 1 on failure.
#include <cstdio>
#include <fstream>
#include <map>
#include "compare.hpp"
#include "golden.hpp"
#include "flower_gardens.hpp"
#include "boulevard_furniture.hpp"

using namespace geo;
using namespace geo::rose;
static constexpr double EPS = 1e-9;
static constexpr int FAIL_SHOW = 10;

static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json meshJ(const MeshBuilder& m) {
  Json o = Json::object();
  o.set("P", numArr(m.positions)); o.set("N", numArr(m.normals)); o.set("U", numArr(m.uvs)); o.set("C", numArr(m.colors)); o.set("I", idxArr(m.indices));
  return o;
}
static V3 v3(const Json& j) { return {j[0].n, j[1].n, j[2].n}; }
static std::vector<rose::Point> ringOf(const Json& j) { std::vector<rose::Point> r; for (const Json& p : j.a) r.push_back({p["x"].n, p["z"].n}); return r; }
static Json pt(const rose::Point& p) { Json o = Json::object(); o.set("x", Json(p.x)); o.set("z", Json(p.z)); return o; }
static Flower flowerOf(const std::string& s) { return s == "rose" ? Flower::Rose : s == "dahlia" ? Flower::Dahlia : s == "tulip" ? Flower::Tulip : Flower::Iris; }
static bool isNum(const Json& j) { return j.type == Json::Num; }
static const HeightFn YF = [](double x, double z) { return 0.01 * x - 0.02 * z + 1; };

int main(int argc, char** argv) {
  golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/roses.jsonl");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  std::string line;
  std::map<std::string, std::pair<int, int>> tally;
  int cases = 0, failed = 0, shown = 0;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    const std::string k = j["k"].s, label = j["name"].s;
    const Json& in = j["in"];
    std::string err;
    MeshBuilder m, m2;
    if (k == "shape") {
      const RoseBedShape sh = roseBedShape(ringOf(in["ring"]));
      Json o = Json::object();
      o.set("role", Json(std::string(sh.role == Role::Roses ? "roses" : sh.role == Role::Border ? "border" : "lawn")));
      o.set("width", Json(sh.width));
      Json sp = Json::array(); sp.push(pt(sh.spine[0])); sp.push(pt(sh.spine[1])); o.set("spine", sp);
      o.set("area", Json(sh.area));
      err = jsonDiff(j["shape"], o, EPS, "shape");
    } else {
      if (k == "bush") {
        const double s = in[2].n;  // the golden's y was R(0,2) and h R(0.5,0.9): recorded in in[3], in[4]
        roseBush(m, in[0].n, in[3].n, in[1].n, in[4].n, varietyOf(s), s);
      } else if (k == "standard") {
        const double s = in[2].n;
        if (isNum(in[4])) standardRose(m, in[0].n, 0.3, in[1].n, varietyOf(s), s, in[3].b, in[4].n); else standardRose(m, in[0].n, 0.3, in[1].n, varietyOf(s), s, in[3].b);
      } else if (k == "climber") {
        const double s = in[2].n;
        if (isNum(in[3])) climber(m, in[0].n, 0.2, in[1].n, varietyOf(s), s, in[3].n, in[4].b); else climber(m, in[0].n, 0.2, in[1].n, varietyOf(s), s);
      } else if (k == "tstd") {
        TopiaryOpts o; if (isNum(in[4])) o.seed = in[4].n;
        topiaryStandard(m, in[0].n, 0.2, in[1].n, in[2].n, in[3].n, {0.05, 0.11, 0.055}, {0.17, 0.13, 0.1}, o);
      } else if (k == "swag") {
        if (isNum(in[3])) swag(m, v3(in[0]), v3(in[1]), varietyOf(in[2].n), in[3].n); else swag(m, v3(in[0]), v3(in[1]), varietyOf(in[2].n));
      } else if (k == "pergola") {
        const rose::Point a{in[0]["x"].n, in[0]["z"].n}, b{in[1]["x"].n, in[1]["z"].n};
        if (in[3].type == Json::Arr) pergola(m, a, b, YF, in[2].n, in[3][0].n, in[3][1].n); else pergola(m, a, b, YF, in[2].n);
      } else if (k == "bed" || k == "rosebed") {
        const std::vector<rose::Point> ring = ringOf(in["ring"]);
        const RoseBedShape sh = roseBedShape(ring);
        const Json& rc = in["rect"];
        const bool withY = in["y"].b;
        const double s = in["seed"].n;
        if (k == "bed") {
          const Flower fl = flowerOf(in["flower"].s);
          flowerBed(m, fl, ring, sh, s, rc[0].n, rc[1].n, rc[2].n, rc[3].n, withY ? YF : ZERO_Y);
          flowerBorder(m2, fl, ring, s + 100, rc[0].n, rc[1].n, rc[2].n, rc[3].n, withY ? YF : ZERO_Y);
        } else {
          roseBed(m, ring, sh, s, rc[0].n, rc[1].n, rc[2].n, rc[3].n, withY ? YF : ZERO_Y);
          roseBorder(m2, ring, s, rc[0].n, rc[1].n, rc[2].n, rc[3].n, withY ? YF : ZERO_Y);
        }
      } else if (k == "layout") {
        GardenLayout o; o.flower = flowerOf(in["flower"].s);
        const Json& oj = in["o"];
        if (oj.has("across")) o.across = oj["across"].b;
        if (oj.has("turn")) o.turn = oj["turn"].n;
        if (oj.has("seed")) o.seed = oj["seed"].n;
        if (oj.has("bed")) o.bed = oj["bed"].n;
        if (oj.has("walk")) o.walk = oj["walk"].n;
        if (oj.has("margin")) o.margin = oj["margin"].n;
        if (oj.has("cross")) o.cross = oj["cross"].n;
        if (oj.has("crossW")) o.crossW = oj["crossW"].n;
        if (oj.has("ground") && oj["ground"].s == "gravel") o.ground = GroundKind::Gravel;
        layoutGarden(m, ringOf(in["ring"]), o);
      }
      err = jsonDiff(j["mesh"], meshJ(m), EPS, "mesh");
      if (err.empty() && j.has("border")) err = jsonDiff(j["border"], meshJ(m2), EPS, "border");
    }
    cases++; tally[k].first++;
    if (!err.empty()) { failed++; tally[k].second++; if (shown++ < FAIL_SHOW) std::printf("FAIL %s %s: %s\n", k.c_str(), label.c_str(), err.c_str()); }
  }
  for (auto& t : tally) std::printf("  %-9s %5d cases, %d failed\n", t.first.c_str(), t.second.first, t.second.second);
  std::printf("%d cases, %d failed\n", cases, failed);
  return failed ? 1 : 0;
}
