// two_wheelers test: port/geo/two_wheelers.hpp (avatarkit twoWheelerParts + mountFor(kind, null) as two-wheelers.ts machine()) against golden/out/two-wheelers.jsonl
// (golden/two_wheelers.ts): triangle and vertex counts, the position-weighted sums of every vertex stream, and the mount, per type, at 1e-9.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/geo -Iport/tests port/tests/two_wheelers_test.cpp -o port/build/two_wheelers_test && port/build/two_wheelers_test
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "two_wheelers.hpp"

using namespace geo;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }

int main(int argc, char** argv) {
  std::ifstream f(argc > 1 ? argv[1] : "port/golden/out/two-wheelers.jsonl");
  if (!f) { std::printf("FAIL no golden\n"); return 1; }
  std::string line; long checks = 0, bad = 0, tris = 0, kinds = 0;
  auto fail = [&](const std::string& k, const char* w, double a, double b) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: want %.12g got %.12g\n", k.c_str(), w, a, b); };
  const char* names[4] = {"kick", "vespa", "moto", "cruiser"};
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    int k = 0; while (k < 4 && g["kind"].s != names[k]) k++;
    const twowheel::Mount m = twowheel::mountFor((twowheel::Kind)k);
    const MeshBuilder o = twowheel::machine((twowheel::Kind)k);
    kinds++; tris += (long)o.indices.size() / 3;
    auto chk = [&](const char* w, double want, double got) { checks++; if (!numEq(want, got, 1e-9)) fail(g["kind"].s, w, want, got); };
    chk("tris", g["tris"].n, (double)o.indices.size() / 3); chk("nv", g["nv"].n, (double)o.vertexCount());
    std::vector<double> idx(o.indices.begin(), o.indices.end());
    chk("P", g["sums"]["P"].n, wsum(o.positions)); chk("N", g["sums"]["N"].n, wsum(o.normals)); chk("U", g["sums"]["U"].n, wsum(o.uvs)); chk("C", g["sums"]["C"].n, wsum(o.colors)); chk("I", g["sums"]["I"].n, wsum(idx));
    const twowheel::Vec3 v[3] = {m.root, m.grip, m.foot}; const char* mk[3] = {"root", "grip", "foot"};
    for (int a = 0; a < 3; a++) { chk(mk[a], g["mount"][mk[a]].a[0].n, v[a].x); chk(mk[a], g["mount"][mk[a]].a[1].n, v[a].y); chk(mk[a], g["mount"][mk[a]].a[2].n, v[a].z); }
  }
  std::printf("two_wheelers: %ld checks, %ld kinds, %ld tris, %ld mismatches\n", checks, kinds, tris, bad);
  return bad || kinds != 4 ? 1 : 0;
}
