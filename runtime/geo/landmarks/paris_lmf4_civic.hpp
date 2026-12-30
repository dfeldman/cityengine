// lmF4: museums/civic.ts (bands, rustic, archesRound, stack). Line-by-line; `// civic.ts:N`. Namespace geo::lmf4::mcivic_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"

namespace geo {
namespace lmf4 {
namespace mcivic_ts {
// civic.ts:18
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return a;
}
// civic.ts:21 The edges of an outline, wound so each faces out, longer than `min`.
inline std::vector<EdgeAt> edges(const Ring& ring, double min) {
  const Ring r = area(ring) > 0 ? ring : Ring(ring.rbegin(), ring.rend());
  std::vector<EdgeAt> out;
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L >= min) out.push_back(e);
  }
  return out;
}
// civic.ts:30
inline void bands(MeshBuilder& out, const Ring& ring, const std::vector<double>& ys, double h, double d, const Rgb& c, double min = 1.5) {
  for (const EdgeAt& e : edges(ring, min)) {
    auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
    for (const double y : ys) {
      out.quad({{P(0, y), P(e.L, y), P(e.L, y + h), P(0, y + h)}}, V3{e.nx, 0, e.nz}, UVQ, c, 0);
      out.quad({{P(0, y + h), P(e.L, y + h), V3{e.b.x, y + h, e.b.z}, V3{e.a.x, y + h, e.a.z}}}, V3{0, 1, 0}, UVQ, c, 0);
    }
  }
}
// civic.ts:41
inline void rustic(MeshBuilder& out, const Ring& ring, double y0, double y1, double step, const Rgb& c, double min = 1.5) {
  std::vector<double> ys;
  for (double y = y0 + step; y < y1 - 0.1; y += step) ys.push_back(y);
  bands(out, ring, ys, 0.09, 0.04, c, min);
}
// civic.ts:48
inline void archesRound(MeshBuilder& out, const Ring& ring, double y0, double h, double w, double bay, const Rgb& c, double d = 0.1, double min = 4) {
  const double r = w / 2;
  const double spring = y0 + std::max(0.0, h - r);
  for (const EdgeAt& e : edges(ring, min)) {
    const double n = std::max(1.0, jsRound((e.L - 1.2) / bay));
    const double step = (e.L - 1.2) / n;
    auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
    const V3 N = {e.nx, 0, e.nz};
    for (int j = 0; j < (int)n; j++) {
      const double u = 0.6 + step * (j + 0.5);
      out.quad({{P(u - r, y0), P(u + r, y0), P(u + r, spring), P(u - r, spring)}}, N, UVQ, c, 0);
      for (int k = 0; k < 5; k++) {
        const double a0 = ((double)k / 5) * M_PI;
        const double a1 = ((double)(k + 1) / 5) * M_PI;
        out.quad({{P(u, spring), P(u + jsCos(a0) * r, spring + jsSin(a0) * r), P(u + jsCos(a1) * r, spring + jsSin(a1) * r), P(u, spring)}}, N, UVQ, c, 0);
      }
    }
  }
}
// civic.ts:69
inline void stack(MeshBuilder& out, double x, double z, double y0, double y1, double hw, double hd, const Rgb& c, const Rgb& pot) {
  out.quad({{{x - hw, y0, z - hd}, {x + hw, y0, z - hd}, {x + hw, y1, z - hd}, {x - hw, y1, z - hd}}}, {0, 0, -1}, UVQ, c, 0);
  out.quad({{{x + hw, y0, z + hd}, {x - hw, y0, z + hd}, {x - hw, y1, z + hd}, {x + hw, y1, z + hd}}}, {0, 0, 1}, UVQ, c, 0);
  out.quad({{{x - hw, y0, z + hd}, {x - hw, y0, z - hd}, {x - hw, y1, z - hd}, {x - hw, y1, z + hd}}}, {-1, 0, 0}, UVQ, c, 0);
  out.quad({{{x + hw, y0, z - hd}, {x + hw, y0, z + hd}, {x + hw, y1, z + hd}, {x + hw, y1, z - hd}}}, {1, 0, 0}, UVQ, c, 0);
  out.quad({{{x - hw, y1, z - hd}, {x + hw, y1, z - hd}, {x + hw, y1, z + hd}, {x - hw, y1, z + hd}}}, {0, 1, 0}, UVQ, c, 0);
  for (const double s : {-0.5, 0.5}) prism(out, x + s * hw, z, y1, y1 + 0.5, 0.14, 6, pot, 0, 0.11);
}
}  // namespace mcivic_ts
}  // namespace lmf4
}  // namespace geo
