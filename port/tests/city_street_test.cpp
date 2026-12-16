// J6/J7 tile-section test: the whole `street:k` mesh (city_furniture.hpp S10/S11/S13 + city_clutter.hpp S12/S16/S17 + garden_plant.hpp) against the
// tile-section golden (golden/tiles-sections.mjs, configs only-furniture and all).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/geo -Iport/tests port/tests/city_street_test.cpp -o port/build/city_street_test
//   [PREPARE=1] [GOLDEN=file] port/build/city_street_test cite-mini [fullfile.jsonl]      (repo root)
#include "tile_full.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"

using namespace geo;

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = Json::parse(readFile("src/city/regions.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, regions, dir);
  loadSquareBenches(readFile("src/render/paris/square-benches.json"));
  std::vector<Json> manifest;
  TilePreparer prep;
  const bool prepared = std::getenv("PREPARE") != nullptr;
  if (prepared) {
    loadStyles("src/city/styles.json"); loadSpecials(readFile("data/appearance/specials.json"));
    manifest = landmarkManifest("public/landmarks", city, index["region"].type == Json::Str ? index["region"].s : "");
    park::loadParkRoads(readFile("src/city/park-roads.json"));
    prep.init(manifest, index, regions, index["tile"].n);
  }
  for (const Json& t : index["tiles"].a) {
    std::ifstream f(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json");
    if (!f) continue;
    TileData td = adaptTile(Json::parse(readFile(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json")), idx);
    if (prepared) td = prep(td);
    c.ingest(td);
  }
  std::vector<tg::GKey> order;
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/tiles-sections-" + city + ".jsonl";
  const auto g = tg::loadGolden(gpath, {"all", "only-furniture"}, city, false, &order);
  std::map<std::string, tg::GRec> fulls;
  if (argc > 2) for (auto& kv : tg::loadGolden(argv[2], {"all"}, city, true)) for (auto& r : kv.second) if (r.full.type == Json::Obj) fulls[r.name] = r;
  tg::Stat st, stAll;
  int shown = 0;
  const char* only = std::getenv("TILE");
  for (const tg::GKey& key : order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    if (only && tile != only) continue;
    c.off = tg::offFor(cfg);
    FurnitureOut F;
    TileBuild T = buildTileFull(c, tile, F);
    tg::compareTile(tile, g.at(key), T.meshes, [](const std::string& n) { return n.rfind("street:", 0) == 0; }, cfg == "all" ? stAll : st, shown, cfg, &fulls);
  }
  tg::report("only-furniture", st);
  tg::report("all", stAll);
  return st.tilesOk == st.tiles && stAll.tilesOk == stAll.tiles ? 0 : 1;
}
