// landmarks/paris/citeu/maison-arts-metiers.ts (maisonArtsMetiers, maisonArtsMetiersNouvelle). `// file.ts:N` tags.
// Names live in geo::citeu_i_ts. onWall and cap are citeu_tunisie_ts's (identical bodies).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_citeu_tunisie.hpp"

namespace geo {
namespace citeu_i_ts {

using V = V3;
using P = P2;
using citeu_tunisie_ts::onWall;
using citeu_tunisie_ts::cap;

// maison-arts-metiers.ts:17-31
inline const Rgb BASE = hex("#ddd5c8"), PINK = hex("#d6bfb0"), TAN = hex("#cbb39c"), GREY = hex("#e6e2d8");
inline const Rgb GLASS = hex("#3c454c"), FRAME = hex("#e4e1d8"), ROOF = hex("#8d8a84"), DOOR = hex("#2c3236");
inline const Rgb SIGN = hex("#6a5a3e");
inline const double stone = surfaceTag("panel"), glassTag = surfaceTag("glass");
constexpr double GF = 3.6, FL = 2.9;
constexpr double BAY = 2.9;
constexpr double WIN_W = 1.25, WIN_H = 1.45, SILL = 0.8, GF_WIN_H = 2.4;
constexpr double PARAPET = 0.5;
constexpr double MIX[4] = {0.45, 0.25, 0.2, 0.1};
constexpr double ANC_STOREYS = 8, NOUV_STOREYS = 7, END_W = 13.8, END_EXTRA = 1;

// maison-arts-metiers.ts:36
inline double hash(double a, double b, double c) {
  const double s = jsSin(a * 127.1 + b * 311.7 + c * 74.7) * 43758.5453;
  return s - std::floor(s);
}
// maison-arts-metiers.ts:40 (nullptr = null)
inline const Rgb* pick(double r) {
  if (r < MIX[0]) return nullptr;
  if (r < MIX[0] + MIX[1]) return &PINK;
  return r < MIX[0] + MIX[1] + MIX[2] ? &TAN : &GREY;
}

// maison-arts-metiers.ts:52
inline void slab(MeshBuilder& out, const std::vector<P>& ring, double g, double y0, double s0, double storeys, double seed, bool entrance) {
  const int N = (int)ring.size();
  double area = 0;
  for (int i = 0; i < N; i++) { const P a = ring[i], b = ring[(i + 1) % N]; area += a.x * b.z - b.x * a.z; }
  const bool ccw = area > 0;
  const double top = g + GF + (storeys - 1) * FL;
  int doorEdge = -1;
  double best = INFINITY;
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double dx = b.x - a.x;
    const double nz = ccw ? -dx / L : dx / L;
    if (L > 6 && nz < -0.9 && std::fabs((a.x + b.x) / 2) < best) { best = std::fabs((a.x + b.x) / 2); doorEdge = i; }
  }
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.3) continue;
    const double dx = (b.x - a.x) / L, dz = (b.z - a.z) / L;
    const V n = ccw ? V{dz, 0, -dx} : V{-dz, 0, dx};
    // the wall, the parapet
    onWall(out, a, b, n, 0, L, y0, top + PARAPET, BASE, 0, stone);
    const double cols = std::max(1.0, jsRound(L / BAY)), step = L / cols;
    for (double s = s0; s < storeys; s++) {
      const double fy = s == 0 ? g : g + GF + (s - 1) * FL, fh = s == 0 ? GF : FL;
      for (int k = 0; k < (int)cols; k++) {
        const double t = (k + 0.5) * step;
        const Rgb* c = pick(hash(seed + i, k, s));
        if (c) onWall(out, a, b, n, k * step, (k + 1) * step, fy, fy + fh, *c, 0.02, stone);
        if (L < 2) continue;
        if (entrance && i == doorEdge && s == 0 && std::fabs(t - L / 2) < 4) continue;
        const double wy = s == 0 ? fy + 0.6 : fy + SILL, wh = s == 0 ? GF_WIN_H : WIN_H;
        onWall(out, a, b, n, t - WIN_W / 2 - 0.1, t + WIN_W / 2 + 0.1, wy - 0.1, wy + wh + 0.1, FRAME, 0.04);
        onWall(out, a, b, n, t - WIN_W / 2, t + WIN_W / 2, wy, wy + wh, GLASS, 0.06, glassTag);
      }
    }
    if (entrance && i == doorEdge) {
      // the glazed entrance with its sign
      onWall(out, a, b, n, L / 2 - 3.5, L / 2 + 3.5, g, g + GF + 0.4, DOOR, 0.08, glassTag);
      onWall(out, a, b, n, L / 2 - 1.8, L / 2 + 1.8, g + GF + 0.7, g + GF + 1.4, SIGN, 0.08);
    }
  }
  cap(out, ring, top + PARAPET, FRAME);
  cap(out, ring, top + 0.05, ROOF);
}

// maison-arts-metiers.ts:98
inline std::vector<P> ringOf(const Fit& fit) {
  if (fit.ring && fit.ring->size() >= 3) return *fit.ring;
  return {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
}

// maison-arts-metiers.ts:105
inline void maisonArtsMetiers(MeshBuilder& out, const Fit& fit) {
  slab(out, ringOf(fit), 0, -0.3, 0, ANC_STOREYS, 3, true);
}

// maison-arts-metiers.ts:109
inline void maisonArtsMetiersNouvelle(MeshBuilder& out, const Fit& fit) {
  const std::vector<P> ring = ringOf(fit);
  const double g = 0;
  slab(out, ring, g, -0.3, 0, NOUV_STOREYS, 41, false);
  // the two end blocks one storey higher
  double x0 = INFINITY, x1 = -INFINITY;
  for (const P& p : ring) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); }
  const double pairs[2][2] = {{x0, x0 + END_W}, {x1 - END_W, x1}};
  for (const auto& ab : pairs) {
    const double a = ab[0], b = ab[1];
    std::vector<double> zs;
    for (const P& p : ring) if (p.x >= a - 0.3 && p.x <= b + 0.3 && std::fabs(p.x - (a == x0 ? b : a)) > 1) zs.push_back(p.z);
    if (zs.size() < 2) continue;
    double z0 = INFINITY, z1 = -INFINITY;
    for (double z : zs) { z0 = std::min(z0, z); z1 = std::max(z1, z); }
    const double top = g + GF + (NOUV_STOREYS - 1) * FL;
    const std::vector<P> box = {{a, z0}, {b, z0}, {b, z1}, {a, z1}};
    slab(out, box, g, top, NOUV_STOREYS, NOUV_STOREYS + END_EXTRA, 77 + a, false);
  }
}

}  // namespace citeu_i_ts
}  // namespace geo
