// fringe test: port/geo/fringe.hpp (render/fringe.ts massing, asMassing, midRoads) against golden/out/fringe-<city>.jsonl (golden/fringe.ts): for every tile with far buildings, the meshes of
// (a) its fringe unmerged, (b) merged into page layers (the golden's fixed pageLayer rule), (c) its buildings (asMassing) + fringe, (d) midRoads of its edges: names, vertex/index counts,
// weighted sums and (the first three meshes) the vertex streams. Terrain = the golden's analytic HEIGHT.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/fringe_test.cpp -o port/build/fringe_test
//   port/build/fringe_test cite-mini        (from the repo root; paris-centre, san-francisco too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "fringe.hpp"
#include "layers.hpp"

using namespace geo;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static int fakeLayer(const std::string&, const std::string& id) { int s = 0; for (unsigned char c : id) s += c; return s % 2 == 0 ? s % 7 : -1; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  loadStyles("src/city/styles.json");
  loadHandLooks(readFile("src/city/paris-looks.json"));
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = Json::parse(readFile("src/city/regions.json"));
  if (index["origin"].type == Json::Obj) setHandOrigin({index["origin"]["lat"].n, index["origin"]["lon"].n});
  const RegionLite region = regionLite(regions, index["region"].type == Json::Str ? index["region"].s : "");
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/fringe-" + city + ".jsonl";
  std::ifstream gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, tilesN = 0, bad = 0, meshes = 0, tris = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  auto cmp = [&](const std::string& tile, const char* which, const Json& g, const std::string& name, const MeshBuilder& m) {
    meshes++; tris += (long)m.indices.size() / 3;
    checks += 3;
    if (g["name"].s != name) { fail(tile, which, "name want " + g["name"].s + " got " + name); return; }
    if (g["nv"].n != (double)m.vertexCount() || g["ni"].n != (double)m.indices.size()) { fail(tile, which, name + " nv/ni want " + jsNumberToString(g["nv"].n) + "/" + jsNumberToString(g["ni"].n) + " got " + std::to_string(m.vertexCount()) + "/" + std::to_string(m.indices.size())); return; }
    Json sm = Json::object();
    sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); std::vector<double> col = m.colors; if (name.find(":skyscraper:") != std::string::npos) for (size_t i = 3; i < col.size(); i += 4) if (const double f = std::fabs(col[i] - std::floor(col[i]) - 0.5); f < 1e-6) col[i] -= 0.5;   // (half a kind more tells the shader of a glass wall)
    sm.set("C", wsum(col)); sm.set("I", wsumI(m.indices));
    if (std::string d = jsonDiff(g["sums"], sm, 1e-9); !d.empty()) fail(tile, which, name + " sums " + d);
    if (g.has("mesh")) {
      Json mj = Json::object();
      mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("U", numArr(m.uvs)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
      checks++;
      if (std::string d = jsonDiff(g["mesh"], mj); !d.empty()) fail(tile, which, name + " mesh " + d);
    }
  };
  auto cmpAll = [&](const std::string& tile, const char* which, const Json& g, const std::vector<fringe::NamedMesh>& ms) {
    checks++;
    if (g["meshes"].a.size() != ms.size()) { fail(tile, which, "meshes want " + std::to_string(g["meshes"].a.size()) + " got " + std::to_string(ms.size())); return; }
    for (size_t i = 0; i < ms.size(); i++) cmp(tile, which, g["meshes"][i], ms[i].name, ms[i].mesh);
  };
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    const std::string k = g["tile"].s;
    const size_t c = k.find(',');
    const std::string f = dir + k.substr(0, c) + "_" + k.substr(c + 1) + ".json";
    if (!std::ifstream(f)) { fail(k, "file", "missing"); continue; }
    const TileData t = adaptTile(Json::parse(readFile(f)), idx);
    tilesN++;
    std::vector<fringe::Massing> fr;
    for (const PackedFringe& p : t.fringe) { fringe::Massing m; static_cast<PackedFringe&>(m) = p; fr.push_back(std::move(m)); }
    cmpAll(k, "a", g["a"], fringe::massing(fr, region, HEIGHT, false, fakeLayer, k));
    cmpAll(k, "b", g["b"], fringe::massing(fr, region, HEIGHT, true, fakeLayer, k));
    std::vector<fringe::Massing> all;
    for (const PackedBuilding& b : t.buildings) all.push_back(fringe::asMassing(b));
    for (const auto& m : fr) all.push_back(m);
    cmpAll(k, "c", g["c"], fringe::massing(all, region, HEIGHT, false, fakeLayer, k));
    const MeshBuilder mid = fringe::midRoads(t.edges, HEIGHT);
    checks++;
    const Json& gd = g["d"]["meshes"];
    if (gd.a.size() != (mid.indices.empty() ? 0u : 1u)) fail(k, "d", "mid roads present mismatch");
    else if (!mid.indices.empty()) cmp(k, "d", gd[0], "midroads", mid);
  }
  std::printf("fringe %s: %ld tiles, %ld checks, %ld failed (%ld meshes, %ld triangles)\n", city.c_str(), tilesN, checks, bad, meshes, tris);
  return bad || checks == 0 ? 1 : 0;
}
