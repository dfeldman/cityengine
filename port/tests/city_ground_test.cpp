// J1 tile-section test (BUILDSTEPS-MAP.md section 7): geo::City + city_ground.hpp against golden/out/tiles-sections-<city>.jsonl, configs only-areas and only-water.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/city_ground_test.cpp -o port/build/city_ground_test
//   port/build/city_ground_test cite-mini [fullfile.jsonl]      (run from the repo root)
#include "city_ground.hpp"
#include "compare.hpp"
#include "tile_golden.hpp"
#include "ts_ground.hpp"

using namespace geo;

int main(int argc, char** argv) { tsGround();
  tg::changed() = {{"areas:", "setts, slabs and dry ground in the colour stream (setts.hpp, dry_ground.hpp)"},
                   {"water:1,2", "park and lake water has its own dry rule (city_ground.hpp waterRise, commit 2151ded3); with the old rule all 22 are the golden's"}, {"water:2,-2", "the same"}, {"water:2,-3", "the same"}};
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = tsRegions(Json::parse(readFile("src/city/regions.json")));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, regions, dir);
  for (const Json& t : index["tiles"].a) {
    std::ifstream f(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json");
    if (!f) continue;
    TileData td = adaptTile(Json::parse(readFile(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json")), idx);
    c.ingest(td);
  }
  const auto g = tg::loadGolden("port/golden/out/tiles-sections-" + city + ".jsonl", {"only-areas", "only-water"}, city);
  std::map<std::string, tg::GRec> fulls;
  if (argc > 2) for (auto& kv : tg::loadGolden(argv[2], {"all"}, city, true)) for (auto& r : kv.second) if (r.full.type == Json::Obj) fulls[r.name] = r;
  tg::Stat areas, water;
  int shown = 0;
  for (auto& kv : g) {
    const std::string& tile = kv.first.first; const std::string& cfg = kv.first.second;
    c.off = tg::offFor(cfg);
    TileBuild T;
    groundPrologue(c, T, tile);
    buildBase(c, T);
    buildAreas(c, T);
    finishAreaMeshes(c, T);
    finishWater(c, T);
    if (cfg == "only-areas") tg::compareTile(tile, kv.second, T.meshes, [](const std::string& n) { return n.rfind("areas:", 0) == 0; }, areas, shown, "areas", &fulls);
    else tg::compareTile(tile, kv.second, T.meshes, [](const std::string& n) { return n.rfind("water:", 0) == 0; }, water, shown, "water", &fulls);
  }
  tg::report("areas", areas);
  tg::report("water", water);
  return areas.tilesOk == areas.tiles && water.tilesOk == water.tiles ? 0 : 1;
}
