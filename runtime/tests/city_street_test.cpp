// J6/J7 tile-section test: the whole `street:k` mesh (city_furniture.hpp S10/S11/S13 + city_clutter.hpp S12/S16/S17 + garden_plant.hpp) against the
// tile-section golden (golden/tiles-sections.mjs, configs only-furniture and all).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/city_street_test.cpp -o runtime/build/city_street_test
//   [PREPARE=1] [GOLDEN=file] runtime/build/city_street_test cite-mini [fullfile.jsonl]      (repo root)
#include "tile_full.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"

using namespace geo;

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);
  loadSquareBenches(Json::parse(readFile("runtime/data/cities/paris-centre/places/square-benches.json")));
  std::vector<Json> manifest;
  TilePreparer prep;
  const bool prepared = std::getenv("PREPARE") != nullptr;
  if (prepared) {
    loadStyles("runtime/data/buildings/styles.json"); loadSpecials(readFile("data/appearance/specials.json"));
    manifest = landmarkManifest("public/landmarks", city, index["region"].type == Json::Str ? index["region"].s : "");
    park::loadParkRoads(readFile("runtime/data/roads/park-roads.json"));
    prep.init(manifest, index, *profile, index["tile"].n);
  }
  for (const Json& t : index["tiles"].a) {
    std::ifstream f(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json");
    if (!f) continue;
    TileData td = adaptTile(Json::parse(readFile(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json")), idx);
    if (prepared) td = prep(td);
    c.ingest(td);
  }
  tg::Tiles g("runtime/tests/golden/tiles-street-" + city + ".jsonl");
  tg::Stat st, stAll;
  const char* only = std::getenv("TILE");
  for (const tg::GKey& key : g.order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    if (only && tile != only) continue;
    c.off = tg::offFor(cfg);
    FurnitureOut F;
    TileBuild T = buildTileFull(c, tile, F);
    g.compare(tile, cfg, T.meshes, [](const std::string& n) { return n.rfind("street:", 0) == 0; }, cfg == "all" ? stAll : st);
  }
  tg::report("only-furniture", st);
  tg::report("all", stAll);
  return g.close();
}
