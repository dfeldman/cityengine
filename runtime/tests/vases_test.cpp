// vases test: runtime/geo/vases.hpp (render/vases.ts) against golden/out/vases.jsonl (golden/vases.ts): the showcase, each kind x material x near/far, the kind-from-name rule,
// and the constructor's placement + per-cell merge over public/landmarks/versailles-vases.json (analytic HEIGHT). Whole vertex streams for the first three meshes.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/vases_test.cpp -o runtime/build/vases_test ; runtime/build/vases_test   (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "vases.hpp"

using namespace geo;
using namespace geo::vases;

static double HEIGHT(double x, double z) { return 100 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json summary(const MeshBuilder& m, bool full) {
  Json o = Json::object(); o.set("nv", (double)m.vertexCount()); o.set("ni", (double)m.indices.size());
  Json s = Json::object(); s.set("P", wsum(m.positions)); s.set("N", wsum(m.normals)); s.set("U", wsum(m.uvs)); s.set("C", wsum(m.colors)); s.set("I", wsumI(m.indices)); o.set("sums", s);
  if (full) { Json q = Json::object(); q.set("P", numArr(m.positions)); q.set("N", numArr(m.normals)); q.set("U", numArr(m.uvs)); q.set("C", numArr(m.colors)); q.set("I", idxArr(m.indices)); o.set("mesh", q); }
  return o;
}
static Kind kindOf(const std::string& s) { return s == "campana" ? Kind::campana : s == "urn" ? Kind::urn : Kind::handled; }
static const char* kindName(Kind k) { return k == Kind::campana ? "campana" : k == Kind::urn ? "urn" : "handled"; }

int main() {
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/vases.jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  const std::vector<Entry> entries = parseEntries(Json::parse(readFile("public/landmarks/versailles-vases.json")));
  const LatLon origin{48.8044, 2.1269};
  std::string line; long checks = 0, bad = 0, cases = 0, tris = 0, vasesN = 0;
  auto fail = [&](const std::string& c, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", c.c_str(), what, d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line); const std::string c = g["case"].s; cases++;
    if (c == "showcase") {
      MeshBuilder m; vaseShowcase(m); checks++; tris += (long)m.indices.size() / 3;
      if (std::string d = jsonDiff(g, [&] { Json j = summary(m, true); j.set("case", c); return j; }()); !d.empty()) fail(c, "mesh", d);
    } else if (c.rfind("vase:", 0) == 0) {
      const Json& a = g["args"];
      MeshBuilder m;
      VaseOpts o; o.far = a[6].b; if (a[7].type == Json::Num) o.turnDeg = a[7].n;
      const Material mat = materialOf(a[5].s);
      vase(m, a[0].n, a[1].n, a[2].n, a[3].n, kindOf(a[4].s), mat, o); checks++; tris += (long)m.indices.size() / 3; vasesN++;
      Json want = Json::object(); for (const char* k : {"nv", "ni", "sums"}) want.set(k, g[k]);
      if (g.has("mesh")) want.set("mesh", g["mesh"]);
      if (std::string d = jsonDiff(want, summary(m, g.has("mesh"))); !d.empty()) fail(c, "mesh", d);
    } else if (c == "kind") {
      const std::string nm = g["name"].s; const bool has = g["name"].type == Json::Str;
      const Kind k = vaseKindFor(has ? &nm : nullptr, materialOf(g["mat"].s)); checks++;
      if (g["kind"].s != kindName(k)) fail(c, "kind", nm + ": want " + g["kind"].s + " got " + kindName(k));
    } else if (c.rfind("cells:", 0) == 0) {
      std::optional<Box> box; if (g["box"].type == Json::Obj) box = Box{g["box"]["x0"].n, g["box"]["x1"].n, g["box"]["z0"].n, g["box"]["z1"].n};
      const CellsOut r = buildCells(entries, origin, HEIGHT, box);
      checks += 3;
      if ((double)r.positions.size() != g["count"].n) fail(c, "count", std::to_string(r.positions.size()));
      Json pj = Json::array(); for (const Placed& p : r.positions) { Json q = Json::array(); q.push(Json(p.x)); q.push(Json(p.z)); q.push(Json(p.id)); pj.push(q); }
      if (std::string d = jsonDiff(g["positions"], pj); !d.empty()) fail(c, "positions", d);
      Json cj = Json::array();
      for (const Cell& cl : r.cells) { Json q = Json::object(); q.set("key", cl.key); q.set("cx", cl.cx); q.set("cz", cl.cz); q.set("near", summary(cl.near, false)); q.set("far", summary(cl.far, false)); cj.push(q); tris += (long)(cl.near.indices.size() + cl.far.indices.size()) / 3; }
      if (std::string d = jsonDiff(g["cells"], cj); !d.empty()) fail(c, "cells", d);
      vasesN += (long)r.positions.size();
    }
  }
  std::printf("vases: %ld cases, %ld checks, %ld failed (%ld vases built, %ld triangles)\n", cases, checks, bad, vasesN, tris);
  return bad || checks == 0 ? 1 : 0;
}
