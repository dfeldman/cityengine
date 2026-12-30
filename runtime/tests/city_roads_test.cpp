// J2 tile-section test (BUILDSTEPS-MAP.md section 7): geo::City + city_roads.hpp against golden/out/tiles-sections-<city>.jsonl, configs only-roads and only-walks.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/city_roads_test.cpp -o runtime/build/city_roads_test
//   runtime/build/city_roads_test cite-mini [fullfile.jsonl]      (run from the repo root)
#include "city_roads.hpp"
#include "compare.hpp"
#include "prepare.hpp"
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
  // golden order: tiles in sequence, each in its configs, ONE City (kerbBays' cache is shared by a split way's pieces)
  tg::Tiles g("runtime/tests/golden/tiles-roads-" + city + (std::getenv("PREPARE") ? "-prepared" : "") + ".jsonl");
#ifndef __APPLE__
  g.loose = true;   // exact on the Mac only: the last bits of the cuts differ elsewhere, and a cut then starts at another corner
#endif
  tg::Stat roads, walks, courts;
  for (const tg::GKey& key : g.order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    c.off = tg::offFor(cfg);
    TileBuild T = buildTile(c, tile);
    if (cfg == "all") continue;  // (built for its side effects on the City only)
    if (cfg == "only-courts")
      g.compare(tile, cfg, T.meshes, [](const std::string& n) { return n.rfind("courts:", 0) == 0 || n.rfind("courtsUp:", 0) == 0 || n.rfind("courtGlass:", 0) == 0; }, courts);
    else if (cfg == "only-roads")
      g.compare(tile, cfg, T.meshes, [](const std::string& n) {
        return n.rfind("road:", 0) == 0 || n.rfind("markings:", 0) == 0 || n.rfind("ground:occluder:drop", 0) == 0 || n.rfind("ground:occluder:road", 0) == 0 ||
        n.rfind("retaining:", 0) == 0 || n.rfind("flatroad:", 0) == 0 || n.rfind("ground:occluder:retaining", 0) == 0; }, roads);
    else
      g.compare(tile, cfg, T.meshes, [](const std::string& n) {
        return n.rfind("walks:", 0) == 0 || n.rfind("corridor:", 0) == 0 || n.rfind("trail:", 0) == 0 || n.rfind("lidtop", 0) == 0 || n.rfind("ground:occluder:lidtop", 0) == 0; }, walks);
  }
  tg::report("roads", roads);
  tg::report("walks", walks);
  tg::report("courts", courts);
  return g.close();
}
