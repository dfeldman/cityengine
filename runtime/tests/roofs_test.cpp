// Compares geo:: roofs with the golden JS output written by runtime/golden/roofs.ts.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo runtime/tests/roofs_test.cpp -o runtime/build/roofs_test && runtime/build/roofs_test [runtime/tests/golden/roofs.jsonl]
// Streams are compared in order: counts and indices exact, floats within EPS. JSON null (JS NaN/Infinity) matches any
// non-finite value. Prints the first FAIL_SHOW mismatches and `N cases, F failed`; exit code 1 on failure.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "json.hpp"
#include "golden.hpp"
#include "roofs.hpp"

using geo::Json;
static const double EPS = 1e-9;
static const int FAIL_SHOW = 10;
static int shown = 0, curCase = 0;
static bool caseFailed = false;

static void mism(const std::string& what, long idx, const std::string& e, const std::string& a) {
  caseFailed = true;
  if (shown++ < FAIL_SHOW) std::printf("case %d: %s [%ld]: expected %s, got %s\n", curCase, what.c_str(), idx, e.c_str(), a.c_str());
}
static std::string fmt(double v) { char b[64]; std::snprintf(b, sizeof b, "%.17g", v); return b; }
static std::string fmtJ(const Json& j) { return j.isNull() ? "null" : j.type == Json::Bool ? (j.b ? "true" : "false") : fmt(j.n); }

static bool numEq(const Json& e, double a) {
  if (e.isNull()) return !std::isfinite(a);
  return std::isfinite(a) && std::fabs(e.n - a) <= EPS;
}
static void cmpNum(const std::string& what, long idx, const Json& e, double a) {
  if (!numEq(e, a)) mism(what, idx, fmtJ(e), fmt(a));
}
static void cmpStream(const std::string& what, const Json& e, const std::vector<double>& a) {
  if (e.size() != a.size()) { mism(what + " count", -1, std::to_string(e.size()), std::to_string(a.size())); return; }
  for (size_t i = 0; i < a.size(); i++) if (!numEq(e[i], a[i])) { mism(what, (long)i, fmtJ(e[i]), fmt(a[i])); return; }
}
static void cmpIdx(const Json& e, const std::vector<uint32_t>& a) {
  if (e.size() != a.size()) { mism("I count", -1, std::to_string(e.size()), std::to_string(a.size())); return; }
  for (size_t i = 0; i < a.size(); i++) if (e[i].num(-1) != (double)a[i]) { mism("I", (long)i, fmtJ(e[i]), std::to_string(a[i])); return; }
}
static void cmpRing(const std::string& what, const Json& e, const geo::Ring& a) {
  if (e.size() != a.size()) { mism(what + " count", -1, std::to_string(e.size()), std::to_string(a.size())); return; }
  for (size_t i = 0; i < a.size(); i++) {
    if (!numEq(e[i]["x"], a[i].x)) { mism(what + ".x", (long)i, fmtJ(e[i]["x"]), fmt(a[i].x)); return; }
    if (!numEq(e[i]["z"], a[i].z)) { mism(what + ".z", (long)i, fmtJ(e[i]["z"]), fmt(a[i].z)); return; }
  }
}

static double nv(const Json& j) { return j.type == Json::Num ? j.n : std::numeric_limits<double>::quiet_NaN(); }  // null = NaN
static geo::Ring toRing(const Json& j) {
  geo::Ring r;
  for (size_t i = 0; i < j.size(); i++) r.push_back({nv(j[i]["x"]), nv(j[i]["z"])});
  return r;
}
static geo::Colour toColour(const Json& j) { return {nv(j[0]), nv(j[1]), nv(j[2])}; }

int main(int argc, char** argv) {
  geo::golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/roofs.jsonl");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  std::string line;
  int cases = 0, fails = 0;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    curCase = cases++;
    caseFailed = false;

    const geo::Ring ring = toRing(j["ring"]);
    std::vector<geo::Ring> holes;
    for (size_t i = 0; i < j["holes"].size(); i++) holes.push_back(toRing(j["holes"][i]));
    geo::RoofSpec spec;
    const Json& js = j["spec"];
    spec.shape = js["shape"].str();
    spec.y = nv(js["y"]);
    spec.height = nv(js["height"]);
    if (js.has("direction") && !js["direction"].isNull()) spec.direction = js["direction"].n;
    spec.colour = toColour(js["colour"]);
    spec.walled = js["walled"].type == Json::Bool && js["walled"].b;

    geo::MeshBuilder out;
    const double reached = holes.empty() ? geo::buildRoof(out, ring, spec) : geo::buildRoofAroundCourts(out, ring, holes, spec);
    if (!j["rs"].isNull() && !j["ctx"].isNull()) {
      geo::Roofscape rs;
      const Json& jr = j["rs"];
      rs.chimneys = jr["chimneys"].b;
      rs.dormers = jr["dormers"].b;
      rs.waterTanks = jr["waterTanks"].type == Json::Bool && jr["waterTanks"].b;
      if (jr.has("pots") && !jr["pots"].isNull()) rs.pots = jr["pots"].str();
      geo::RoofscapeContext ctx;
      const Json& jc = j["ctx"];
      ctx.wall = toColour(jc["wall"]);
      ctx.bayWidth = nv(jc["bayWidth"]);
      if (!jc["dormerUV"].isNull()) { const Json& u = jc["dormerUV"]; ctx.dormerUV = geo::DormerUV{u["u0"].n, u["v0"].n, u["u1"].n, u["v1"].n}; }
      ctx.seed = nv(jc["seed"]);
      if (jc.has("levels") && !jc["levels"].isNull()) ctx.levels = jc["levels"].n;
      geo::RoofSpec s2 = spec;
      if (reached <= spec.y + 0.01) { s2.shape = "flat"; s2.height = 0; }
      geo::addRoofscape(out, ring, s2, rs, ctx);
    }

    cmpNum("reached", -1, j["reached"], reached);
    const Json& m = j["mesh"];
    cmpStream("P", m["P"], out.positions);
    cmpStream("N", m["N"], out.normals);
    cmpStream("U", m["U"], out.uvs);
    cmpStream("C", m["C"], out.colors);
    cmpIdx(m["I"], out.indices);

    const Json& d = j["data"];
    const double insets[3] = {0.4, 1.2, 3};
    for (int k = 0; k < 3; k++) {
      const double by = insets[k];
      const geo::Ring ir = geo::roofs::insetRing(ring, by);
      cmpNum("inset.by", k, d["inset"][k][0], by);
      cmpRing("inset" + std::to_string(k), d["inset"][k][1], ir);
      const bool v = geo::insetValid(ring, ir);
      if (d["valid"][k].b != v) mism("valid", k, d["valid"][k].b ? "true" : "false", v ? "true" : "false");
      const auto sf = geo::safeInset(ring, by);
      if (d["safe"][k].isNull() != !sf) mism("safe null", k, d["safe"][k].isNull() ? "null" : "ring", sf ? "ring" : "null");
      else if (sf) cmpRing("safe" + std::to_string(k), d["safe"][k], *sf);
    }
    cmpNum("size", -1, d["size"], geo::ringSize(ring));
    cmpNum("dir", -1, d["dir"], geo::longestEdgeDirection(ring));
    cmpNum("kind", -1, d["kind"], geo::roofKindOf(ring, spec));
    if (caseFailed) fails++;
  }
  std::printf("%d cases, %d failed\n", cases, fails);
  return fails ? 1 : 0;
}
