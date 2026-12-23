// landmarks/paris/venues/gardens.ts — the great gardens' structures: the Luxembourg's Grand Bassin and terrace walls, its bandstand,
// the Tuileries' two basins, their chairs and cafe kiosks, and Monceau's Naumachie, line-by-line. `// gardens.ts:N` tags.
// Public: geo::venues_gardens; file-local: geo::venues_gardens_ts. Side channel: out.water (pools, jets, splashes, sheets) is not
// modelled in the C++ MeshBuilder, so those pushes are documented no-ops. quadN is bowl.ts's (private copy).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "../furniture_marks.hpp"
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace venues_gardens_ts {

inline constexpr double kPi = 3.141592653589793;

// gardens.ts:35-38
inline const Rgb STONE = {0.84, 0.8, 0.7};
inline const Rgb STONE_DK = {0.7, 0.66, 0.57};
inline const Rgb CHAIR = {0.24, 0.42, 0.3};

using GFn = std::function<double(double, double)>;

// bowl.ts:39 A quad whose normal is worked out from its corners and turned to agree with `want`.
inline void quadN(MeshBuilder& out, const std::array<V3, 4>& p, const V3& want, const Rgb& c, double tag = FIXED) {
  const double d1[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
  const double d2[3] = {p[3][0] - p[1][0], p[3][1] - p[1][1], p[3][2] - p[1][2]};
  V3 n = {d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]};
  const double l = jsHypot({n[0], n[1], n[2]});
  if (l < 1e-9) return;
  n = {n[0] / l, n[1] / l, n[2] / l};
  if (n[0] * want[0] + n[1] * want[1] + n[2] * want[2] < 0) n = {-n[0], -n[1], -n[2]};
  out.quad(p, n, UVQ, c, tag);
}

// gardens.ts:42 a stone coping round a ring
inline void coping(MeshBuilder& out, const Ring& ring, const GFn& g, double w, double h) {
  const double ash = surfaceTag("ashlar");
  const size_t n = ring.size();
  double cx = 0, cz = 0;
  for (const P2& p : ring) cx = cx + p.x;
  for (const P2& p : ring) cz = cz + p.z;
  cx = cx / n; cz = cz / n;  // gardens.ts:46
  for (size_t i = 0; i < n; i++) {  // gardens.ts:48
    const P2 a = ring[i], b = ring[(i + 1) % n];
    auto out_ = [&](const P2& p, double d) -> P2 {
      const double dx = p.x - cx, dz = p.z - cz;
      const double l = jsOr1(jsHypot({dx, dz}));
      return {p.x + (dx / l) * d, p.z + (dz / l) * d};
    };
    const P2 ao = out_(a, w), bo = out_(b, w);
    const double ya = g(a.x, a.z) + h, yb = g(b.x, b.z) + h;
    const double mx = (a.x + b.x) / 2 - cx, mz = (a.z + b.z) / 2 - cz;
    const double ml = jsOr1(jsHypot({mx, mz}));
    quadN(out, {{{a.x, ya, a.z}, {b.x, yb, b.z}, {bo.x, yb, bo.z}, {ao.x, ya, ao.z}}}, {0, 1, 0}, STONE, ash);  // gardens.ts:60
    quadN(out, {{{ao.x, ya, ao.z}, {bo.x, yb, bo.z}, {bo.x, yb - h - 0.6, bo.z}, {ao.x, ya - h - 0.6, ao.z}}}, {mx / ml, 0, mz / ml}, STONE_DK, ash);
    quadN(out, {{{a.x, ya, a.z}, {b.x, yb, b.z}, {b.x, yb - h - 0.9, b.z}, {a.x, ya - h - 0.9, a.z}}}, {-mx / ml, 0, -mz / ml}, STONE_DK, ash);
  }
}

// gardens.ts:67 a ring of the Tuileries' green chairs facing a basin
inline void chairs(MeshBuilder& out, double cx, double cz, double r, int n, const GFn& g, double seed) {
  const double met = surfaceTag("metal");
  for (int i = 0; i < n; i++) {
    const double jit = jsSin(i * 12.9898 + seed) * 43758.5453;  // gardens.ts:70
    const double f = jit - std::floor(jit);
    if (f < 0.3) continue;
    const double a = ((double)i / n) * kPi * 2 + f * 0.05;
    const double rr = r + f * 1.5;
    const double x = cx + jsSin(a) * rr, z = cz + jsCos(a) * rr;
    const double y = g(x, z);
    { const double q = f * 137.0 - std::floor(f * 137.0); if (fine::mark(out, q < .45 ? fine::CHAIR : q < .78 ? fine::ARMCHAIR : fine::RECLINER, x, y, z, a + kPi + (q - .5) * .35, CHAIR)) continue; }   // (port) furniture_fine.hpp
    box(out, x, y + 0.45, z, 0.24, 0.03, 0.24, CHAIR, met);  // gardens.ts:78
    box(out, x + jsSin(a) * 0.22, y + 0.75, z + jsCos(a) * 0.22, std::abs(jsCos(a)) * 0.22 + 0.03, 0.28, std::abs(jsSin(a)) * 0.22 + 0.03, CHAIR, met);
    for (double k : {-1.0, 1.0}) box(out, x + jsCos(a) * 0.2 * k, y + 0.22, z - jsSin(a) * 0.2 * k, 0.03 + std::abs(jsSin(a)) * 0.2, 0.22, 0.03 + std::abs(jsCos(a)) * 0.2, {0.18, 0.3, 0.22}, met);
  }
}

// gardens.ts:85 a regular polygon's ring, vertex k at angle phase + k*2pi/n
inline Ring poly(int n, double r, double phase, double sx = 1, double sz = 1) {
  Ring o;
  for (int k = 0; k < n; k++) o.push_back({jsCos(phase + (k * 2 * kPi) / n) * r * sx, jsSin(phase + (k * 2 * kPi) / n) * r * sz});
  return o;
}

// gardens.ts:38
inline const Rgb WATER = {0.3, 0.4, 0.42};
// gardens.ts:89 a vertical jet and its splash, onto out.water
inline void jet(MeshBuilder& out, double x, double y, double z, double h, double width = 0.3) {
  out.water.push_back(water::jetF({x, y, z}, {0, std::sqrt(2 * 9.81 * h), 0}, width, 0.6));
  out.water.push_back(water::splashF({x, y - 0.1, z}, jsMax(1.2, h * 0.35)));
}
inline water::Feature poolOf(const Ring& r, double y) { return water::poolF(r, y, WATER); }

// gardens.ts:97 the terrace walls, in the entry's frame
inline const std::vector<std::vector<double>>& LUX_WALLS() {
  static const std::vector<std::vector<double>> v = {
    {-45.5, -73.6, -45.7, -98.3, -40.1, -98.2, -39.9, -105.2, -39.6, -108.7, -38.8, -112, -38, -115.2, -36.8, -118.3, -35.1, -121.6, -33.3, -124.5, -31.4, -127.2, -29.1, -129.9, -26, -132.5},
    {44, -73.6, 43.9, -97.8, 38.6, -97.8, 38.6, -100.4, 38.4, -102.8, 38.2, -105.6, 37.7, -109.5, 37.1, -112, 36, -115.8, 34.4, -119.5, 32.4, -123.2, 29.5, -126.9, 27, -130.1, 23.6, -132.9},
    {44.1, -65.1, 44.3, -45.5, 50.1, -45.2, 55.4, -44.4, 59.3, -43.2, 63.6, -41.7, 68, -39.4, 71.8, -37, 75.7, -34, 79.3, -30.1, 82, -26.5, 84.8, -22.5, 87, -18.1, 88.4, -14.6, 89.3, -11.3, 89.8, -8.3, 90.3, -3.9},
    {90.4, 5.3, 89.7, 10.4, 88.6, 14.9, 87, 19.5, 84.8, 23.7, 82.2, 27.6, 79.7, 30.8, 76, 34.7, 72.8, 37.2, 68.8, 40, 64.8, 42.4, 60.4, 44.3, 55.9, 45.8, 50.9, 46.4, 51.4, 80.9, 56.4, 81.6, 61, 82.9, 65.4, 84.9, 70, 87.4, 73.7, 90.3, 77.9, 94.5, 81.9, 99.1, 84.9, 102.6},
    {-45, -64.9, -45.2, -55.5, -45.2, -45.8, -50.3, -45.6, -55, -44.7, -59.6, -43.3, -64.2, -41.5, -68.3, -39.3, -72.5, -36.5, -76, -33.5, -79.3, -30.1, -82.3, -26.3, -84.8, -22.3, -87, -18.1, -88.6, -13.5, -89.8, -8.9, -90.4, -4.1},
    {-90.4, 5.5, -89.4, 11.7, -87.6, 16.7, -85.2, 22.1, -82.4, 26.9, -78.4, 31.8, -74, 35.8, -69.6, 39.3, -64.6, 42, -59.1, 44.4, -54.9, 45.6, -49.2, 46.8, -48.7, 80.7, -55.9, 82.4, -60.8, 84.2, -65.9, 87, -69.7, 89.5, -71.5, 90.9},
    {-88, 115.9, -87.2, 112.5, -85.6, 108.5, -83.5, 104.4, -81.4, 101.1, -78.1, 97.2},
  };
  return v;
}

// gardens.ts:244 The octagon's coping: a broad top, a rounded nosing over the water, the wet inner wall below.
inline void octCoping(MeshBuilder& out, const Ring& ring, double g0) {
  const double ash = surfaceTag("ashlar");
  const Rgb WET = {0.46, 0.45, 0.4};
  const double W = 1.15, H = 0.38, rn = 0.12;
  const size_t n = ring.size();
  std::vector<std::array<double, 2>> prof = {{W, -0.3}, {W, H - 0.04}, {W - 0.04, H}};  // gardens.ts:251
  for (int k = 0; k <= 4; k++) {
    const double t = ((double)k / 4) * (kPi / 2);
    prof.push_back({rn - jsSin(t) * rn, H - rn + jsCos(t) * rn});
  }
  prof.push_back({0, 0.12});
  prof.push_back({0, -0.7});
  for (size_t i = 0; i < n; i++) {  // gardens.ts:257
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double la = jsHypot({a.x, a.z}), lb = jsHypot({b.x, b.z});
    const double k = 1 / jsCos(kPi / n);  // gardens.ts:261
    auto at = [&](const P2& p, double l, double d) -> std::array<double, 2> { return {p.x + (p.x / l) * d * k, p.z + (p.z / l) * d * k}; };
    for (size_t j = 0; j + 1 < prof.size(); j++) {  // gardens.ts:263
      const double d0 = prof[j][0], y0 = prof[j][1], d1 = prof[j + 1][0], y1 = prof[j + 1][1];
      const auto A0 = at(a, la, d0), B0 = at(b, lb, d0), A1 = at(a, la, d1), B1 = at(b, lb, d1);
      const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2, ml = jsHypot({mx, mz});
      const double dd = d1 - d0, dy = y1 - y0;
      const double nr = dy, ny = -dd;
      const V3 want = {(mx / ml) * nr, ny, (mz / ml) * nr};
      const Rgb col = j >= prof.size() - 2 ? WET : j == 0 ? STONE_DK : STONE;
      quadN(out, {{{A1[0], g0 + y1, A1[1]}, {B1[0], g0 + y1, B1[1]}, {B0[0], g0 + y0, B0[1]}, {A0[0], g0 + y0, A0[1]}}}, want, col, ash);  // gardens.ts:272
    }
  }
}

// gardens.ts:328 One green chair at (x, y, z) facing `yaw` (0 = +z); `lounge`: the low reclining one.
inline void tuileriesChair(MeshBuilder& out, double x, double y, double z, double yaw, bool lounge) {
  if (fine::mark(out, lounge ? fine::RECLINER : fine::pick(x * 3.1 + z * 7.7, 3) ? fine::CHAIR : fine::ARMCHAIR, x, y, z, yaw, CHAIR)) return;   // (port) furniture_fine.hpp
  const double met = surfaceTag("metal");
  const Rgb LEG = {0.17, 0.3, 0.22};
  const double fx = jsSin(yaw), fz = jsCos(yaw);
  auto P = [&](double f, double up, double side = 0) -> V3 { return {x + fx * f + fz * side, y + up, z + fz * f - fx * side}; };
  const double sh = lounge ? 0.3 : 0.45;
  const double sd = lounge ? 0.5 : 0.42;
  strut(out, P(-sd / 2, sh), P(sd / 2, sh - (lounge ? 0.05 : 0)), 0.44, 0.04, CHAIR, met);  // gardens.ts:336
  const V3 back = lounge ? P(-sd / 2 - 0.42, sh + 0.55) : P(-sd / 2 - 0.08, sh + 0.42);
  strut(out, P(-sd / 2, sh + 0.02), back, 0.44, 0.03, CHAIR, met);
  for (double sd2 : {-0.2, 0.2}) {  // gardens.ts:339
    strut(out, P(sd / 2 - 0.03, 0, sd2), P(-sd / 2 + 0.03, sh, sd2), 0.025, 0.025, LEG, met, false);
    strut(out, P(-sd / 2 + 0.03, 0, sd2), P(sd / 2 - 0.03, sh, sd2), 0.025, 0.025, LEG, met, false);
  }
}

// gardens.ts:282 The Tuileries' green metal chairs round a basin, in clumps.
inline void chairGroups(MeshBuilder& out, const Ring& ring, double w, const GFn& g, double seed) {
  double st = seed * 9973 + 17;
  auto rnd = [&]() -> double { st = std::fmod(st * 16807, 2147483647.0); return st / 2147483647.0; };
  const int n = (int)ring.size();
  std::vector<double> per;
  double L = 0;
  for (int i = 0; i < n; i++) { per.push_back(L); const P2 a = ring[i], b = ring[(i + 1) % n]; L += jsHypot({b.x - a.x, b.z - a.z}); }
  struct OnRing { double x, z, nx, nz; };
  auto onRing = [&](double s) -> OnRing {  // gardens.ts:289
    s = std::fmod(std::fmod(s, L) + L, L);
    int i = n - 1;
    while (per[i] > s) i--;
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double len = jsHypot({b.x - a.x, b.z - a.z}), t = (s - per[i]) / len;
    const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2, ml = jsHypot({mx, mz});
    return {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t, mx / ml, mz / ml};
  };
  double s = rnd() * 10;  // gardens.ts:298
  while (s < L - 4) {
    const double size = 2 + std::floor(rnd() * 6);
    const double kind = rnd();
    const OnRing c = onRing(s);
    const double off = w + 0.9 + rnd() * 2.2;
    const double gx = c.x + c.nx * off, gz = c.z + c.nz * off;
    const double face = jsAtan2(-c.nx, -c.nz);
    for (int k = 0; k < size; k++) {  // gardens.ts:306
      double x, z, yaw;
      if (kind < 0.35) {
        const double along = (k - (size - 1) / 2) * (0.75 + rnd() * 0.4);
        x = gx - c.nz * along + c.nx * (rnd() - 0.5) * 0.5;
        z = gz + c.nx * along + c.nz * (rnd() - 0.5) * 0.5;
        yaw = face + (rnd() - 0.5) * 0.7;
      } else if (kind < 0.6) {
        const double a = (k / size) * kPi * 2 + rnd() * 0.5, rr = 0.7 + size * 0.12;
        x = gx + jsSin(a) * rr + c.nx * 0.8; z = gz + jsCos(a) * rr + c.nz * 0.8;
        yaw = jsAtan2(gx + c.nx * 0.8 - x, gz + c.nz * 0.8 - z) + (rnd() - 0.5) * 0.6;
      } else {
        x = gx + (rnd() - 0.5) * 3.5; z = gz + (rnd() - 0.5) * 3.5;
        yaw = face + (rnd() - 0.5) * 2.4;
      }
      tuileriesChair(out, x, g(x, z), z, yaw, rnd() < 0.3);  // gardens.ts:321
    }
    s += 3 + size * 0.9 + rnd() * 9;
  }
}

inline double groundOr(const Fit& fit, double x, double z, double dflt) { return fit.groundAt ? fit.groundAt(x, z) : dflt; }

}  // namespace venues_gardens_ts

namespace venues_gardens {
using namespace venues_gardens_ts;

// gardens.ts:107
inline void luxembourgBassin(MeshBuilder& out, const Fit& fit) {
  const double ash = surfaceTag("ashlar");
  const GFn G = [&](double x, double z) -> double { return groundOr(fit, x, z, 0.5); };
  const Ring oct = {{24.2, 14.5}, {10.4, 28.4}, {-9.3, 28.4}, {-23.8, 14.4}, {-23.7, -14.2}, {-9.6, -28.3}, {10.1, -28.3}, {24.3, -14}};  // gardens.ts:111
  double g0 = INFINITY;
  for (const P2& p : oct) g0 = std::min(g0, G(p.x, p.z));  // gardens.ts:112
  coping(out, oct, [&](double, double) { return g0; }, 0.7, 0.45);  // gardens.ts:113
  out.water.push_back(poolOf(oct, g0 + 0.15));  // :114
  prism(out, 0, 0, g0 - 0.5, g0 + 0.6, 3.2, 20, STONE, ash);  // gardens.ts:116
  prism(out, 0, 0, g0 + 0.6, g0 + 2.4, 0.9, 12, STONE, ash);
  for (int i = 0; i < 3; i++) {  // gardens.ts:118
    const double a = ((double)i / 3) * kPi * 2;
    prism(out, jsSin(a) * 0.9, jsCos(a) * 0.9, g0 + 0.6, g0 + 2.6, 0.32, 8, {0.42, 0.44, 0.38}, surfaceTag("copper"));
  }
  prism(out, 0, 0, g0 + 2.6, g0 + 3.0, 0.5, 16, STONE, ash, 1.7);  // gardens.ts:122
  prism(out, 0, 0, g0 + 3.0, g0 + 3.2, 1.7, 16, STONE, ash);
  jet(out, 0, g0 + 3.25, 0, 5.5, 0.35);  // gardens.ts:124
  out.water.push_back(water::sheetF({-1.6, g0 + 3.2, 0}, {1.6, g0 + 3.2, 0}, 0.4, 2.6));  // :125
  struct Boat { double x, z; Rgb c; };
  const std::vector<Boat> boats = {{-8, 6, {0.85, 0.2, 0.15}}, {6, -12, {0.95, 0.95, 0.9}}, {12, 9, {0.2, 0.4, 0.75}}, {-14, -9, {0.95, 0.75, 0.2}}, {2, 18, {0.2, 0.6, 0.35}}, {-4, -20, {0.85, 0.2, 0.15}}};  // gardens.ts:127
  for (const Boat& bt : boats) {  // gardens.ts:128
    const double x = bt.x, z = bt.z;
    box(out, x, g0 + 0.25, z, 0.4, 0.1, 0.13, {0.5, 0.32, 0.18}, surfaceTag("planks"));
    box(out, x - 0.05, g0 + 0.85, z, 0.25, 0.5, 0.015, bt.c, 0);
    box(out, x - 0.05, g0 + 0.85, z, 0.02, 0.55, 0.02, {0.4, 0.3, 0.2}, 0);
  }
  chairs(out, 0, 0, 30.5, 90, G, 7);  // gardens.ts:133

  for (const std::vector<double>& flat : LUX_WALLS()) {  // gardens.ts:136
    Ring pts;
    for (size_t i = 0; i < flat.size(); i += 2) pts.push_back({flat[i], flat[i + 1]});
    double run = 0;
    for (size_t i = 0; i + 1 < pts.size(); i++) {  // gardens.ts:140
      const P2 a = pts[i], b = pts[i + 1];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.05) continue;
      const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
      const double ya = G(a.x, a.z), yb = G(b.x, b.z);
      const double yBase = std::min(ya, yb) - 0.5;
      const double yTop = std::max(ya, yb) + 1.0;
      strut(out, {a.x - tx * 0.3, (yBase + yTop) / 2, a.z - tz * 0.3}, {b.x + tx * 0.3, (yBase + yTop) / 2, b.z + tz * 0.3}, 0.6, yTop - yBase, STONE_DK, ash);  // gardens.ts:149
      const double m = std::max(1.0, jsRound(L / 0.6));  // gardens.ts:151
      for (int k = 0; k < m; k++) {
        const double f = (k + 0.5) / m;
        prism(out, a.x + (b.x - a.x) * f, a.z + (b.z - a.z) * f, yTop, yTop + 0.75, 0.12, 4, STONE, ash, 0.08, false);  // gardens.ts:154
      }
      strut(out, {a.x, yTop + 0.83, a.z}, {b.x, yTop + 0.83, b.z}, 0.5, 0.16, STONE, ash);  // gardens.ts:156
      run += L;
      if (run > 16 && L > 2) {  // gardens.ts:158
        run = 0;
        const double side = jsOr1(jsSign((a.x + b.x) / 2));  // gardens.ts:161
        const double qx = (a.x + b.x) / 2 + side * 2.2, qz = (a.z + b.z) / 2;
        const double qy = G(qx, qz);
        box(out, qx, qy + 0.9, qz, 0.6, 0.9, 0.6, STONE, ash);  // gardens.ts:164
        prism(out, qx, qz, qy + 1.8, qy + 3.4, 0.42, 8, {0.92, 0.9, 0.85}, ash, 0.3);
        dome(out, qx, qz, qy + 3.4, 0.22, 0.32, {0.92, 0.9, 0.85}, 8);
      }
    }
  }
}

// gardens.ts:174
inline void luxembourgKiosque(MeshBuilder& out, const Fit& fit) {
  const double met = surfaceTag("metal");
  const double ash = surfaceTag("ashlar");
  const double R = std::min(std::max(std::min(fit.hx, fit.hz), 4.5), 7.0);
  const double g = groundOr(fit, 0, 0, 0.5);
  const Rgb IRON = {0.2, 0.3, 0.25};
  const Rgb ZINC = {0.5, 0.54, 0.55};
  prism(out, 0, 0, g - 0.5, g + 1.1, R, 16, STONE, ash);  // gardens.ts:182
  prism(out, 0, 0, g + 1.1, g + 1.2, R + 0.1, 16, STONE_DK, ash);
  for (int k = 0; k < 4; k++) box(out, 0, g + (1.1 - 0.28 * k) / 2 - 0.2, -R - 0.15 - 0.35 * k, 1.4, (1.1 - 0.28 * k) / 2 + 0.2, 0.18, STONE, ash);  // gardens.ts:184
  const double y0 = g + 1.2;  // gardens.ts:186
  const double top = y0 + 4;
  for (int i = 0; i < 16; i++) {  // gardens.ts:188
    const double a = ((double)i / 16) * kPi * 2;
    const double x = jsSin(a) * (R - 0.4), z = jsCos(a) * (R - 0.4);
    prism(out, x, z, y0, top, 0.09, 6, IRON, met);
    strut(out, {x, top - 0.8, z}, {jsSin(a) * (R + 0.4), top, jsCos(a) * (R + 0.4)}, 0.06, 0.06, IRON, met, false);  // gardens.ts:193
  }
  prism(out, 0, 0, y0 + 0.85, y0 + 0.95, R - 0.4, 16, IRON, met, R - 0.4, false);  // gardens.ts:195
  prism(out, 0, 0, top - 0.5, top, R - 0.3, 16, {0.85, 0.82, 0.74}, 0, R - 0.3, false);
  const int segs = 4;  // gardens.ts:198
  for (int k = 0; k < segs; k++) {
    const double t0 = (double)k / segs, t1 = (double)(k + 1) / segs;
    const double r0 = (R + 0.8) * std::pow(1 - t0, 1.6) + 0.9 * t0, r1 = (R + 0.8) * std::pow(1 - t1, 1.6) + 0.9 * t1;
    prism(out, 0, 0, top + 2.6 * t0, top + 2.6 * t1, r0, 16, ZINC, met, r1, false);
  }
  prism(out, 0, 0, top + 2.6, top + 3.4, 0.9, 8, IRON, met);  // gardens.ts:204
  prism(out, 0, 0, top + 3.4, top + 4.2, 1.1, 8, ZINC, met, 0.05);
  prism(out, 0, 0, top - 0.02, top, R - 0.4, 16, {0.88, 0.86, 0.8}, 0);
}

// gardens.ts:211
inline void tuileriesBassinRond(MeshBuilder& out, const Fit& fit) {
  const GFn G = [&](double x, double z) -> double { return groundOr(fit, x, z, 0.5); };
  const Ring ring = poly(48, 19.8, 0);
  double g0 = INFINITY;
  for (const P2& p : ring) g0 = std::min(g0, G(p.x, p.z));  // gardens.ts:214
  coping(out, ring, [&](double, double) { return g0; }, 0.6, 0.4);  // gardens.ts:215
  out.water.push_back(poolOf(ring, g0 + 0.12));  // :216
  prism(out, 0, 0, g0 - 0.4, g0 + 0.5, 1.4, 16, STONE, surfaceTag("ashlar"));  // gardens.ts:217
  jet(out, 0, g0 + 0.55, 0, 6, 0.35);  // gardens.ts:218
  for (int i = 0; i < 8; i++) {  // :219 the eight splayed jets
    const double a = ((double)i / 8) * kPi * 2;
    out.water.push_back(water::jetF({jsSin(a) * 1.2, g0 + 0.55, jsCos(a) * 1.2}, {jsSin(a) * 1.4, 4.2, jsCos(a) * 1.4}, 0.12, 0.4));
  }
  chairs(out, 0, 0, 21.8, 80, G, 3);  // gardens.ts:223
}

// gardens.ts:226
inline void tuileriesOctogone(MeshBuilder& out, const Fit& fit) {
  const GFn G = [&](double x, double z) -> double { return groundOr(fit, x, z, 0.5); };
  const double R = 34.1;  // gardens.ts:229
  const Ring ring = poly(8, R, kPi / 8);
  double g0 = INFINITY;
  for (const P2& p : ring) g0 = std::min(g0, G(p.x, p.z));  // gardens.ts:231
  octCoping(out, ring, g0);  // gardens.ts:234
  out.water.push_back(poolOf(ring, g0 + 0.16));  // :235
  prism(out, 0, 0, g0 - 0.4, g0 + 0.24, 1.5, 20, STONE_DK, surfaceTag("ashlar"));  // gardens.ts:238
  prism(out, 0, 0, g0 + 0.24, g0 + 0.27, 1.6, 20, STONE, surfaceTag("ashlar"));
  prism(out, 0, 0, g0 + 0.27, g0 + 0.42, 0.22, 10, {0.32, 0.27, 0.18}, surfaceTag("metal"), 0.12);
  chairGroups(out, ring, 1.15, G, 11);  // gardens.ts:241
}

// gardens.ts:347
inline void tuileriesKiosk(MeshBuilder& out, const Fit& fit) {
  const double met = surfaceTag("metal");
  const double hx = std::min(std::max(fit.hx, 3.2), 7.5);
  const double hz = std::min(std::max(fit.hz, 3.2), 7.5);
  const double g = groundOr(fit, 0, 0, 0.5);
  const Rgb WOOD = {0.27, 0.36, 0.3};
  const Rgb GL = {0.2, 0.24, 0.24};
  const Rgb ZINC = {0.5, 0.53, 0.55};
  const double H = 3.6;
  box(out, 0, g + 0.1, 0, hx + 0.2, 0.3, hz + 0.2, {0.6, 0.58, 0.55}, surfaceTag("concrete"));  // gardens.ts:357
  box(out, 0, g + 0.4 + H / 2, 0, hx, H / 2, hz, GL, surfaceTag("glass"));
  box(out, 0, g + 0.9, 0, hx + 0.03, 0.5, hz + 0.03, WOOD, surfaceTag("planks"));
  box(out, 0, g + 0.4 + H - 0.3, 0, hx + 0.04, 0.3, hz + 0.04, WOOD, surfaceTag("planks"));
  for (const std::array<int, 2>& sxz : {std::array<int, 2>{1, 0}, {0, 1}}) {  // gardens.ts:361
    const int sx = sxz[0], sz = sxz[1];
    const double L = sx ? hx : hz;
    const double n = std::max(2.0, jsRound((2 * L) / 1.6));
    for (int i = 0; i <= n; i++) {
      const double t = -L + (2 * L * i) / n;
      for (int s : {-1, 1}) {
        const double x = sx ? t : s * (hx + 0.05);
        const double z = sz ? t : s * (hz + 0.05);
        box(out, x, g + 0.4 + H / 2, z, 0.08, H / 2, 0.08, WOOD, surfaceTag("planks"));
      }
    }
  }
  const double eaves = g + 0.4 + H;  // gardens.ts:374
  roof(out, -hx - 0.9, hx + 0.9, -hz - 0.9, hz + 0.9, eaves, 1.8, std::min(hx, hz) * 0.7, std::min(hx, hz) * 0.7, ZINC);
  box(out, 0, eaves + 2.1, 0, 0.6, 0.35, 0.6, WOOD, met);
  prism(out, 0, 0, eaves + 2.45, eaves + 3.0, 0.8, 4, ZINC, met, 0.05);
  const Rgb PARA = {0.72, 0.3, 0.2};  // gardens.ts:379
  int k = 0;
  for (const std::array<int, 2>& sxz : {std::array<int, 2>{0, -1}, {1, 0}, {-1, 0}, {0, 1}}) {  // gardens.ts:381
    const int sx = sxz[0], sz = sxz[1];
    if (k++ == 3 && hx < 5) continue;
    for (int t : {-1, 0, 1}) {
      const double along = sx == 0 ? hx : hz;
      const double x = sx != 0 ? sx * (hx + 4) : t * (along * 0.75 + 1);
      const double z = sz != 0 ? sz * (hz + 4) : t * (along * 0.75 + 1);
      const double y = groundOr(fit, x, z, g);
      prism(out, x, z, y, y + 2.4, 0.05, 6, {0.85, 0.85, 0.85}, met);  // gardens.ts:388
      prism(out, x, z, y + 2.2, y + 2.75, 1.7, 8, PARA, 0, 0.08);
      prism(out, x, z, y + 2.2, y + 2.21, 1.7, 8, {PARA[0] * 0.6, PARA[1] * 0.6, PARA[2] * 0.6}, 0, 1.7, false);  // gardens.ts:390 shadeOf
      prism(out, x, z, y + 0.72, y + 0.76, 0.45, 10, {0.85, 0.85, 0.82}, met);
      prism(out, x, z, y, y + 0.72, 0.05, 6, {0.3, 0.3, 0.3}, met);
      for (int c = 0; c < 4; c++) {  // gardens.ts:393
        const double a = ((double)c / 4) * kPi * 2 + 0.4;
        const double cx = x + jsSin(a) * 0.85, cz = z + jsCos(a) * 0.85;
        box(out, cx, y + 0.45, cz, 0.2, 0.03, 0.2, CHAIR, met);
        box(out, cx + jsSin(a) * 0.19, y + 0.72, cz + jsCos(a) * 0.19, 0.04 + std::abs(jsCos(a)) * 0.17, 0.27, 0.04 + std::abs(jsSin(a)) * 0.17, CHAIR, met);
        box(out, cx, y + 0.22, cz, 0.03, 0.22, 0.03, {0.2, 0.3, 0.24}, met);
      }
    }
  }
}

// gardens.ts:410
inline void naumachie(MeshBuilder& out, const Fit& fit) {
  const double ash = surfaceTag("ashlar");
  const GFn G = [&](double x, double z) -> double { return groundOr(fit, x, z, 0.5); };
  const double A = 25, B = 17;
  const double inlet = (206 * kPi) / 180;  // gardens.ts:415
  const int N = 56;
  Ring ring;
  for (int i = 0; i < N; i++) {  // gardens.ts:418
    const double t = ((double)i / N) * kPi * 2;
    ring.push_back({jsCos(t) * A, jsSin(t) * B});
  }
  double g0 = INFINITY;
  for (const P2& p : ring) g0 = std::min(g0, G(p.x, p.z));  // gardens.ts:422
  for (int i = 0; i < N; i++) {  // gardens.ts:423
    const double t = ((i + 0.5) / N) * kPi * 2;
    double d = std::abs(t - inlet);
    d = std::min(d, kPi * 2 - d);
    if (d < 0.22) continue;
    const P2 a = ring[i], b = ring[(i + 1) % N];
    auto o = [&](const P2& p) -> P2 { return {p.x * (1 + 0.6 / A), p.z * (1 + 0.6 / B)}; };
    const P2 ao = o(a), bo = o(b);
    quadN(out, {{{a.x, g0 + 0.35, a.z}, {b.x, g0 + 0.35, b.z}, {bo.x, g0 + 0.35, bo.z}, {ao.x, g0 + 0.35, ao.z}}}, {0, 1, 0}, STONE_DK, ash);  // gardens.ts:431
    quadN(out, {{{ao.x, g0 + 0.35, ao.z}, {bo.x, g0 + 0.35, bo.z}, {bo.x, g0 - 0.5, bo.z}, {ao.x, g0 - 0.5, ao.z}}}, {ao.x + bo.x, 0, ao.z + bo.z}, STONE_DK, ash);
    quadN(out, {{{a.x, g0 + 0.35, a.z}, {b.x, g0 + 0.35, b.z}, {b.x, g0 - 0.8, b.z}, {a.x, g0 - 0.8, a.z}}}, {-(a.x + b.x), 0, -(a.z + b.z)}, STONE_DK, ash);
  }
  const double mid = inlet - kPi;  // gardens.ts:436
  const double span = (105 * kPi) / 180;
  const int n = 24;
  const Rgb COL = {0.78, 0.76, 0.7};
  struct ColAt { double x, z, y; };
  std::vector<ColAt> colAt;
  for (int i = 0; i < n; i++) {  // gardens.ts:441
    const double t = mid - span + (2 * span * i) / (n - 1);
    const double x = jsCos(t) * (A + 2.4), z = jsSin(t) * (B + 2.4);
    const double y = G(x, z);
    colAt.push_back({x, z, y});
    const bool broken = i == 5 || i == 17;
    box(out, x, y + 0.35, z, 0.75, 0.55, 0.75, STONE_DK, ash);  // gardens.ts:448
    ColumnOpts co;
    co.order = broken ? ColumnOrder::tuscan : ColumnOrder::corinthian;
    co.flutes = true;
    co.tag = ash;
    classicalColumn(out, x, z, y + 0.9, y + (broken ? 4.2 : 9.6), 0.5, COL, co);  // gardens.ts:449
  }
  for (const std::array<int, 2>& i01 : {std::array<int, 2>{1, 4}, {9, 13}, {19, 22}}) {  // gardens.ts:452
    for (int i = i01[0]; i < i01[1]; i++) {
      const ColAt p = colAt[i], q = colAt[i + 1];
      const double y = std::max(p.y, q.y) + 9.6;
      strut(out, {p.x, y + 0.45, p.z}, {q.x, y + 0.45, q.z}, 1.3, 0.9, COL, ash);
      strut(out, {p.x, y + 1.05, p.z}, {q.x, y + 1.05, q.z}, 1.55, 0.3, STONE_DK, ash);
    }
  }
  for (size_t i = 0; i + 1 < colAt.size(); i++) {  // gardens.ts:461
    const ColAt p = colAt[i], q = colAt[i + 1];
    const double s = 1 + 2.2 / A;
    quadN(out, {{{p.x, p.y + 0.06, p.z}, {q.x, q.y + 0.06, q.z}, {q.x * s, q.y + 0.06, q.z * (1 + 2.2 / B)}, {p.x * s, p.y + 0.06, p.z * (1 + 2.2 / B)}}}, {0, 1, 0}, {0.74, 0.69, 0.6}, surfaceTag("concrete"));
  }
}

}  // namespace venues_gardens
}  // namespace geo
