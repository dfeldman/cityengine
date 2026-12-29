// J9 tile-section test: bridges, ramps, decks, rails (city_bridges.hpp) against golden/out/tiles-sections-<city>.jsonl, configs only-bridges and all (decks:/lidroad: meshes).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/city_bridges_test.cpp -o port/build/city_bridges_test
//   port/build/city_bridges_test cite-mini [fullfile.jsonl]      (run from the repo root)
#include "city_roads.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"

using namespace geo;

int main(int argc, char** argv) {
  tg::changed() = {{"decks:", "beams under the slabs"}};
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = Json::parse(readFile("src/city/regions.json"));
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
  std::vector<tg::GKey> order;
  const auto g = tg::loadGolden(std::getenv("GOLDEN") ? std::string(std::getenv("GOLDEN")) : "port/golden/out/tiles-sections-" + city + ".jsonl", {"all", "only-bridges"}, city, false, &order);
  std::map<std::string, tg::GRec> fulls;
  if (argc > 2) for (auto& kv : tg::loadGolden(argv[2], {"all"}, city, true)) for (auto& r : kv.second) if (r.full.type == Json::Obj) fulls[r.name] = r;
  tg::Stat only, all;
  int shown = 0;
  auto owns = [](const std::string& n) { return n.rfind("decks:", 0) == 0 || n.rfind("lidroad:", 0) == 0; };
  for (const tg::GKey& key : order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    c.off = tg::offFor(cfg);
    TileBuild T = buildTile(c, tile);
    tg::compareTile(tile, g.at(key), T.meshes, owns, cfg == "all" ? all : only, shown, cfg, &fulls);
  }
  if (const char* dn = std::getenv("DUMP")) { // DUMP=tile: our decks positions as text
    c.off = tg::offFor("only-bridges"); TileBuild T = buildTile(c, dn);
    if (const auto* es = c.edgesIn.find(dn)) for (const PackedEdge& e : *es) if (c.raisedIds.has(e.id)) std::printf("edge %.0f foot%d br%d ramp%d w%.3f walk%.3f kind=%s surf=%s n=%zu\n", e.id, e.foot, e.bridge, e.ramp, e.width, e.walk, e.kind.c_str(), e.surface.c_str(), e.points.size() / 2);
    for (auto& m : T.meshes) if (m.name.rfind("decks:", 0) == 0) { std::ofstream o("/private/tmp/claude-501/s/252194635435/scratchpad/ours.txt"); o.precision(10); for (double v : m.b.positions) o << (float)v << "\n"; }
  }
  tg::report("only-bridges", only);
  tg::report("all(decks)", all);
  return only.tilesOk == only.tiles && all.tilesOk == all.tiles ? 0 : 1;
}
