// J1 tile-section test (BUILDSTEPS-MAP.md section 7): geo::City + city_ground.hpp against golden/out/tiles-sections-<city>.jsonl, configs only-areas and only-water.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/city_ground_test.cpp -o runtime/build/city_ground_test
//   runtime/build/city_ground_test cite-mini [fullfile.jsonl]      (run from the repo root)
#include "city_ground.hpp"
#include "compare.hpp"
#include "tile_golden.hpp"
#include "ts_ground.hpp"

using namespace geo;

int main(int argc, char** argv) { tsGround();
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = tsProfile(city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);
  for (const Json& t : index["tiles"].a) {
    std::ifstream f(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json");
    if (!f) continue;
    TileData td = adaptTile(Json::parse(readFile(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json")), idx);
    c.ingest(td);
  }
  tg::Tiles g("runtime/tests/golden/tiles-ground-" + city + ".jsonl");
  tg::Stat areas, water;
  for (const tg::GKey& key : g.order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    c.off = tg::offFor(cfg);
    TileBuild T;
    groundPrologue(c, T, tile);
    buildBase(c, T);
    buildAreas(c, T);
    finishAreaMeshes(c, T);
    finishWater(c, T);
    if (cfg == "only-areas") g.compare(tile, cfg, T.meshes, [](const std::string& n) { return n.rfind("areas:", 0) == 0; }, areas);
    else g.compare(tile, cfg, T.meshes, [](const std::string& n) { return n.rfind("water:", 0) == 0; }, water);
  }
  tg::report("areas", areas);
  tg::report("water", water);
  return g.close();
}
