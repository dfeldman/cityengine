// two_wheelers test: runtime/geo/two_wheelers.hpp (avatarkit twoWheelerParts + mountFor(kind, null) as two-wheelers.ts machine()) against golden/out/two-wheelers.jsonl
// (golden/two_wheelers.ts): triangle and vertex counts, the position-weighted sums of every vertex stream, and the mount, per type, at 1e-9.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/two_wheelers_test.cpp -o runtime/build/two_wheelers_test && runtime/build/two_wheelers_test
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "two_wheelers.hpp"

using namespace geo;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }

int main(int argc, char** argv) {
  std::ifstream f(argc > 1 ? argv[1] : "runtime/golden/out/two-wheelers.jsonl");
  if (!f) { std::printf("FAIL no golden\n"); return 1; }
  std::string line; long checks = 0, bad = 0, tris = 0, kinds = 0, paints = 0, leans = 0;
  auto fail = [&](const std::string& k, const char* w, double a, double b) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: want %.12g got %.12g\n", k.c_str(), w, a, b); };
  const char* names[4] = {"kick", "vespa", "moto", "cruiser"};
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    if (g.has("t") && g["t"].s == "paint") {   // two-wheelers.ts PAINT / hash01 / pick: each id's frame colour
      int kk = 0; while (kk < 4 && g["kind"].s != names[kk]) kk++;
      for (size_t i = 0; i < g["ids"].a.size(); i++) {
        const double* c = twowheel::paintOf((twowheel::Kind)kk, g["ids"].a[i].n);
        for (int q = 0; q < 3; q++) { checks++; if (!numEq(g["c"].a[i].a[(size_t)q].n, c[q], 1e-12)) fail(g["kind"].s, "paint", g["c"].a[i].a[(size_t)q].n, c[q]); }
      }
      paints++; continue;
    }
    if (g.has("t") && g["t"].s == "lean") {   // two-wheelers.ts:233-258 the roll per vehicle per frame, with a vehicle that drops out forgotten
      twowheel::LeanTracks tr;
      for (const Json& fr : g["frames"].a) {
        tr.beginFrame();
        const double dt = fr.a[0].n;
        for (size_t i = 1; i + 3 < fr.a.size(); i += 4) {
          const double r = tr.step((long)fr.a[i].n, fr.a[i + 1].n, fr.a[i + 2].n, dt);
          checks++; if (!numEq(fr.a[i + 3].n, r, 1e-12)) fail("lean", "roll", fr.a[i + 3].n, r);
        }
        tr.endFrame();
      }
      leans++; continue;
    }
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
  std::printf("two_wheelers: %ld checks, %ld kinds, %ld tris, %ld paint tables, %ld lean runs, %ld mismatches\n", checks, kinds, tris, paints, leans, bad);
  return bad || kinds != 4 || paints != 4 || leans != 1 ? 1 : 0;
}
