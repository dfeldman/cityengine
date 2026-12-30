// J9 tile-section test: bridges, ramps, decks, rails (city_bridges.hpp) against golden/out/tiles-sections-<city>.jsonl, configs only-bridges and all (decks:/lidroad: meshes).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/city_bridges_test.cpp -o runtime/build/city_bridges_test
//   runtime/build/city_bridges_test cite-mini [fullfile.jsonl]      (run from the repo root)
#include "city_roads.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"

using namespace geo;

int main(int argc, char** argv) {
  tune::apply({{"city_ground.LID_ROAD_LIFT", 0.05}, {"city_bridges.DECK_ROAD_LIFT", 0.025}});   // the records' lifts (the game draws the roads lower since: tests/raised_census.cpp)
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);
  // PREPARE=1: the golden was made with tiles through render/prepare.ts tilePreparer (tiles-sections.mjs prepare=1): park ways, garden walks, trails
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
  tg::Tiles g("runtime/tests/golden/tiles-bridges-" + city + ".jsonl");
  tg::Stat only, all;
  auto owns = [](const std::string& n) { return n.rfind("decks:", 0) == 0 || n.rfind("lidroad:", 0) == 0; };
  for (const tg::GKey& key : g.order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    c.off = tg::offFor(cfg);
    TileBuild T = buildTile(c, tile);
    g.compare(tile, cfg, T.meshes, owns, cfg == "all" ? all : only);
  }
  tg::report("only-bridges", only);
  tg::report("all(decks)", all);
  return g.close();
}
