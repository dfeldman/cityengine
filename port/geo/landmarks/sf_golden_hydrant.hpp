// landmarks/sf/golden-hydrant.ts — the Golden Fire Hydrant (kit dome + surfaceTag). Line-by-line; `// golden-hydrant.ts:N`.
#pragma once
#include "kit.hpp"

namespace geo {
namespace golden_hydrant_ts {  // file-local TS names (golden-hydrant.ts), apart from models.ts hydrant()
constexpr Rgb GOLD{0.86, 0.66, 0.2}, GOLD_DARK{0.66, 0.48, 0.13}, BRONZE{0.36, 0.26, 0.15};

// :54 A round outlet out of the barrel along (sx, sz), its hexagonal cap and the chain lug.
inline void nozzle(MeshBuilder& out, double sx, double sz, double y, double from, double len, double r, double tag) {
  const int N = 10;
  auto ring = [&](double d, double rr) {
    std::vector<V3> v;
    for (int k = 0; k < N; k++) {
      const double a = ((double)k / N) * M_PI * 2;
      const double u = std::cos(a) * rr, vv = std::sin(a) * rr;
      v.push_back({sx * d + (sz != 0 ? u : 0), y + vv, sz * d + (sx != 0 ? u : 0)});
    }
    return v;
  };
  auto seg = [&](double d0, double d1, double r0, double r1, const Rgb& c) {
    const auto A = ring(d0, r0), B = ring(d1, r1);
    for (int k = 0; k < N; k++) {
      const int k1 = (k + 1) % N;
      const double mx = (A[k][0] + A[k1][0]) / 2 - sx * d0, my = (A[k][1] + A[k1][1]) / 2 - y, mz = (A[k][2] + A[k1][2]) / 2 - sz * d0;
      const double L = jsOr1(jsHypot({mx, my, mz}));
      out.quad({{A[k], A[k1], B[k1], B[k]}}, {mx / L, my / L, mz / L}, UVQ, c, tag);
    }
    const V3 C = {sx * d1, y, sz * d1};
    for (int k = 0; k < N; k++) out.quad({{B[k], B[(k + 1) % N], C, C}}, {sx, 0, sz}, UVQ, c, tag);
  };
  seg(from - 0.02, from + len, r, r, GOLD);
  seg(from + len, from + len + 0.035, r * 1.25, r * 1.25, GOLD_DARK);
}
}  // namespace golden_hydrant_ts

// :29
inline void goldenHydrant(MeshBuilder& out, const Fit& = {}) {
  using namespace golden_hydrant_ts;
  const double metal = surfaceTag("metal");
  prism(out, 0, 0, 0, 0.07, 0.26, 12, GOLD_DARK, metal);
  prism(out, 0, 0, 0.07, 0.14, 0.2, 12, GOLD, metal);
  prism(out, 0, 0, 0.14, 0.74, 0.16, 12, GOLD, metal, 0.145);
  prism(out, 0, 0, 0.5, 0.56, 0.18, 12, GOLD_DARK, metal);
  prism(out, 0, 0, 0.74, 0.8, 0.2, 12, GOLD_DARK, metal);
  dome(out, 0, 0, 0.8, 0.17, 0.12, GOLD, 12);
  prism(out, 0, 0, 0.9, 0.98, 0.045, 5, GOLD_DARK, metal);
  for (double s : {-1.0, 1.0}) nozzle(out, s, 0, 0.6, 0.15, 0.06, 0.055, metal);
  nozzle(out, 0, 1, 0.42, 0.145, 0.09, 0.075, metal);
  box(out, 0, 0.012, 0.75, 0.3, 0.012, 0.2, BRONZE, metal);
  box(out, 0, 0.026, 0.75, 0.24, 0.004, 0.14, {0.5, 0.38, 0.2}, metal);
}

}  // namespace geo
