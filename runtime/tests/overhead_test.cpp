// overhead test: runtime/geo/overhead.hpp (render/overhead.ts OverheadLines.addRails) against golden/out/overhead-<city>.jsonl (golden/overhead.ts): per tile with electric tram track, the rails
// that drew (id, vertex/index counts, weighted sums, and the vertex streams of the first two). Terrain = the golden's analytic HEIGHT, blocked = its analytic BLOCKED (poles shifted along the line).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/overhead_test.cpp -o runtime/build/overhead_test
//   runtime/build/overhead_test sf-mini        (from the repo root; porte-versailles-mini, san-francisco too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "overhead.hpp"
#include "layers.hpp"

using namespace geo;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static bool BLOCKED(double x, double z) { return std::fmod(std::floor(x * 0.37 + z * 0.11), 5.0) == 0; }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "sf-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const double TILE = index["tile"].n;
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/overhead-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, tilesN = 0, bad = 0, railsN = 0, tris = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string k = g["tile"].s;
    const size_t c = k.find(',');
    const double tx = std::strtod(k.substr(0, c).c_str(), nullptr), tz = std::strtod(k.substr(c + 1).c_str(), nullptr);
    const std::string f = dir + k.substr(0, c) + "_" + k.substr(c + 1) + ".json";
    if (!std::ifstream(f)) { fail(k, "file", "missing"); continue; }
    const TileData t = adaptTile(Json::parse(readFile(f)), idx);
    tilesN++;
    const auto res = overhead::overheadRails(t.rails, true, tx, tz, TILE, HEIGHT, BLOCKED);
    railsN += (long)res.size();
    checks++;
    if (g["rails"].a.size() != res.size()) { fail(k, "rails", "want " + std::to_string(g["rails"].a.size()) + " got " + std::to_string(res.size())); continue; }
    for (size_t i = 0; i < res.size(); i++) {
      const Json& gr = g["rails"][i];
      const MeshBuilder& m = res[i].mesh;
      tris += (long)m.indices.size() / 3;
      checks += 3;
      if (gr["id"].n != res[i].id || gr["nv"].n != (double)m.vertexCount() || gr["ni"].n != (double)m.indices.size()) { fail(k, "counts", "id/nv/ni"); continue; }
      Json sm = Json::object();
      sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
      if (std::string d = jsonDiff(gr["sums"], sm, 1e-9); !d.empty()) fail(k, "sums", d);
      if (gr.has("mesh")) {
        Json mj = Json::object();
        mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("U", numArr(m.uvs)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
        checks++;
        if (std::string d = jsonDiff(gr["mesh"], mj); !d.empty()) fail(k, "mesh", d);
      }
    }
  }
  std::printf("overhead %s: %ld tiles, %ld checks, %ld failed (%ld rails, %ld triangles)\n", city.c_str(), tilesN, checks, bad, railsN, tris);
  return bad || checks == 0 ? 1 : 0;
}
