// street_mosaics test: runtime/geo/street_mosaics.hpp (src/render/street-mosaics.ts StreetMosaics.build) against golden/out/street-mosaics-<city>.jsonl (golden/street-mosaics.ts):
// every tile with a piece: its vertex / index counts, weighted sums and (the first two tiles, or all with full=1) the vertex streams. The terrain is the golden's analytic HEIGHT;
// the atlas's cell UVs are runtime/assets/mosaics/atlas.json (tools/mosaics-atlas.mjs); the town halls come from places/street-mosaics.json projected from the city's origin.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/street_mosaics_test.cpp -o runtime/build/street_mosaics_test
//   runtime/build/street_mosaics_test paris-centre       (from the repo root; cite-mini too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "street_mosaics.hpp"
#include "layers.hpp"

using namespace geo;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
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

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "paris-centre";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const double T = index["tile"].n;
  TileMap tiles;
  for (const Json& t : index["tiles"].a) {
    const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(f)) continue;
    tiles[tileKeyStr(t["tx"].n, t["ty"].n)] = adaptTile(Json::parse(readFile(f)), idx);
  }
  const Projection pr({index["origin"]["lat"].n, index["origin"]["lon"].n});
  const std::vector<mosaics::Given> given = mosaics::givenOf(Json::parse(readFile("runtime/data/cities/paris-centre/places/street-mosaics.json")), pr);
  std::map<std::string, mosaics::UV> uvOf;
  { const Json a = Json::parse(readFile("runtime/assets/mosaics/atlas.json"));
    for (const auto& kv : a["uv"].o) uvOf[kv.first] = {kv.second["u0"].n, kv.second["v0"].n, kv.second["u1"].n, kv.second["v1"].n, kv.second["aspect"].n}; }
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/street-mosaics-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, tilesN = 0, bad = 0, tris = 0, halls = 0, osm = 0, squares = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string k = g["tile"].s;
    Near near;
    if (!nearOf(tiles, k, near, [&](const std::string& kk) { return tiles.count(kk) > 0; })) { fail(k, "near", "nearOf failed"); continue; }
    // around.buildings + around.claimedBuildings, around.areas (every tile of the 3x3, in dz, dx order)
    const auto [txd, tzd] = keyTile(k);
    std::vector<const PackedBuilding*> blds = near.buildings; std::vector<const TileArea*> areas;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      auto it = tiles.find(tileKeyStr(txd + dx, tzd + dz));
      if (it == tiles.end()) continue;
      for (const TileArea& a : it->second.areas) areas.push_back(&a);
    }
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      auto it = tiles.find(tileKeyStr(txd + dx, tzd + dz));
      if (it == tiles.end()) continue;
      for (const PackedBuilding& b : it->second.claimedBuildings) blds.push_back(&b);
    }
    const mosaics::Rect rect{txd * T, tzd * T, (txd + 1) * T, (tzd + 1) * T};
    const mosaics::Result r = mosaics::build(given, uvOf, near.edges, blds, areas, HEIGHT, rect);
    if (std::getenv("MOSAICS_PRINT")) for (const mosaics::Spot& sp : r.spots) std::printf("spot %s %s at x=%.1f z=%.1f size=%.2f angle=%.2f\n", k.c_str(), sp.why.c_str(), sp.x, sp.z, sp.size, sp.angle);
    tilesN++; checks += 3;
    if (g["nv"].n != (double)r.mesh.vertexCount() || g["ni"].n != (double)r.mesh.indices.size()) fail(k, "counts", "nv/ni");
    if (std::string d = jsonDiff(g["sums"], sumsOf(r.mesh), 1e-9); !d.empty()) fail(k, "sums", d);
    if (g.has("mesh")) { checks++; if (std::string d = jsonDiff(g["mesh"], fullOf(r.mesh)); !d.empty()) fail(k, "mesh", d); }
    tris += (long)r.mesh.indices.size() / 3; halls += r.halls; osm += r.osm; squares += r.squares;
  }
  std::printf("street_mosaics %s: %ld tiles, %ld checks, %ld failed (%ld halls, %ld mapped, %ld squares, %ld triangles)\n", city.c_str(), tilesN, checks, bad, halls, osm, squares, tris);
  return bad || checks == 0 ? 1 : 0;
}
