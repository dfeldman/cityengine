// building_ivy test: runtime/geo/building_ivy.hpp (src/render/building-ivy.ts hasIvy / buildingIvy + landmarks/ivy.ts ivyWall) against golden/out/building-ivy-<city>.jsonl (golden/building-ivy.ts):
// every tile's real buildings (id, ring, style) with the golden's fixed stand-ins for what the city supplies (groundAt, streetOf, clear, height, noShops), at the golden's multiplier.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/building_ivy_test.cpp -o runtime/build/building_ivy_test
//   runtime/build/building_ivy_test paris-centre       (from the repo root; sf-mini too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "building_ivy.hpp"
#include "layers.hpp"

using namespace geo;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static bool CLEAR(double x, double z) { return jsSin(3.1 * x + 1.7 * z) > -0.8; }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json sumsOf(const MeshBuilder& m) {
  Json s = Json::object();
  s.set("P", wsum(m.positions)); s.set("N", wsum(m.normals)); s.set("U", wsum(m.uvs)); s.set("C", wsum(m.colors)); s.set("I", wsumI(m.indices));
  return s;
}
static Json fullOf(const MeshBuilder& m) {
  Json s = Json::object();
  s.set("P", numArr(m.positions)); s.set("N", numArr(m.normals)); s.set("U", numArr(m.uvs)); s.set("C", numArr(m.colors)); s.set("I", idxArr(m.indices));
  return s;
}
static std::vector<P2> ringOf(const std::vector<double>& flat) { std::vector<P2> r; for (size_t i = 0; i + 1 < flat.size(); i += 2) r.push_back({flat[i], flat[i + 1]}); return r; }
static void run(MeshBuilder& out, double id, const std::string& style, const std::vector<P2>& ring) {
  ivy::buildingIvy(out, id, style, ring, 2.16, 6 + std::fmod(id, 13), std::fmod(id, 2) == 0, [id](int i) { return std::fmod(id + 7 * i, 3) == 0; },
                   [](double x, double z) { return HEIGHT(x, z); }, [](double x, double z) { return CLEAR(x, z); });
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "paris-centre";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  TileMap tiles;
  for (const Json& t : index["tiles"].a) {
    const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(f)) continue;
    tiles[tileKeyStr(t["tx"].n, t["ty"].n)] = adaptTile(Json::parse(readFile(f)), idx);
  }
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/building-ivy-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, tilesN = 0, bad = 0, tris = 0, walls = 0, nb = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  gf.next(line); ivy::IVY_MULT = gf.rec(line)["mult"].n;
  std::vector<P2> first; bool haveFirst = false;
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string k = g["tile"].s;
    MeshBuilder out; long n = 0;
    if (k == "picks") {
      // the golden's `first` ring: the first building of the first tile (sorted keys) that has ivy: recomputed below from the same walk
      for (auto& kv : tiles) {
        for (const PackedBuilding& b : kv.second.buildings) if (b.ring.size() >= 6 && ivy::hasIvy(b.id, b.style)) { first = ringOf(b.ring); haveFirst = true; break; }
        if (haveFirst) break;
      }
      for (const auto& kv : ivy::IVY_PICKS()) run(out, (double)kv.first, "brick", first);
      n = (long)ivy::IVY_PICKS().size();
    } else {
      auto it = tiles.find(k);
      if (it == tiles.end()) { fail(k, "tile", "missing"); continue; }
      for (const PackedBuilding& b : it->second.buildings) {
        if (b.ring.size() < 6 || !ivy::hasIvy(b.id, b.style)) continue;
        const size_t t0 = out.indices.size();
        run(out, b.id, b.style, ringOf(b.ring));
        if (out.indices.size() > t0) n++;
      }
      tilesN++;
    }
    checks += 3; nb += n;
    if (g["n"].n != (double)n) fail(k, "n", "buildings with ivy");
    if (g["nv"].n != (double)out.vertexCount() || g["ni"].n != (double)out.indices.size()) fail(k, "counts", "nv/ni");
    if (std::string d = jsonDiff(g["sums"], sumsOf(out), 1e-9); !d.empty()) fail(k, "sums", d);
    if (g.has("mesh")) { checks++; if (std::string d = jsonDiff(g["mesh"], fullOf(out)); !d.empty()) fail(k, "mesh", d); }
    tris += (long)out.indices.size() / 3;
  }
  (void)walls;
  std::printf("building_ivy %s: %ld tiles, %ld buildings, %ld checks, %ld failed (%ld triangles)\n", city.c_str(), tilesN, nb, checks, bad, tris);
  return bad || checks == 0 ? 1 : 0;
}
