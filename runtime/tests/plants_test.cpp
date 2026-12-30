// plants_test: a landmark's NAMED plants (veg/plants.hpp Plants::loadNamed + update; plants.ts:398-466, :538) against golden/plants.ts (runtime/tests/golden/plants.jsonl).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/plants_test.cpp -o runtime/build/plants_test && runtime/build/plants_test [assetkit]
// The placement/default-pool half (plantTile, bedPlanting, models, core) is veg_test's. STUB ground: veg_test's; rawHeightAt is that + 0.5.
#include <cstdio>
#include <fstream>
#include <iostream>
#include "veg/plants.hpp"
#include "golden.hpp"
#include "compare.hpp"
using namespace geo;
using namespace geo::veg;

static long checks = 0, bad = 0; static int shown = 0;
static void fail(const std::string& w) { bad++; if (shown++ < 12) std::printf("MISMATCH %s\n", w.c_str()); }
int main(int argc, char** argv) {
  const std::string kit = argc > 1 ? argv[1] : "/Users/dfeldman/assetkit/public";
  const auto STUB_H = [](double x, double z) { return 3 * std::sin(x * 0.013) + 2 * std::cos(z * 0.017); };
  Plants plants; plants.heightAt = STUB_H; plants.rawHeightAt = [&](double x, double z) { return STUB_H(x, z) + 0.5; };
  const Json pidx = Json::parse(readFile(kit + "/plants/index.json")), tidx = Json::parse(readFile(kit + "/trees/index.json")), ridx = Json::parse(readFile("public/rocks/index.json"));
  plants.load(pidx);
  std::vector<Planted> dflt;
  for (int i = 0; i < 40; i++) { Planted p; p.x = 10 + i * 3.7; p.z = 20 + (i % 7) * 5.3; p.s = 0.6 + (i % 5) * 0.3; p.spin = i * 0.7; p.flower = i % 3 == 0; dflt.push_back(p); }
  plants.byTile.push_back({"t", dflt});
  golden::Lines f("runtime/tests/golden/plants.jsonl");
  std::string line; std::vector<std::string> names;
  Plants::Libs L; L.plants = &pidx; L.rocks = &ridx; L.trees = &tidx;
  while (f.next(line)) {
    const Json& j = f.rec(line);
    if (j["sec"].s == "models") {
      for (const Json& n : j["names"].a) names.push_back(n.s);
      for (size_t k = 0; k < names.size(); k++) {
        std::vector<Planted> list;
        for (int i = 0; i < 6; i++) {
          Planted p; p.x = -40 + i * 6.1 + (double)k; p.z = 12 - i * 3.3; p.species = names[k]; p.s = 0.4 + i * 0.55; p.spin = i * 1.1;
          if (i % 2) p.dy = 0.3 * i;
          if (i % 3 == 0) p.raw = true;
          list.push_back(p);
        }
        plants.byTile.push_back({"lm:" + std::to_string(k), list});
        plants.loadNamed(names[k], L);
      }
      const auto& want = j["models"].a;
      checks++; if (want.size() != plants.models.size()) { fail("model count want " + std::to_string(want.size()) + " got " + std::to_string(plants.models.size())); continue; }
      for (size_t i = 0; i < want.size(); i++) {
        const PlantModel& m = plants.models[i]; const Json& w = want[i];
        checks += 6;
        if (w["species"].s != m.species || w["part"].s != m.part || (w["kind"].s == "flower") != m.flower || w["named"].b != m.named || !numEq(w["top"].n, m.top, 1e-9) ||
            w["own"].isNull() != !m.own || (m.own && !numEq(w["own"].n, *m.own, 1e-9))) fail("model " + std::to_string(i) + " " + m.species);
      }
    } else {
      const Plants::Out o = plants.update(std::nullopt);
      long n = 0;
      for (auto& kv : j["buckets"].o) {
        auto it = o.buckets.find(kv.first);
        if (it == o.buckets.end()) { fail("missing bucket " + kv.first); continue; }
        checks++; const auto& w = kv.second.a; const auto& g = it->second;
        if (w.size() != g.size()) { fail("bucket " + kv.first + " length"); continue; }
        for (size_t i = 0; i < g.size(); i++) { checks++; if ((float)w[i].n != g[i]) { fail("bucket " + kv.first + "[" + std::to_string(i) + "]"); break; } }
        n += (long)g.size() / 16;
      }
      for (auto& kv : o.buckets) if (!j["buckets"].has(kv.first) && !kv.second.empty()) fail("extra bucket " + kv.first);
      std::printf("plants: %zu models, %ld instances, %ld checks, %ld mismatches\n", plants.models.size(), n, checks, bad);
    }
  }
  if (checks < 1000) { std::printf("plants_test: golden missing or empty (%ld checks): run npx vite-node -c runtime/golden/veg.vite.config.ts runtime/golden/plants.ts\n", checks); return 1; }
  return bad ? 1 : 0;
}
