// lmF4: the rest of museums/modern.ts (ribbons, piers, terraceTree, archBand, railX); wound and hull are in paris_museums_modern.hpp.
// Line-by-line; `// modern.ts:N`. Namespace geo::lmf4::modern_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_museums_modern.hpp"

namespace geo {
namespace lmf4 {
namespace modern_ts {
using geo::modern_ts::wound;
using geo::modern_ts::hull;
using YS = std::vector<std::array<double, 2>>;

// modern.ts:38
inline void ribbons(MeshBuilder& out, const std::vector<Ring>& rings, const YS& ys, const Rgb& c, double d = 0.06, double end = 0.3, double min = 2) {
  for (const Ring& r : wound(rings)) {
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      if (e.L < min) continue;
      auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
      for (const auto& yy : ys) out.quad({{P(end, yy[0]), P(e.L - end, yy[0]), P(e.L - end, yy[1]), P(end, yy[1])}}, V3{e.nx, 0, e.nz}, UVQ, c, 0);
    }
  }
}

// modern.ts:50
inline void piers(MeshBuilder& out, const std::vector<Ring>& rings, double y0, double y1, double pitch, double w, const Rgb& c, double d = 0.1, double min = 4) {
  for (const Ring& r : wound(rings)) {
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      if (e.L < min) continue;
      const double n = std::max(1.0, jsRound(e.L / pitch));
      auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
      for (int j = 0; j <= (int)n; j++) {
        const double u = (e.L * j) / n;
        out.quad({{P(std::max(0.0, u - w / 2), y0), P(std::min(e.L, u + w / 2), y0), P(std::min(e.L, u + w / 2), y1), P(std::max(0.0, u - w / 2), y1)}}, V3{e.nx, 0, e.nz}, UVQ, c, 0);
      }
    }
  }
}

// modern.ts:66
inline void terraceTree(MeshBuilder& out, double x, double z, double y, double r, const Rgb& leaf) {
  prism(out, x, z, y, y + r * 0.9, r * 0.1, 4, {0.27, 0.22, 0.17}, 0);
  prism(out, x, z, y + r * 0.6, y + r * 1.5, r * 0.7, 6, shade(leaf, 0.86), 0, r);
  prism(out, x, z, y + r * 1.5, y + r * 2.5, r, 6, leaf, 0, r * 0.34);
}

// modern.ts:73
inline void archBand(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double rise, double thick, const Rgb& c) {
  const int n = 12;
  auto u = [&](int i) { return ((double)i / n) * 2 - 1; };
  auto X = [&](int i) { return x0 + ((x1 - x0) * i) / n; };
  auto Y = [&](int i) { return y + rise * (1 - u(i) * u(i)); };
  for (int i = 0; i < n; i++) {
    const double a = X(i), b = X(i + 1), ya = Y(i), yb = Y(i + 1);
    out.quad({{{a, ya, z0}, {b, yb, z0}, {b, yb + thick, z0}, {a, ya + thick, z0}}}, {0, 0, -1}, UVQ, c, 0);
    out.quad({{{b, yb, z1}, {a, ya, z1}, {a, ya + thick, z1}, {b, yb + thick, z1}}}, {0, 0, 1}, UVQ, c, 0);
    out.quad({{{a, ya + thick, z0}, {b, yb + thick, z0}, {b, yb + thick, z1}, {a, ya + thick, z1}}}, {0, 1, 0}, UVQ, shade(c, 1.05), 0);
    out.quad({{{a, ya, z1}, {b, yb, z1}, {b, yb, z0}, {a, ya, z0}}}, {0, -1, 0}, UVQ, shade(c, 0.7), 0);
  }
}

// modern.ts:88
inline void railX(MeshBuilder& out, double x0, double x1, double z, double y, double h, double step, const Rgb& c) {
  block(out, x0, x1, z - 0.04, z + 0.04, y + h - 0.06, y + h, c);
  const double n = std::max(1.0, jsRound((x1 - x0) / step));
  for (int i = 0; i <= (int)n; i++) {
    const double x = x0 + ((x1 - x0) * i) / n;
    block(out, x - 0.025, x + 0.025, z - 0.025, z + 0.025, y, y + h, c);
  }
}
}  // namespace modern_ts
}  // namespace lmf4
}  // namespace geo
