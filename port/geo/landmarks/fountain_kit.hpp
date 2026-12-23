// fountain_kit.hpp — PORT-ONLY: the TypeScript's fountains draw their water as white sticks and their basins as plain tubes. While the game builds (painted_water::ON; never in the goldens) the kit's
// spout, jetRing, falls and basin (paris_lmt4_kit.hpp) come here instead: real jets and veils for shaders/water-flow, moulded kerbs with a wet, green-stained inside. The water travels through palaces::fitted.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "../fountain_turned.hpp"
#include "../painted_water.hpp"
#include "../tune.hpp"
namespace geo {
namespace fkit {
TUNE(double, JET_FAT, 1.7);      // a jet's half width, of the painted stick's radius
TUNE(double, JET_THIN, 0.022);   // and at least, metres
TUNE(double, VEIL_OUT, 0.35);    // how fast a veil leaves its rim, m/s
TUNE(double, MOULD, 0.07);       // how far a kerb's mouldings stand out
inline bool on() { return painted_water::ON; }
inline void spray(MeshBuilder& o, const V3& a, const V3& b, double rise, double r) {   // the same parabola the sticks followed
  const double up = std::max(rise, std::max(0.0, (b[1] - a[1]) / 4 + 0.02)); const double g = 9.81;
  double T, vy; if (up < 0.015) { T = std::sqrt(2 * std::max(0.02, a[1] - b[1]) / g); vy = 0; } else { T = std::sqrt(8 * up / g); vy = (b[1] - a[1] + 4 * up) / T; }
  const double w = std::max(JET_THIN, r * JET_FAT); o.water.push_back(water::jetF({a[0], a[1], a[2]}, {(b[0] - a[0]) / T, vy, (b[2] - a[2]) / T}, w, w * 1.6, true, b[1]));
}
/** straight up h metres from (x, y, z), falling back round itself, white where it lands */
inline void gush(MeshBuilder& o, double x, double y, double z, double h, double r, double land, double foam = 0) {
  const double v = std::sqrt(2 * 9.81 * h); o.water.push_back(water::jetF({x, y, z}, {0, v, 0}, r, r * 2.2, true, land));
  for (int i = 0; i < 5; i++) { const double a = i * 1.2566 + 0.3; o.water.push_back(water::jetF({x, y, z}, {std::sin(a) * 0.32, v * (0.93 - 0.05 * (i % 3)), std::cos(a) * 0.32}, r * 0.7, r * 2, true, land)); }
  if (foam > 0) o.water.push_back(water::splashF({x, land + 0.015, z}, foam));
}
inline void veil(MeshBuilder& o, const Ring& r, double y0, double y1) {   // a sheet over every edge of a convex rim
  double cx = 0, cz = 0; for (const P2& p : r) { cx += p.x / r.size(); cz += p.z / r.size(); }
  for (size_t i = 0; i < r.size(); i++) {
    P2 a = r[i], b = r[(i + 1) % r.size()]; if (std::hypot(b.x - a.x, b.z - a.z) < 1e-4) continue; const double nx = b.z - a.z, nz = -(b.x - a.x); if (nx * ((a.x + b.x) / 2 - cx) + nz * ((a.z + b.z) / 2 - cz) < 0) std::swap(a, b);
    o.water.push_back(water::sheetF({a.x, y1, a.z}, {b.x, y1, b.z}, VEIL_OUT, y1 - y0));
  }
}
/** a band of wall between two outlines (the same corners), smooth round a curve, its faces turned away from the middle (in: towards it) */
inline void band(MeshBuilder& o, const Ring& r, double d0, double y0, double d1, double y1, const Rgb& c, double tag, bool in = false) {
  const size_t n = r.size(); double cx = 0, cz = 0; for (const P2& p : r) { cx += p.x / n; cz += p.z / n; } const bool round = n >= 20; double run = 0;
  const auto off = [&](const P2& p, double d) { const double l = std::max(1e-6, std::hypot(p.x - cx, p.z - cz)); return P2{p.x + (p.x - cx) / l * d, p.z + (p.z - cz) / l * d}; };
  for (size_t i = 0; i < n; i++) {
    const P2 a = r[i], b = r[(i + 1) % n], a0 = off(a, d0), b0 = off(b, d0), a1 = off(a, d1), b1 = off(b, d1); const double L = std::hypot(b.x - a.x, b.z - a.z); if (L < 1e-5) continue;
    double ex = (b.z - a.z) / L, ez = -(b.x - a.x) / L; if (ex * ((a.x + b.x) / 2 - cx) + ez * ((a.z + b.z) / 2 - cz) < 0) { ex = -ex; ez = -ez; } const double s = in ? -1 : 1, dy = y1 - y0, dd = d1 - d0;
    const auto N = [&](const P2& p) { double nx = ex, nz = ez; if (round) { const double l = std::hypot(p.x - cx, p.z - cz); nx = (p.x - cx) / l; nz = (p.z - cz) / l; } return turned::V{nx * dy * s, -dd * s, nz * dy * s}; };
    const uint32_t v = (uint32_t)o.vertexCount(); const turned::V k{c[0], c[1], c[2]};
    turned::vert(o, {a0.x, y0, a0.z}, N(a), run, y0, k, tag); turned::vert(o, {b0.x, y0, b0.z}, N(b), run + L, y0, k, tag); turned::vert(o, {b1.x, y1, b1.z}, N(b), run + L, y1, k, tag); turned::vert(o, {a1.x, y1, a1.z}, N(a), run, y1, k, tag);
    turned::face(o, v, v + 1, v + 2); turned::face(o, v, v + 2, v + 3); run += L;
  }
}
/** the wall of a basin from y0 to y1 in place of a plain tube: plinth, hollow, die, roll and top; and the inside, wet and green to the water */
inline void kerbWall(MeshBuilder& o, const Ring& plan, const Ring& inner, double y0, double y1, const Rgb& stone, double level) {
  const double foot = y0 < 0.45 && y1 > 0.62 ? std::max(y0, 0.5) : y0, H = y1 - foot, m = std::min(MOULD, H * 0.16); const Rgb wet{stone[0] * 0.5, stone[1] * 0.52, stone[2] * 0.47}, green{0.16, 0.2, 0.1};
  if (foot > y0) band(o, plan, m, y0, m, foot, stone, 0);
  const double p[][2] = {{m, foot}, {m, foot + H * 0.2}, {m * 0.45, foot + H * 0.27}, {0, foot + H * 0.34}, {0, y1 - H * 0.3}, {m * 0.5, y1 - H * 0.24}, {m * 1.15, y1 - H * 0.17}, {m * 1.3, y1 - H * 0.1}, {m * 1.05, y1 - H * 0.03}, {0, y1}};
  for (int i = 0; i + 1 < 10; i++) band(o, plan, p[i][0], p[i][1], p[i + 1][0], p[i + 1][1], stone, 0);
  band(o, inner, 0, level + 0.035, 0, y1, wet, 0, true); band(o, inner, 0, level - 0.03, 0, level + 0.035, green, 0, true);
}
}  // namespace fkit
}  // namespace geo
