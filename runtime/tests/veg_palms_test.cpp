// veg_palms_test: geo::palm against golden/veg.ts (runtime/golden/out/veg-palms.jsonl): every kind x 4 seeds x 3 LODs, the trunk/collar/leaves streams.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/veg_palms_test.cpp -o runtime/build/veg_palms_test && runtime/build/veg_palms_test
#include <cstdio>
#include <fstream>
#include "veg/palms.hpp"
#include "compare.hpp"
using namespace geo;
static int shown = 0;
static bool cmp(const char* what, const Json& want, const std::vector<double>& got, const std::string& tag, long& bad) {
  if (want.a.size() != got.size()) { if (shown++ < 10) std::printf("%s %s: length want %zu got %zu\n", tag.c_str(), what, want.a.size(), got.size()); bad++; return false; }
  for (size_t i = 0; i < got.size(); i++) if (!numEq(want.a[i].isNull() ? NAN : want.a[i].n, got[i], 1e-9)) { if (shown++ < 10) std::printf("%s %s[%zu]: want %.17g got %.17g\n", tag.c_str(), what, i, want.a[i].n, got[i]); bad++; return false; }
  return true;
}
int main(int argc, char** argv) {
  std::ifstream f(argc > 1 ? argv[1] : "runtime/golden/out/veg-palms.jsonl");
  std::string line; long builds = 0, bad = 0, verts = 0;
  while (std::getline(f, line)) {
    const Json j = Json::parse(line);
    PalmKind k; palms::palmKindFromName(j["kind"].s, k);
    const std::string tag = j["kind"].s + ":" + std::to_string((long)j["seed"].n) + ":" + std::to_string((int)j["lod"].n);
    const palms::PalmBuild b = palm(k, (uint32_t)j["seed"].n, (int)j["lod"].n);
    builds++;
    bool ok = numEq(j["top"].n, b.top, 1e-9);
    if (!ok) { std::printf("%s top want %.17g got %.17g\n", tag.c_str(), j["top"].n, b.top); bad++; }
    const std::pair<const char*, const MeshBuilder*> parts[3] = {{"trunk", &b.trunk}, {"collar", &b.collar}, {"leaves", &b.leaves}};
    for (auto& [name, mb] : parts) {
      const Json& w = j[name];
      verts += (long)mb->vertexCount();
      cmp("P", w["P"], mb->positions, tag + "/" + name, bad); cmp("N", w["N"], mb->normals, tag + "/" + name, bad);
      cmp("U", w["U"], mb->uvs, tag + "/" + name, bad); cmp("C", w["C"], mb->colors, tag + "/" + name, bad);
      std::vector<double> idx(mb->indices.begin(), mb->indices.end());
      cmp("I", w["I"], idx, tag + "/" + name, bad);
    }
  }
  std::printf("palms: %ld builds, %ld vertices, %ld mismatches\n", builds, verts, bad);
  return bad ? 1 : 0;
}
