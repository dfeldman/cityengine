// cafe_diners test: runtime/geo/cafe_diners.hpp (cafe-diners.ts update's per-seat choices) against runtime/tests/golden/cafe-diners.jsonl (golden/cafe-diners.ts). Exact.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/cafe_diners_test.cpp -o runtime/build/cafe_diners_test   (repo root)
#include <cstdio>
#include <fstream>
#include "cafe_diners.hpp"
#include "golden.hpp"
#include "compare.hpp"

using namespace geo;

int main() {
  golden::Lines gf("runtime/tests/golden/cafe-diners.jsonl");
  if (!gf) { std::printf("FAIL no golden\n"); return 1; }
  std::string line; long checks = 0, bad = 0, rows = 0;
  auto same = [&](const Json& g, const double* c) { for (int i = 0; i < 3; i++) if (g.a[i].n != c[i]) return false; return true; };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const cafe_diners::Look l = cafe_diners::look(g["x"].n, g["z"].n, g["yaw"].n, (size_t)g["nv"].n);
    rows++; checks += 8;
    auto chk = [&](bool ok, const char* w) { if (!ok) { bad++; if (bad <= 8) std::printf("  FAIL row %ld %s\n", rows, w); } };
    chk(g["variant"].n == (double)l.variant, "variant"); chk(g["bx"].n == l.bx, "bx"); chk(g["bz"].n == l.bz, "bz"); chk(g["phase"].n == l.phase, "phase");
    chk(same(g["skin"], l.skin), "skin"); chk(same(g["top"], l.top), "top"); chk(same(g["bottom"], l.bottom), "bottom"); chk(same(g["hair"], l.hair), "hair");
  }
  std::printf("cafe_diners: %ld rows, %ld checks, %ld failed\n", rows, checks, bad);
  return bad || checks == 0 ? 1 : 0;
}
