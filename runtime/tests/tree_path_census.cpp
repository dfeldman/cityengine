// tree_path_census.cpp — trunks on a path or cycleway in the planting as drawn (thickened; landmark clearings not applied), before and after veg::offPaths.
//   tree_path_census paris-centre   (repo root)
#include "kiosk_racks.hpp"
#include "tile_full.hpp"
#include "compare.hpp"
#include <fstream>
#include "veg/trees.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini", dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  long all = 0, park = 0, onP = 0, onS = 0, movedN = 0, goneN = 0, left = 0, boisB = 0, boisA = 0;
  for (const Json& t : index["tiles"].a) {
    const std::string fn = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(fn)) continue;
    const TileData td = adaptTile(Json::parse(readFile(fn)), idx);
    std::vector<PackedEdge> paths, roads;
    for (const PackedEdge& e : td.edges) (e.foot || e.kind == "cycleway" ? paths : roads).push_back(e);
    const Carriageways way(paths, true), road(roads);
    const auto ps = veg::thicken(veg::unpackPlantings(td.plantings, td.plantingY ? &*td.plantingY : nullptr), td.edges, 3);
    const auto bad = [&](const veg::Planting& p) { return way.inside(p.x, p.z, veg::TREE_PATH_ROOM) && (p.park || !road.onPaving(p.x, p.z, veg::TREE_PIT_REACH)); };
    for (const auto& p : ps) { all++; park += p.park; if (bad(p)) { (p.park ? onP : onS)++; } }
    int m = 0, g = 0; const auto after = veg::offPaths(ps, td.edges, &m, &g); movedN += m; goneN += g;
    for (const auto& p : after) left += bad(p);
  }
  printf("%s: drawn %ld (park %ld); on a path: park %ld, other %ld; moved %ld, removed %ld; left %ld\n", city.c_str(), all, park, onP, onS, movedN, goneN, left);
}
