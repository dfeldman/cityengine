// J10 layer test: render/bridge-structures.ts (bridge_structures.hpp) against golden/out/layers-bridge-structures-<city>.jsonl (golden/layers.mjs layer=bridge-structures).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/bridge_structures_test.cpp -o runtime/build/bridge_structures_test
//   runtime/build/bridge_structures_test cite-mini            (from the repo root; TILE=tx,tz for one tile; 2nd arg: a full dump)
#include "bridge_structures.hpp"
#include "compare.hpp"
#include "layers_test.hpp"

using namespace geo;

int main(int argc, char** argv) {
  std::unique_ptr<bridges::BridgeStructuresLayer> layer;
  auto build = [&](lt::Bake& B, const Near& near, const Rect& rect, const std::string&) {
    if (!layer) layer.reset(new bridges::BridgeStructuresLayer(*B.c->terrain, B.c->water, B.c->profile->water.riverDrop, B.c->profile->places<geo::places::Bridges>()));
    return layer->build(near, rect);
  };
  return lt::run(argc, argv, "bridge-structures", build);
}
