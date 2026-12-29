// J2 tile-section test (BUILDSTEPS-MAP.md section 7): geo::City + city_roads.hpp against golden/out/tiles-sections-<city>.jsonl, configs only-roads and only-walks.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/city_roads_test.cpp -o port/build/city_roads_test
//   port/build/city_roads_test cite-mini [fullfile.jsonl]      (run from the repo root)
#include "city_roads.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"
#include "ts_ground.hpp"

using namespace geo;

int main(int argc, char** argv) { tsGround();
  tg::changed() = {{"road:", "setts and bumps drawn by the shader, fewer cuts"}, {"ground:occluder:road", "follows road:"}, {"markings:", "own crossings and bays"}, {"corridor:", "pavement with laid stone, fewer cuts"}, {"retaining:", "wall_says uv"}, {"ground:occluder:retaining", "follows retaining:"}};
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = tsRegions(Json::parse(readFile("src/city/regions.json")));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, regions, dir);
  // PREPARE=1: the golden was made with tiles through render/prepare.ts tilePreparer (tiles-sections.mjs prepare=1): park ways, garden walks, trails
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
  std::vector<tg::GKey> order;  // golden order: tiles in sequence, each in its configs, ONE City (kerbBays' cache is shared by a split way's pieces)
  const auto g = tg::loadGolden("port/golden/out/tiles-sections-" + city + ".jsonl", {"all", "only-roads", "only-walks", "only-courts"}, city, false, &order);
  std::map<std::string, tg::GRec> fulls;
  if (argc > 2) for (auto& kv : tg::loadGolden(argv[2], {"all"}, city, true)) for (auto& r : kv.second) if (r.full.type == Json::Obj) fulls[r.name] = r;
  tg::Stat roads, walks, courts;
  int shown = 0;
  const bool onlyRoadsTiles = std::getenv("TILES") != nullptr;
  (void)onlyRoadsTiles;
  for (const tg::GKey& key : order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    const std::vector<tg::GRec>& want = g.at(key);
    c.off = tg::offFor(cfg);
    TileBuild T = buildTile(c, tile);
    if (cfg == "all") continue;  // (built for its side effects on the City only)
    if (cfg == "only-courts")
      tg::compareTile(tile, want, T.meshes, [](const std::string& n) { return n.rfind("courts:", 0) == 0 || n.rfind("courtsUp:", 0) == 0 || n.rfind("courtGlass:", 0) == 0; }, courts, shown, "courts", &fulls);
    else if (cfg == "only-roads")
      tg::compareTile(tile, want, T.meshes, [](const std::string& n) {
        return n.rfind("road:", 0) == 0 || n.rfind("markings:", 0) == 0 || n.rfind("ground:occluder:drop", 0) == 0 || n.rfind("ground:occluder:road", 0) == 0 ||
        n.rfind("retaining:", 0) == 0 || n.rfind("flatroad:", 0) == 0 || n.rfind("ground:occluder:retaining", 0) == 0; }, roads, shown, "roads", &fulls);
    else
      tg::compareTile(tile, want, T.meshes, [](const std::string& n) {
        return n.rfind("walks:", 0) == 0 || n.rfind("corridor:", 0) == 0 || n.rfind("trail:", 0) == 0 || n.rfind("lidtop", 0) == 0 || n.rfind("ground:occluder:lidtop", 0) == 0; }, walks, shown, "walks", &fulls);
  }
  tg::report("roads", roads);
  tg::report("walks", walks);
  tg::report("courts", courts);
  return roads.tilesOk == roads.tiles && walks.tilesOk == walks.tiles && courts.tilesOk == courts.tiles ? 0 : 1;
}
