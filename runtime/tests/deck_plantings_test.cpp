// deck_plantings_test: geo::veg::park_planting::deckPlantings (veg/park_planting.hpp) against runtime/golden/deck-plantings.ts (out/deck-plantings.jsonl)
#include <cstdio>
#include <fstream>
#include <string>
#include "veg/park_planting.hpp"
#include "golden.hpp"
#include "json.hpp"
using geo::Json;
namespace pp = geo::veg::park_planting;
int main() {
  geo::golden::Lines f("runtime/tests/golden/deck-plantings.jsonl");
  if (!f) { std::printf("no golden (run npx vite-node runtime/golden/deck-plantings.ts)\n"); return 1; }
  std::string line; int cases = 0, fails = 0;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line); cases++;
    std::vector<pp::XZp> ring; for (size_t i = 0; i + 1 < j["ring"].a.size(); i += 2) ring.push_back({j["ring"].a[i].n, j["ring"].a[i + 1].n});
    const pp::ParkSpot spot = j["form"].s.empty() ? pp::DECK_PLANTING() : pp::singleForm(j["form"].s, j["h"][0].n, j["h"][1].n);
    const auto ps = pp::deckPlantings(ring, j["y"].n, j["keepOff"].n, spot, j["spacing"].n);
    const auto& want = j["ps"].a;
    bool ok = ps.size() == want.size();
    for (size_t i = 0; ok && i < ps.size(); i++) {
      const double got[6] = {ps[i].x, ps[i].z, ps[i].y ? *ps[i].y : NAN, ps[i].height, ps[i].spin, (double)ps[i].form};
      for (int k = 0; k < 6; k++) if (std::fabs(got[k] - want[i][k].n) > 1e-9) { ok = false; std::printf("  %s #%zu field %d: %.12g vs %.12g\n", j["name"].s.c_str(), i, k, got[k], want[i][k].n); break; }
    }
    if (!ok) { fails++; std::printf("FAIL %s: %zu vs %zu plantings\n", j["name"].s.c_str(), ps.size(), want.size()); }
  }
  std::printf("deck_plantings_test: %d cases, %d failed\n", cases, fails);
  return fails ? 1 : 0;
}
