// lmF7 (c): paris/monuments/modern.ts montparnasseFull (the Tour Montparnasse; the Grande Arche is paris_grande_arche.hpp). `// modern.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"

namespace geo {
namespace lmf4 {
namespace montpfull_ts {
constexpr double FIXED_ = 0;
inline Ring TOWER() {  // :113
  return monuments::ring({
  -12.4, -31.0, -2.3, -27.4, -1.6, -26.4, 0.1, -26.3, 1.8, -26.3, 2.5, -27.2, 13.0, -30.8, 15.6, -22.8, 16.8, -23.0,
  19.1, -10.9, 19.6, 0.8, 19.2, 6.3, 16.2, 23.3, 15.0, 23.0, 12.5, 30.9, 1.8, 27.5, 1.4, 26.6, -2.1, 26.6, -2.3, 27.5,
  -13.1, 31.0, -15.6, 22.8, -16.8, 23.1, -17.9, 18.3, -19.0, 11.1, -19.6, 0.1, -19.3, -6.7, -18.5, -14.4, -16.4, -23.3,
  -15.1, -23.0});
}
constexpr double MX = 19.6;  // :126
constexpr double MZ = 31.0;

// modern.ts:132
inline void tower(MeshBuilder& out) {
  const Rgb glass = {0.1, 0.1, 0.11};
  const Rgb mull = {0.24, 0.22, 0.2};
  const Rgb band = {0.36, 0.36, 0.36};
  const double top = 210;
  const Ring r = monuments::ccw(TOWER());
  Ring inner;
  for (const P2& p : r) inner.push_back({p.x * 0.88, p.z * 0.9});
  monuments::walls(out, inner, 0, 7, {0.32, 0.36, 0.38});
  for (size_t i = 0; i < r.size(); i += 2) prism(out, r[i].x * 0.97, r[i].z * 0.97, 0, 7, 0.45, 8, mull, FIXED_);
  const Rgb gl8 = shade(glass, 0.8);
  // (port) the bronze glass is one sheet a side, its mullions drawn by shaders/glass.gdshaderinc
  if (TOWER_SHEETS) for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i); if (e.L < 0.05) continue; const V2 k = glassCode({0.40, 0.35, 0.29}, false); const double nb = std::max(1.0, jsRound(e.L / 1.6)), nf = jsRound((top - 7) / 3.55);
    out.quad({{{e.a.x, 7, e.a.z}, {e.a.x + e.tx * e.L, 7, e.a.z + e.tz * e.L}, {e.a.x + e.tx * e.L, top, e.a.z + e.tz * e.L}, {e.a.x, top, e.a.z}}}, {e.nx, 0, e.nz}, {{{k[0], k[1]}, {k[0] + nb, k[1]}, {k[0] + nb, k[1] + nf}, {k[0], k[1] + nf}}}, {0.17, 0.165, 0.16}, surfaceTag("glass"));
  } else monuments::walls(out, r, 7, top, glass, &gl8);
  block(out, -12, 12, -20, 20, 6.6, 7.2, mull);
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L < 0.8) continue;
    const double n = std::max(1.0, jsRound(e.L / 1.6));
    if (!TOWER_SHEETS) for (int k = 0; k <= (int)n; k++) {
      const double u = (e.L * k) / n;
      const double x = e.a.x + e.tx * u + e.nx * 0.08;
      const double z = e.a.z + e.tz * u + e.nz * 0.08;
      out.quad({{{x - e.tx * 0.12, 7, z - e.tz * 0.12}, {x + e.tx * 0.12, 7, z + e.tz * 0.12}, {x + e.tx * 0.12, top - 9, z + e.tz * 0.12}, {x - e.tx * 0.12, top - 9, z - e.tz * 0.12}}},
               {e.nx, 0, e.nz}, UVQ, mull, FIXED_);
    }
    for (const double y : {7.2, 46.0, 85.0, 124.0, 163.0, top - 9}) {
      auto P = [&](double u, double yy) -> V3 { return {e.a.x + e.tx * u + e.nx * 0.1, yy, e.a.z + e.tz * u + e.nz * 0.1}; };
      out.quad({{P(0, y), P(e.L, y), P(e.L, y + 0.6), P(0, y + 0.6)}}, {e.nx, 0, e.nz}, UVQ, band, FIXED_);
    }
    auto P = [&](double u, double yy, double d) -> V3 { return {e.a.x + e.tx * u + e.nx * d, yy, e.a.z + e.tz * u + e.nz * d}; };
    out.quad({{P(0, top - 8.4, 0.12), P(e.L, top - 8.4, 0.12), P(e.L, top, 0.12), P(0, top, 0.12)}}, {e.nx, 0, e.nz}, UVQ, band, FIXED_);
    out.quad({{P(0, top, 0), P(e.L, top, 0), P(e.L, top + 2.2, 0), P(0, top + 2.2, 0)}}, {e.nx, 0, e.nz}, UVQ, {0.55, 0.62, 0.66}, FIXED_);
  }
  block(out, -9, 9, -14, 14, top, top + 4.5, band);
  prism(out, 0, 0, top + 4.5, top + 14, 0.45, 6, {0.85, 0.85, 0.85}, FIXED_, 0.15);
  for (const double z : {-9.0, 9.0}) prism(out, 4, z, top + 4.5, top + 13, 0.25, 6, {0.8, 0.3, 0.25}, FIXED_, 0.1);
}

// :128
inline void montparnasseFull(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, MX, MZ, [](MeshBuilder& q) { tower(q); });
}
}  // namespace montpfull_ts
}  // namespace lmf4
}  // namespace geo
