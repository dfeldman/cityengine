// J10 layer test: render/quays.ts (quays.hpp) against golden/out/layers-quays-<city>.jsonl (golden/layers.mjs layer=quays): every tile's meshes (main, seam, depth copies) and tree plantings.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/quays_test.cpp -o runtime/build/quays_test
//   runtime/build/quays_test cite-mini            (from the repo root; TILE=tx,tz to run one tile)
#include "compare.hpp"
#include "layers_test.hpp"
#include "quays.hpp"

using namespace geo;

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  std::unique_ptr<lt::Bake> keep;
  std::unique_ptr<quays::QuaysLayer> layer;
  std::map<std::string, std::vector<quays::Planting>> trees;
  auto build = [&](lt::Bake& B, const Near& near, const Rect& rect, const std::string& k) {
    if (!layer) layer.reset(new quays::QuaysLayer(*B.c->terrain, B.c->water, B.c->profile->water.riverDrop, B.c->profile->water.lowerQuays, B.c->quayWalls));
    std::vector<quays::Planting> ts;
    auto m = layer->build(near, rect, ts);
    trees[k] = ts;
    return m;
  };
  auto extra = [&](const std::string& k, tg::Tiles& g) {   // the trees it plants
    Json v = Json::array();
    for (const quays::Planting& t : trees[k]) for (double x : {t.x, t.z, t.height, t.spin}) v.push(x);
    if (!v.a.empty()) g.value(k, "trees", v);
  };
  return lt::run(argc, argv, "quays", build, extra);
}
