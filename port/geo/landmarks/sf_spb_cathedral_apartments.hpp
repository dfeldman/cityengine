// landmarks/sf/showpieces/cathedral-apartments.ts — cathedralApartments (lmSPb). Line by line; `// cathedral-apartments.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "sf_lmt9_common.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace spb {
namespace cathedral_apartments_ts {

// cathedral-apartments.ts:35
constexpr double FIXED_ = 0;
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tfoliage() { return surfaceTag("foliage"); }
// cathedral-apartments.ts:39
inline const Rgb CREAM{0.89, 0.85, 0.75};
inline const Rgb TRIM{0.94, 0.92, 0.85};
inline const Rgb RELIEF{0.72, 0.69, 0.62};
inline const Rgb SHADE{0.5, 0.48, 0.44};
inline const Rgb PLINTH{0.74, 0.71, 0.65};
inline const Rgb GLASS{0.15, 0.17, 0.21};
inline const Rgb SPANDREL{0.3, 0.29, 0.28};
inline const Rgb SASH{0.9, 0.9, 0.87};
inline const Rgb VOID_{0.12, 0.11, 0.1};
inline const Rgb ROOF{0.5, 0.5, 0.49};
inline const Rgb STEP{0.62, 0.42, 0.34};
inline const Rgb AWNING{0.1, 0.36, 0.22};
inline const Rgb BRASS{0.78, 0.62, 0.3};
inline const Rgb HEDGE{0.2, 0.32, 0.17};

// cathedral-apartments.ts:55
constexpr double GROUND = 5.0;
constexpr double FLOOR = 3.2;
constexpr int N_WING = 13;
constexpr int N_PAV = 16;
constexpr int N_TOWER = 19;
inline double base(double k) { return k <= 1 ? 0 : GROUND + (k - 2) * FLOOR; }
inline const double H1 = base(N_WING + 1);
inline const double H2 = base(N_PAV + 1);
inline const double HT = base(N_TOWER + 1);
inline const double TOP = HT + 1.5 + 3.4 + 1.6;

// cathedral-apartments.ts:70
struct Plan { P2 K, c, j; double Lc, Lj, s; };
inline Plan PL{{0, 0}, {1, 0}, {0, 1}, 30, 36, 1};

inline V3 W(double a, double b, double y) { return {PL.K.x + PL.c.x * a + PL.j.x * b, y * PL.s, PL.K.z + PL.c.z * a + PL.j.z * b}; }
inline P2 W2(double a, double b) { return {PL.K.x + PL.c.x * a + PL.j.x * b, PL.K.z + PL.c.z * a + PL.j.z * b}; }

// cathedral-apartments.ts:81
struct Face { char axis; double fixed; double out; };
inline V3 FP(const Face& f, double u, double o, double y) { return f.axis == 'a' ? W(u, f.fixed + f.out * o, y) : W(f.fixed + f.out * o, u, y); }
inline V3 nrm(const Face& f) { const P2 v = f.axis == 'a' ? PL.j : PL.c; return {v.x * f.out, 0, v.z * f.out}; }
inline V3 tan_(const Face& f) { const P2 v = f.axis == 'a' ? PL.c : PL.j; return {v.x, 0, v.z}; }
inline V3 neg(const V3& v) { return {-v[0], -v[1], -v[2]}; }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// cathedral-apartments.ts:96
inline void panel(MeshBuilder& out, const Face& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({FP(f, u0, o, y0), FP(f, u1, o, y0), FP(f, u1, o, y1), FP(f, u0, o, y1)}, nrm(f), UV, c, tag);
}
// cathedral-apartments.ts:100
inline void gable(MeshBuilder& out, const Face& f, double u0, double u1, double o, double y0, double y1, const Rgb& c) {
  const double m = (u0 + u1) / 2;
  out.quad({FP(f, u0, o, y0), FP(f, u1, o, y0), FP(f, m, o, y1), FP(f, m, o, y1)}, nrm(f), UV, c, FIXED_);
}
// cathedral-apartments.ts:105
inline void slab(MeshBuilder& out, const Face& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool back = false) {
  auto Q = [&](double u, double o, double y) { return FP(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, nrm(f), UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, neg(tan_(f)), UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, tan_(f), UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, neg(nrm(f)), UV, c, tag);
}
// cathedral-apartments.ts:114
inline void arch(MeshBuilder& out, const Face& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 6) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) panel(out, f, u - r, u + r, o, y0, spring, c);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({FP(f, u, o, spring), FP(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r),
              FP(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), FP(f, u, o, spring)}, nrm(f), UV, c, FIXED_);
  }
}
// cathedral-apartments.ts:126
inline void urn(MeshBuilder& out, const P2& p, double y, double size = 1) {
  const double s = PL.s;
  const double k = size;
  prism(out, p.x, p.z, y * s, (y + 0.25 * k) * s, 0.22 * k, 6, TRIM, Tterra(), 0.16 * k, false);
  prism(out, p.x, p.z, (y + 0.25 * k) * s, (y + 0.75 * k) * s, 0.24 * k, 6, TRIM, Tterra(), 0.4 * k, false);
  prism(out, p.x, p.z, (y + 0.75 * k) * s, (y + 1.25 * k) * s, 0.4 * k, 6, TRIM, Tterra(), 0.12 * k);
  prism(out, p.x, p.z, (y + 1.25 * k) * s, (y + 1.6 * k) * s, 0.1 * k, 6, TRIM, Tterra(), 0.0);
}

// cathedral-apartments.ts:138
inline std::function<double(double, double)> groundRel = [](double, double) { return 0.0; };

// cathedral-apartments.ts:141
inline void windowAt(MeshBuilder& out, const Face& f, double u, double w, double y0, double y1, bool rich) {
  panel(out, f, u - w / 2, u + w / 2, 0.04, y0, y1, GLASS);
  if (rich) {
    const double m = (y0 + y1) / 2 + 0.1;
    panel(out, f, u - w / 2, u + w / 2, 0.06, m - 0.05, m + 0.05, SASH);
    panel(out, f, u - w / 2 - 0.12, u + w / 2 + 0.12, 0.1, y0 - 0.16, y0, TRIM, Tterra());
  }
}
// cathedral-apartments.ts:151
inline void cartouche(MeshBuilder& out, const Face& f, double u, double w, double y0, double y1, double o = 0.06) {
  panel(out, f, u - w / 2, u + w / 2, o, y0, y1, TRIM, Tterra());
  panel(out, f, u - w / 2 + 0.12, u + w / 2 - 0.12, o + 0.01, y0 + 0.12, y1 - 0.12, RELIEF);
  panel(out, f, u - w * 0.18, u + w * 0.18, o + 0.02, (y0 + y1) / 2 - w * 0.2, (y0 + y1) / 2 + w * 0.22, TRIM);
}
// cathedral-apartments.ts:158
struct Grid { double pitch, n; };
inline Grid columns(double L) {
  const double n = std::max(2.0, 2 * jsRound(L / 6.2));
  return {L / n, n};
}

// cathedral-apartments.ts:167
inline void wall(MeshBuilder& out, const Face& f, double L, double u0, double u1, double y0, double y1, int k0, int k1, bool street,
                 const std::vector<double>& strips = {}, int stripFrom = 99) {
  panel(out, f, u0, u1, 0, y0, y1, CREAM, Tterra());
  const Grid g = (columns)(L);
  for (int i = 0; i < g.n; i++) {
    const double u = (i + 0.5) * g.pitch;
    if (u < u0 + 0.6 || u > u1 - 0.6) continue;
    const bool strip = std::find(strips.begin(), strips.end(), (double)i) != strips.end();
    for (int k = k0; k <= k1; k++) {
      if (k == 1) continue;
      const double yb = base(k);
      if (strip && k >= stripFrom) continue;
      windowAt(out, f, u, 1.35, yb + 0.8, yb + 2.8, street);
    }
  }
  for (int i = 0; i <= g.n; i += 2) {
    const double u = i * g.pitch;
    if (u < u0 - 0.01 || u > u1 + 0.01) continue;
    const bool end = i == 0 || i == g.n;
    const double w = end ? 0.9 : 0.55;
    const double lo = std::max(u0, u - w / 2);
    const double hi = std::min(u1, u + w / 2);
    slab(out, f, lo, hi, 0, end ? 0.3 : 0.22, std::max(y0, street ? GROUND + 0.4 : y0), y1, CREAM, Tterra());
  }
}

// cathedral-apartments.ts:195
inline void strip(MeshBuilder& out, const Face& f, double u, int k0, int k1) {
  const double w = 1.5;
  const double y0 = base(k0) + 0.6;
  const double y1 = base(k1 + 1) - 0.4;
  panel(out, f, u - w / 2, u + w / 2, 0.02, y0, y1 - w / 2, SPANDREL);
  arch(out, f, u, 0.02, y1 - w, w, w, SPANDREL, 5);
  for (int k = k0; k <= k1; k++) {
    const double yb = base(k);
    panel(out, f, u - 0.6, u + 0.6, 0.04, yb + 0.85, yb + 2.7, GLASS);
    panel(out, f, u - 0.6, u + 0.6, 0.05, yb + 1.75, yb + 1.85, SASH);
  }
  for (double s : {-1.0, 1.0}) slab(out, f, u + s * (w / 2 + 0.08) - 0.1, u + s * (w / 2 + 0.08) + 0.1, 0, 0.16, y0, y1, TRIM, Tterra());
  arch(out, f, u, 0.03, y1 - w - 0.15, w + 0.36, w + 0.3, TRIM, 5);
  arch(out, f, u, 0.04, y1 - w - 0.05, w, w, SPANDREL, 5);
  cartouche(out, f, u, 1.3, y1 + 0.05, y1 + 1.3, 0.05);
}

// cathedral-apartments.ts:217
inline void parapet(MeshBuilder& out, const Face& f, double L, double u0, double u1, double y, std::array<bool, 2> ends, bool big = false) {
  const double ph = big ? 1.5 : 1.2;
  slab(out, f, u0 - 0.3, u1 + 0.3, -0.2, 0.45, y - 0.55, y, TRIM, Tterra(), true);
  panel(out, f, u0 - 0.3, u1 + 0.3, 0.451, y - 0.35, y - 0.25, SHADE);
  slab(out, f, u0, u1, -0.3, 0.05, y, y + ph, CREAM, Tterra(), true);
  slab(out, f, u0 - 0.05, u1 + 0.05, -0.35, 0.12, y + ph, y + ph + 0.18, TRIM, Tterra());
  const Grid g = (columns)(L);
  for (int i = 0; i <= g.n; i += 2) {
    const double u = i * g.pitch;
    if (u < u0 - 0.01 || u > u1 + 0.01) continue;
    const bool corner = (i == 0 && ends[0]) || (i == g.n && ends[1]) || std::abs(u - u0) < 0.05 || std::abs(u - u1) < 0.05;
    const double w = corner ? (big ? 1.3 : 1.0) : 0.7;
    const double top = y + ph + (corner ? (big ? 3.2 : 1.9) : 1.2);
    const double lo = u - w / 2;
    const double hi = u + w / 2;
    slab(out, f, lo, hi, -0.4, 0.32, y, top, CREAM, Tterra(), true);
    slab(out, f, lo - 0.1, hi + 0.1, -0.5, 0.42, top, top + 0.25, TRIM, Tterra());
    cartouche(out, f, u, w - 0.1, top - (corner ? 2.2 : 1.1), top - 0.2, 0.33);
    const P2 p = f.axis == 'a' ? W2(u, f.fixed - f.out * 0.05) : W2(f.fixed - f.out * 0.05, u);
    if (corner) (urn)(out, p, top + 0.25, big ? 1.0 : 0.75);
    else prism(out, p.x, p.z, (top + 0.25) * PL.s, (top + 0.85) * PL.s, 0.22, 4, TRIM, Tterra(), 0);
  }
  const double span = u1 - u0;
  if (span > 5) {
    const double m = (u0 + u1) / 2;
    const double gw = std::min(big ? 6.5 : 5, span * 0.45);
    const double top = y + ph + (big ? 2.2 : 1.6);
    slab(out, f, m - gw / 2, m + gw / 2, -0.3, 0.08, y + ph, y + ph + 0.6, CREAM, Tterra(), true);
    slab(out, f, m - gw / 3, m + gw / 3, -0.3, 0.08, y + ph + 0.6, top - 0.5, CREAM, Tterra(), true);
    slab(out, f, m - gw / 5, m + gw / 5, -0.3, 0.08, top - 0.5, top, CREAM, Tterra(), true);
    slab(out, f, m - gw / 5 - 0.08, m + gw / 5 + 0.08, -0.35, 0.14, top, top + 0.16, TRIM, Tterra());
    for (double s : {-1.0, 1.0}) {
      const P2 p = f.axis == 'a' ? W2(m + s * gw / 3, f.fixed + f.out * 0.0) : W2(f.fixed + f.out * 0.0, m + s * gw / 3);
      prism(out, p.x, p.z, (y + ph + 0.6) * PL.s, (y + ph + 1.0) * PL.s, 0.28, 6, TRIM, Tterra(), 0.2);
    }
    cartouche(out, f, m, gw * 0.42, y + ph + 0.15, top - 0.15, 0.1);
    const P2 p = f.axis == 'a' ? W2(m, f.fixed - f.out * 0.1) : W2(f.fixed - f.out * 0.1, m);
    (urn)(out, p, top + 0.16, big ? 1.0 : 0.8);
  }
}

// cathedral-apartments.ts:266
inline void groundStorey(MeshBuilder& out, const Face& f, double L, double u0, double u1, double floorY, const std::array<double, 2>* skip) {
  auto at = [&](double u) { return f.axis == 'a' ? groundRel(u, f.fixed) : groundRel(f.fixed, u); };
  slab(out, f, u0, u1, -0.2, 0.18, floorY, 0.7, PLINTH, Tgranite());
  slab(out, f, u0 - 0.1, u1 + 0.1, -0.2, 0.32, GROUND - 0.25, GROUND + 0.2, TRIM, Tterra());
  slab(out, f, u0 - 0.1, u1 + 0.1, -0.2, 0.26, base(3) - 0.3, base(3) - 0.05, TRIM, Tterra());
  const Grid g = (columns)(L);
  for (int i = 0; i < g.n; i++) {
    const double u = (i + 0.5) * g.pitch;
    if (u < u0 + 0.6 || u > u1 - 0.6) continue;
    const bool off = skip && u > (*skip)[0] && u < (*skip)[1];
    const double gu = at(u);
    if (!off) {
      const double sill = std::max(1.0, gu + 1.0);
      panel(out, f, u - 0.95, u + 0.95, 0.05, sill - 0.2, GROUND - 0.6, TRIM, Tterra());
      panel(out, f, u - 0.75, u + 0.75, 0.07, sill, GROUND - 0.85, GLASS);
      panel(out, f, u - 0.75, u + 0.75, 0.09, GROUND - 1.9, GROUND - 1.8, SASH);
      if (gu < -1.4) panel(out, f, u - 0.6, u + 0.6, 0.2, gu + 0.3, std::min(0.4, gu + 1.1), GLASS);
    }
    if (i % 2 == 0 && i + 1 < g.n) {
      const double m = (i + 1) * g.pitch;
      if (m - g.pitch / 2 >= u0 && m + g.pitch / 2 <= u1) {
        const double y = base(2) + 2.85;
        slab(out, f, m - g.pitch + 0.1, m + g.pitch - 0.1, 0, 0.14, y, y + 0.16, TRIM, Tterra());
        gable(out, f, m - g.pitch + 0.2, m + g.pitch - 0.2, 0.1, y + 0.16, y + 1.0, TRIM);
        gable(out, f, m - g.pitch + 0.7, m + g.pitch - 0.7, 0.11, y + 0.3, y + 0.75, RELIEF);
      }
    }
  }
}

// cathedral-apartments.ts:299
inline void portal(MeshBuilder& out, const Face& f, double u) {
  const double gy = groundRel(u, f.fixed - f.out * 1.5);
  const double th = gy + 0.5;
  const double ow = 3.2;
  const double oh = 5.0;
  slab(out, f, u - 3.4, u + 3.4, 0, 0.6, gy - 0.3, th + 8.4, CREAM, Tterra());
  panel(out, f, u - 3.4, u + 3.4, 0.601, gy - 0.3, th + 0.15, PLINTH, Tgranite());
  arch(out, f, u, 0.62, th, ow + 1.0, oh + 0.5, TRIM, 8);
  arch(out, f, u, 0.64, th, ow + 0.5, oh + 0.25, RELIEF, 8);
  arch(out, f, u, 0.66, th, ow, oh, VOID_, 8);
  for (double s : {-1.0, 1.0}) {
    const double c = u + s * 2.75;
    slab(out, f, c - 0.55, c + 0.55, 0.6, 1.1, gy - 0.3, th + 8.0, TRIM, Tterra());
    for (int k = 0; k < 4; k++) cartouche(out, f, c, 0.9, th + 1.0 + k * 1.75, th + 2.45 + k * 1.75, 1.11);
    slab(out, f, c - 0.7, c + 0.7, 0.5, 1.25, th + 8.0, th + 8.4, TRIM, Tterra());
    const P2 p = f.axis == 'a' ? W2(c, f.fixed + f.out * 0.85) : W2(f.fixed + f.out * 0.85, c);
    (urn)(out, p, th + 8.4, 0.9);
  }
  cartouche(out, f, u, 3.0, th + oh + 0.6, th + 8.0, 0.62);
  slab(out, f, u - 1.6, u + 1.6, 0.2, 0.75, th + 8.4, th + 9.3, CREAM, Tterra());
  slab(out, f, u - 0.8, u + 0.8, 0.2, 0.75, th + 9.3, th + 10.2, CREAM, Tterra());
  cartouche(out, f, u, 1.3, th + 8.5, th + 10.0, 0.76);
  for (int k = 0; k < 3; k++) slab(out, f, u - ow / 2, u + ow / 2, 0.6 - 0.35 * (3 - k), 0.65, gy + k * 0.17 - 0.3, gy + (k + 1) * 0.17, STEP, Tgranite());
  // cathedral-apartments.ts:327
  const double r = 1.3;
  const double ys = th + 2.3;
  const double o0 = 0.7;
  const double o1 = 6.2;
  const int seg = 8;
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    const double am = (a0 + a1) / 2;
    const V3 t = tan_(f);
    const V3 n{t[0] * jsCos(am), jsSin(am), t[2] * jsCos(am)};
    out.quad({FP(f, u + jsCos(a0) * r, o0, ys + jsSin(a0) * r), FP(f, u + jsCos(a1) * r, o0, ys + jsSin(a1) * r),
              FP(f, u + jsCos(a1) * r, o1, ys + jsSin(a1) * r), FP(f, u + jsCos(a0) * r, o1, ys + jsSin(a0) * r)}, n, UV, AWNING, FIXED_);
  }
  arch(out, f, u, o1 + 0.01, ys - 0.35, 2 * r, r + 0.35, AWNING, seg);
  arch(out, f, u, o1 + 0.02, ys - 0.15, 2 * r - 0.4, r, VOID_, seg);
  for (double s : {-1.0, 1.0}) {
    const P2 p = f.axis == 'a' ? W2(u + s * r, f.fixed - f.out * (o1 - 0.1)) : W2(f.fixed - f.out * (o1 - 0.1), u + s * r);
    const double gp = f.axis == 'a' ? groundRel(u + s * r, f.fixed - f.out * (o1 - 0.1)) : groundRel(f.fixed - f.out * (o1 - 0.1), u + s * r);
    prism(out, p.x, p.z, gp * PL.s, ys * PL.s, 0.05, 6, BRASS, Tmetal());
  }
}

// cathedral-apartments.ts:351
inline void planter(MeshBuilder& out, const Face& f, double u0, double u1) {
  if (u1 - u0 < 2) return;
  auto at = [&](double u) { return groundRel(u, f.fixed - f.out * 1.4); };
  const double lo = std::min(at(u0), at(u1));
  const double top = std::max(at(u0), at(u1)) + 1.0;
  slab(out, f, u0, u1, 0.2, 1.4, lo - 0.3, top, PLINTH, Tgranite());
  slab(out, f, u0 - 0.05, u1 + 0.05, 0.15, 1.45, top, top + 0.15, TRIM, Tterra());
  slab(out, f, u0 + 0.2, u1 - 0.2, 0.4, 1.1, top + 0.15, top + 0.9, HEDGE, Tfoliage());
  for (double u = u0 + 1.2; u < u1 - 0.8; u += 2.4) {
    const double y = top - 0.5;
    auto p = [&](double du, double dy) { return FP(f, u + du, 1.41, y + dy); };
    out.quad({p(0, -0.3), p(0.3, 0), p(0, 0.3), p(-0.3, 0)}, nrm(f), UV, SHADE, FIXED_);
  }
}

// cathedral-apartments.ts:369
inline Plan planFor(const Fit& fit) {
  const std::vector<P2> raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P2> ring = lmt9::simplifyRing(raw, 0.8);
  double ex = 1;
  double ez = 0;
  double best = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L > best) { best = L; ex = (b.x - a.x) / L; ez = (b.z - a.z) / L; }
  }
  const double fx = -ez;
  const double fz = ex;
  double p0 = INFINITY, p1 = -INFINITY, q0 = INFINITY, q1 = -INFINITY;
  for (const P2& p : ring) {
    const double pu = p.x * ex + p.z * ez;
    const double pv = p.x * fx + p.z * fz;
    p0 = jsMin(p0, pu); p1 = jsMax(p1, pu); q0 = jsMin(q0, pv); q1 = jsMax(q1, pv);
  }
  auto corner = [&](double pu, double pv) -> P2 { return {ex * pu + fx * pv, ez * pu + fz * pv}; };
  const P2 C[4] = {corner(p0, q0), corner(p1, q0), corner(p1, q1), corner(p0, q1)};
  int ki = 0;
  double top = -INFINITY;
  for (int i = 0; i < 4; i++) {
    const double v = fit.groundAt ? fit.groundAt(C[i].x, C[i].z) : C[i].x + C[i].z;
    if (v > top) { top = v; ki = i; }
  }
  const P2 K = C[ki];
  const P2 A = C[(ki + 1) % 4];
  const P2 B = C[(ki + 3) % 4];
  const double la = jsHypot({A.x - K.x, A.z - K.z});
  const double lb = jsHypot({B.x - K.x, B.z - K.z});
  const P2 Cn = la <= lb ? A : B;
  const double Lc = la <= lb ? la : lb;
  const P2 Jn = la <= lb ? B : A;
  const double Lj = la <= lb ? lb : la;
  return {K, {(Cn.x - K.x) / Lc, (Cn.z - K.z) / Lc}, {(Jn.x - K.x) / Lj, (Jn.z - K.z) / Lj}, Lc, Lj, std::max(0.9, std::min(1.12, fit.height / TOP))};
}

// cathedral-apartments.ts:417
inline std::vector<P2> rect(double a0, double a1, double b0, double b1) {
  std::vector<P2> r{W2(a0, b0), W2(a1, b0), W2(a1, b1), W2(a0, b1)};
  double area = 0;
  for (int i = 0; i < 4; i++) { const P2 p = r[i]; const P2 q = r[(i + 1) % 4]; area += p.x * q.z - q.x * p.z; }
  if (!(area >= 0)) std::reverse(r.begin(), r.end());
  return r;
}

// cathedral-apartments.ts:424
inline void cathedralApartments(MeshBuilder& out, const Fit& fit) {
  PL = planFor(fit);
  const double Lc = PL.Lc, Lj = PL.Lj, s = PL.s;
  const Grid gc = (columns)(Lc);
  const Grid gj = (columns)(Lj);
  const double dJ = 2 * gc.pitch;
  const double aT = Lc - 2 * gc.pitch;
  const double bT = Lj - 2 * gj.pitch;
  const double gK = fit.groundAt ? std::max(0.0, std::min(14.0, fit.groundAt(PL.K.x, PL.K.z))) : 0;
  groundRel = [&fit, gK, s](double a, double b) -> double {
    if (!fit.groundAt) return 0;
    const P2 p = W2(a, b);
    return std::max(-gK, std::min(1.0, fit.groundAt(p.x, p.z) - gK)) / s;
  };
  const double lo = -gK / s - 0.3;
  const size_t v0 = out.positions.size();

  const Face CAL{'a', 0, -1};
  const Face JON{'b', 0, -1};
  const Face REAR{'a', Lj, 1};
  const Face WEST{'b', Lc, 1};
  const double portalU = std::min(Lc - 4.2, (jsRound(0.7 * gc.n) + 0.5) * gc.pitch);

  // cathedral-apartments.ts:450
  const std::vector<double> midC{std::floor((gc.n - 1) / 2), std::ceil((gc.n - 1) / 2)};
  wall(out, CAL, Lc, 0, dJ, lo, H2, 2, N_PAV, true);
  wall(out, CAL, Lc, dJ, aT, lo, HT, 2, N_TOWER, true, midC, N_TOWER - 4);
  wall(out, CAL, Lc, aT, Lc, lo, H1, 2, N_WING, true);
  for (double i : midC) strip(out, CAL, (i + 0.5) * gc.pitch, N_TOWER - 4, N_TOWER);
  const std::array<double, 2> skipC{portalU - 3.6, portalU + 3.6};
  groundStorey(out, CAL, Lc, 0, Lc, lo, &skipC);
  portal(out, CAL, portalU);
  planter(out, CAL, 1.2, portalU - 4.4);
  planter(out, CAL, portalU + 4.4, Lc - 0.4);
  wall(out, JON, Lj, 0, bT, lo, H2, 2, N_PAV, true);
  wall(out, JON, Lj, bT, Lj, lo, H1, 2, N_WING, true);
  groundStorey(out, JON, Lj, 0, Lj, lo, nullptr);
  wall(out, REAR, Lc, 0, Lc, lo, H1, 2, N_WING, false);
  wall(out, WEST, Lj, 0, Lj, lo, H1, 2, N_WING, false);
  // cathedral-apartments.ts:467
  const std::vector<double> midJ{std::floor((gj.n - 1) / 2) - 1, std::floor((gj.n - 1) / 2)};
  wall(out, Face{'b', dJ, -1}, Lj, 0, bT, H2, HT, N_PAV + 1, N_TOWER, true, midJ, N_TOWER - 4);
  for (double i : midJ) strip(out, Face{'b', dJ, -1}, (i + 0.5) * gj.pitch, N_TOWER - 4, N_TOWER);
  wall(out, Face{'b', aT, 1}, Lj, 0, bT, H1, HT, N_WING + 1, N_TOWER, false);
  wall(out, Face{'a', bT, 1}, Lc, dJ, aT, H1, HT, N_WING + 1, N_TOWER, false);
  wall(out, Face{'a', bT, 1}, Lc, 0, dJ, H1, H2, N_WING + 1, N_PAV, false);

  // cathedral-apartments.ts:475
  parapet(out, CAL, Lc, aT, Lc, H1, {false, true});
  parapet(out, JON, Lj, bT, Lj, H1, {false, true});
  parapet(out, REAR, Lc, 0, Lc, H1, {true, true});
  parapet(out, WEST, Lj, 0, Lj, H1, {true, true});
  parapet(out, CAL, Lc, 0, dJ, H2, {true, false});
  parapet(out, JON, Lj, 0, bT, H2, {true, false});
  parapet(out, Face{'a', bT, 1}, Lc, 0, dJ, H2, {true, false});
  parapet(out, CAL, Lc, dJ, aT, HT, {true, true}, true);
  parapet(out, Face{'b', dJ, -1}, Lj, 0, bT, HT, {true, true}, true);
  parapet(out, Face{'b', aT, 1}, Lj, 0, bT, HT, {true, true}, true);
  parapet(out, Face{'a', bT, 1}, Lc, dJ, aT, HT, {true, true}, true);
  capPolygon(out, (rect)(aT, Lc, 0, Lj), H1 * s, ROOF, Tmetal());
  capPolygon(out, (rect)(0, aT, bT, Lj), H1 * s, ROOF, Tmetal());
  capPolygon(out, (rect)(0, dJ, 0, bT), H2 * s, ROOF, Tmetal());
  capPolygon(out, (rect)(dJ, aT, 0, bT), HT * s, ROOF, Tmetal());
  const Face ph{'a', bT * 0.62, 1};
  slab(out, ph, dJ + 5, aT - 6, -6, 0, HT, HT + 3.0, CREAM, Tterra(), true);
  slab(out, ph, dJ + 4.9, aT - 5.9, -6.1, 0.1, HT + 3.0, HT + 3.25, TRIM, Tterra());
  capPolygon(out, (rect)(dJ + 5, aT - 6, bT * 0.62 - 6, bT * 0.62), (HT + 3.25) * s, ROOF, Tmetal());

  if (gK > 0) for (size_t k = v0 + 1; k < out.positions.size(); k += 3) out.positions[k] += gK;
  groundRel = [](double, double) { return 0.0; };
}

}  // namespace cathedral_apartments_ts
}  // namespace spb
}  // namespace geo
