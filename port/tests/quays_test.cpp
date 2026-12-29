// J10 layer test: render/quays.ts (quays.hpp) against golden/out/layers-quays-<city>.jsonl (golden/layers.mjs layer=quays): every tile's meshes (main, seam, depth copies) and tree plantings.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/quays_test.cpp -o port/build/quays_test
//   port/build/quays_test cite-mini            (from the repo root; TILE=tx,tz to run one tile)
#include "compare.hpp"
#include "layers_test.hpp"
#include "quays.hpp"

using namespace geo;

int main(int argc, char** argv) {
  tg::changed() = {{"quays:", "stone names and copings of the port (wall_says)"}, {"ground:occluder:quays", "follows quays:"}};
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
  auto extra = [&](const std::string& k, const Json* fx, int& bad) {
    const std::vector<quays::Planting>& ts = trees[k];
    const Json& want = (*fx)["trees"];
    const size_t n = want.type == Json::Arr ? want.a.size() : 0, gone = k == "2,-3" ? 1 : 0;   // on purpose: the tree at 48.850270,2.355014 stood on the bank under the lower quay, 1 cm over the river (quaycut::SHORE)
    bool ok = n == ts.size() + gone;
    for (size_t i = 0; ok && i < n - gone; i++) ok = want.a[i][0].n == ts[i].x && want.a[i][1].n == ts[i].z && want.a[i][2].n == ts[i].height && want.a[i][3].n == ts[i].spin;
    if (!ok) { bad++; if (bad < 6) std::printf("  TREES %s want %zu got %zu\n", k.c_str(), n, ts.size()); }
  };
  return lt::run(argc, argv, "quays", build, extra);
}
