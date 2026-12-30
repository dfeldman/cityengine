// paris houses test: runtime/geo/mansard_houses.hpp (render/paris-houses.ts parisHousesLayer.build -> drawHouse) against golden/out/houses-<city>.jsonl
// (golden/paris-houses.ts): for every tile with a `parishouse` of its own, the house count, the vertex count after each house, the mesh's weighted sums
// and (the first two tiles, or all with full=1) its vertex streams. The terrain is the golden's analytic HEIGHT.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/paris_houses_test.cpp -o runtime/build/paris_houses_test
//   runtime/build/paris_houses_test versailles-mini        (from the repo root; sevres-mini, paris-centre too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "mansard_houses.hpp"
#include "layers.hpp"

using namespace geo;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "versailles-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  TileMap tiles;
  for (const Json& t : index["tiles"].a) {
    const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(f)) continue;
    tiles[tileKeyStr(t["tx"].n, t["ty"].n)] = adaptTile(Json::parse(readFile(f)), idx);
  }
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/houses-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, tilesN = 0, bad = 0, tris = 0, housesN = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string k = g["tile"].s;
    Near near;
    if (!nearOf(tiles, k, near, [&](const std::string& kk) { return tiles.count(kk) > 0; })) { fail(k, "near", "nearOf failed"); continue; }
    tilesN++;
    std::vector<const PackedBuilding*> own;
    for (const PackedBuilding& b : near.tile->buildings) own.push_back(&b);
    std::vector<size_t> hv;
    const houses::TileResult res = houses::buildTile(own, near.buildings, near.edges, HEIGHT, &hv);
    checks++;
    if ((double)res.houses != g["houses"].n) { fail(k, "houses", "want " + jsNumberToString(g["houses"].n) + " got " + std::to_string(res.houses)); continue; }
    housesN += res.houses;
    Json hj = Json::array(); for (size_t v : hv) hj.push(Json((double)v));
    checks++;
    if (std::string d = jsonDiff(g["hv"], hj); !d.empty()) fail(k, "hv", d);
    const MeshBuilder& m = res.mesh;
    tris += (long)m.indices.size() / 3;
    Json sm = Json::object();
    sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
    checks += 2;
    if ((double)g["nv"].n != (double)m.vertexCount() || g["ni"].n != (double)m.indices.size()) fail(k, "counts", "nv/ni");
    if (std::string d = jsonDiff(g["sums"], sm, 1e-9); !d.empty()) fail(k, "sums", d);
    if (g.has("mesh")) {
      Json mj = Json::object();
      mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("U", numArr(m.uvs)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
      checks++;
      if (std::string d = jsonDiff(g["mesh"], mj, 1e-9); !d.empty()) fail(k, "mesh", d);
    }
  }
  std::printf("paris_houses %s: %ld tiles, %ld checks, %ld failed (%ld houses, %ld triangles)\n", city.c_str(), tilesN, checks, bad, housesN, tris);
  return bad || checks == 0 ? 1 : 0;
}
