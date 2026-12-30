// J5 furniture test: city_furniture.hpp (S10+S11 prefix, S13 signals) of each tile and config against a small record in git (tile_golden.hpp).
//   runtime/build/city_furniture_test cite-mini      (repo root)
#include "city_roads.hpp"
#include "city_furniture.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"

using namespace geo;

/** the part of a mesh from vertex v0 and index i0 as a mesh of its own */
static TileMesh part(const char* name, const MeshBuilder& b, size_t v0, size_t v1, size_t i0, size_t i1) {
  TileMesh m; m.name = name;
  const auto cut = [&](const std::vector<double>& v, size_t n) { return std::vector<double>(v.begin() + v0 * n, v.begin() + v1 * n); };
  m.b.positions = cut(b.positions, 3); m.b.normals = cut(b.normals, 3); m.b.uvs = cut(b.uvs, 2); m.b.colors = cut(b.colors, 4);
  for (size_t i = i0; i < i1; i++) m.b.indices.push_back(b.indices[i] - (uint32_t)v0);
  return m;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);
  if (std::getenv("PREPARE")) { std::fprintf(stderr, "PREPARE not wired in this test\n"); return 2; }
  loadSquareBenches(Json::parse(readFile("runtime/data/cities/paris-centre/places/square-benches.json")));
  for (const Json& t : index["tiles"].a) {
    std::ifstream f(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json");
    if (!f) continue;
    TileData td = adaptTile(Json::parse(readFile(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json")), idx);
    c.ingest(td);
  }
  tg::Tiles gold("runtime/tests/golden/city-furniture-" + city + ".jsonl");
  tg::Stat st;
  for (const auto& [tile, cfg] : gold.order) {
    c.off = tg::offFor(cfg);
    TileBuild T = buildTile(c, tile);
    FurnitureOut F;
    furnitureS10S11(c, T, F);
    furnitureS13(c, T, F);
    const std::vector<TileMesh> got{part("furniture:props", F.furniture, 0, F.lanternsNv, 0, F.lanternsNi), part("furniture:signals", F.furniture, F.padsNv, F.endNv, F.padsNi, F.endNi)};
    gold.compare(tile, cfg, got, [](const std::string&) { return true; }, st);
    Json heads = Json::array();
    for (const SignalHeadOut& m : F.heads) {
      Json h = Json::array(); h.push(m.nodeId); h.push(m.edgeId); h.push(m.facing); h.push(m.scale);
      for (const auto& p : m.at) for (int k = 0; k < 3; k++) h.push(p[k]);
      heads.push(h);
    }
    gold.value(tile, cfg + " heads", heads);
  }
  tg::report("furniture", st);
  return gold.close() || !st.tiles ? 1 : 0;
}
