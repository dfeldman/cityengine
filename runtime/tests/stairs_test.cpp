// J10 layer test: render/stairs.ts (stairs.hpp) against golden/out/layers-stairs-<city>.jsonl
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/stairs_test.cpp -o runtime/build/stairs_test
#include "stairs.hpp"
#include "landmarks/sf_lyon_steps.hpp"
#include "compare.hpp"
#include "layers_test.hpp"
#include "ts_ground.hpp"

using namespace geo;

int main(int argc, char** argv) { tsGround();
  std::unique_ptr<stairs::StairsLayer> layer;
  auto build = [&](lt::Bake& B, const Near& near, const Rect& rect, const std::string&) {
    if (!layer) { layer.reset(new stairs::StairsLayer()); layer->terrain = B.c->terrain.get(); layer->special = lyon::specialStairway; for (const profile::Spot& r : B.c->profile->ground.rainbowStairs) { const Point q = B.c->proj->toLocal(r.at); layer->painted.push_back({q.x, q.z, r.radius}); } const auto& hand = B.c->profile->places<places::Stairs>().byHand; layer->named = {hand.begin(), hand.end()}; }
    return layer->build(near, rect);
  };
  return lt::run(argc, argv, "stairs", build);
}
