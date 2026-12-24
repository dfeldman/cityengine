// shore test: port/geo/shore.hpp (render/shore.ts buildShore, shoreDistance, beachTint, riprapTint, revetmentBand, and city.ts's revetment filing) against golden/out/shore-<city>.jsonl
// (golden/shore.ts): the coastline index, 1000 sample points (distance + the two tints) and the per-tile revetment ribbons.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/geo -Iport/tests port/tests/shore_test.cpp -o port/build/shore_test
//   port/build/shore_test san-francisco        (from the repo root; sf-mini = no sea, null index)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "shore.hpp"

using namespace geo;
using namespace geo::shore;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static std::vector<ShorePoint> pts(const Json& flat) { std::vector<ShorePoint> o; for (size_t i = 0; i + 1 < flat.a.size(); i += 2) o.push_back({flat.a[i].n, flat.a[i + 1].n}); return o; }

#ifdef __linux__
static constexpr double REV_EPS = 1e-8;   // (sums over a whole tile against a golden made on a Mac, whose libm rounds otherwise)
#else
static constexpr double REV_EPS = 1e-9;
#endif
int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "san-francisco";
  const Json index = Json::parse(readFile("public/cities/" + city + "/v3/index.json"));
  std::ifstream gf(std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/shore-" + city + ".jsonl");
  if (!gf) { std::printf("FAIL no golden\n"); return 1; }
  std::vector<std::vector<ShorePoint>> rings;
  for (const Json& a : index["legacy"]["water"].a) {
    if (!(a["sea"].type == Json::Bool && a["sea"].b)) continue;
    rings.push_back(pts(a["ring"]));
    for (const Json& h : a["holes"].a) rings.push_back(pts(h));
  }
  ShoreBox box{index["box"]["x0"].n, index["box"]["x1"].n, index["box"]["z0"].n, index["box"]["z1"].n};
  const std::optional<ShoreIndex> shore = rings.empty() ? std::nullopt : buildShore(rings, &box);
  std::vector<ShoreWall> walls;
  for (const Json& w : index["legacy"]["walls"].a) {
    ShoreWall sw; for (const Json& v : w["points"].a) sw.points.push_back(v.n);
    sw.sea = w["sea"].type == Json::Bool && w["sea"].b; sw.railing = w["railing"].type == Json::Str && !w["railing"].s.empty();
    walls.push_back(std::move(sw));
  }
  const double TILE = index["tile"].n;
  const RevetmentMap filed = revetmentFiling(shore, walls, [&](double x, double z) { return jsNumberToString(std::floor(x / TILE)) + "," + jsNumberToString(std::floor(z / TILE)); });
  const C3 SAND{0.64, 0.65, 0.72};
  long checks = 0, bad = 0, qn = 0, revs = 0;
  auto fail = [&](const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s: %s\n", what, d.c_str()); };
  std::string line;
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    checks++;
    if (g.has("head")) {
      const Json& h = g["head"];
      if ((h["has"].b) != shore.has_value()) { fail("head", "has"); continue; }
      if (!shore) continue;
      double nseg = 0, s = 0;
      for (size_t i = 0; i < shore->cells.size(); i++) { nseg += shore->cells[i].size() / 4; s += wsum(shore->cells[i]) * (double)((i % 13) + 1); }
      Json m = Json::object(); m.set("has", Json(true)); m.set("nx", Json((double)shore->nx)); m.set("nz", Json((double)shore->nz)); m.set("x0", Json(shore->x0)); m.set("z0", Json(shore->z0)); m.set("nseg", Json(nseg)); m.set("sums", Json(s));
      if (auto d = jsonDiff(h, m, 1e-9); !d.empty()) fail("head", d);
    } else if (g.has("q")) {
      qn++;
      const Json& q = g["q"]; const double x = q.a[0].n, z = q.a[1].n;
      const double d = shoreDistance(*shore, x, z);
      const C3 t = beachTint(SAND, d, x, z), rr = riprapTint(x, z, q.a[5].n);
      Json m = Json::array(); m.push(Json(x)); m.push(Json(z)); m.push(Json(d));
      Json tj = Json::array(); for (double v : t) tj.push(Json(v));
      Json rj = Json::array(); for (double v : rr) rj.push(Json(v));
      m.push(tj); m.push(rj); m.push(q.a[5]);
      if (auto df = jsonDiff(q, m, 1e-9); !df.empty()) fail("q", df);
    } else if (g.has("rev")) {
      revs++;
      const Json& rv = g["rev"]; const std::string tile = rv["tile"].s;
      auto it = filed.find(tile);
      if (it == filed.end()) { fail("rev", "tile not filed " + tile); continue; }
      Json runs = Json::array();
      std::vector<double> P, C, I;
      for (const auto& r : it->second) {
        double sx = 0, sz = 0; for (const auto& p : r) { sx += p.x; sz += p.z; }
        Json e = Json::array(); e.push(Json((double)r.size())); e.push(Json(sx)); e.push(Json(sz)); runs.push(e);
        revetmentBand(r, 0.025, [&](double x, double y, double z, const C3& c) { int i = (int)P.size() / 3; P.push_back(x); P.push_back(y); P.push_back(z); C.push_back(c[0]); C.push_back(c[1]); C.push_back(c[2]); return i; },
                      [&](int a, int b, int c) { I.push_back(a); I.push_back(b); I.push_back(c); });
      }
      Json m = Json::object(); m.set("tile", Json(tile)); m.set("runs", runs); m.set("nv", Json((double)P.size() / 3)); m.set("ni", Json((double)I.size()));
      m.set("P", Json(wsum(P))); m.set("C", Json(wsum(C))); m.set("I", Json(wsum(I)));
      if (auto d = jsonDiff(rv, m, REV_EPS); !d.empty()) fail("rev", tile + " " + d);
    }
  }
  size_t nfiled = filed.size();
  checks++;
  if ((long)nfiled != revs) fail("rev", "tile count want " + std::to_string(revs) + " got " + std::to_string(nfiled));
  std::printf("shore %s: %ld checks, %ld samples, %ld revetment tiles, %ld mismatch\n", city.c_str(), checks, qn, revs, bad);
  return bad ? 1 : 0;
}
