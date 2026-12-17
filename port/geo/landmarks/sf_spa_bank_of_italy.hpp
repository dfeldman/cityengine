// landmarks/sf/showpieces/bank-of-italy.ts — bankOfItaly (lmSPa). Line by line; `// bank-of-italy.ts:N` tags.
#pragma once
#include <cmath>
#include <set>
#include <string>
#include "sf_spa_common.hpp"

namespace geo {
namespace spa {
namespace boi_ts {
using common_ts::Fr;
using common_ts::frameOf;
using common_ts::P;
using common_ts::pt;
using common_ts::UV;

constexpr double FIXED_ = 0;
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tterracotta() { return surfaceTag("terracotta"); }
inline double Tstucco() { return surfaceTag("stucco"); }
inline double Tmetal() { return surfaceTag("metal"); }

// bank-of-italy.ts:33
inline const Rgb GRANITE{0.74, 0.73, 0.69};
inline const Rgb TERRA{0.81, 0.79, 0.73};
inline const Rgb TRIM{0.77, 0.75, 0.69};
inline const Rgb VOUSSOIR{0.7, 0.69, 0.65};
inline const Rgb JOINT{0.55, 0.54, 0.51};
inline const Rgb SHADE{0.6, 0.59, 0.56};
inline const Rgb REVEAL{0.4, 0.4, 0.39};
inline const Rgb GLASS{0.19, 0.21, 0.24};
inline const Rgb SASH{0.62, 0.61, 0.58};
inline const Rgb PLAIN{0.72, 0.7, 0.65};
inline const Rgb ROOF{0.48, 0.48, 0.47};

// bank-of-italy.ts:46
struct HY { double plinth, base, belt, s3, balc, floor, shaft, course, arches, frieze, top; };
inline const HY H0{0.9, 9.0, 9.7, 13.1, 13.6, 3.0, 28.6, 29.0, 31.7, 33.7, 35.0};

// bank-of-italy.ts:75
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = true) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// bank-of-italy.ts:85
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
// bank-of-italy.ts:90
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 6, double tag = FIXED_) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) (panel)(out, f, u - r, u + r, o, y0, spring, c, tag);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({P(f, u, o, spring), P(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), P(f, u, o, spring)},
      V3{f.nx, 0, f.nz}, UV, c, tag);
  }
}
// bank-of-italy.ts:103
inline void roundel(MeshBuilder& out, const Fr& f, double u, double o, double y, double r, const Rgb& c, int seg = 4) {
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI * 2;
    const double a1 = ((i + 0.5) / seg) * M_PI * 2;
    const double a2 = ((double)(i + 1) / seg) * M_PI * 2;
    out.quad({P(f, u, o, y), P(f, u + jsCos(a0) * r, o, y + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, y + jsSin(a1) * r), P(f, u + jsCos(a2) * r, o, y + jsSin(a2) * r)},
      V3{f.nx, 0, f.nz}, UV, c, FIXED_);
  }
}
// bank-of-italy.ts:114
inline void voussoirJoint(MeshBuilder& out, const Fr& f, double u, double o, double cy, double r0, double r1, double a, const Rgb& c) {
  const double d0 = 0.05 / r0;
  const double d1 = 0.05 / r1;
  out.quad({P(f, u + jsCos(a + d0) * r0, o, cy + jsSin(a + d0) * r0), P(f, u + jsCos(a - d0) * r0, o, cy + jsSin(a - d0) * r0),
    P(f, u + jsCos(a - d1) * r1, o, cy + jsSin(a - d1) * r1), P(f, u + jsCos(a + d1) * r1, o, cy + jsSin(a + d1) * r1)},
    V3{f.nx, 0, f.nz}, UV, c, FIXED_);
}
// bank-of-italy.ts:123
inline void swag(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y, double sag, const Rgb& c) {
  const int n = 4;
  auto at = [&](int k) -> std::array<double, 2> {
    const double t = (double)k / n;
    return {u0 + (u1 - u0) * t, y - sag * 4 * t * (1 - t)};
  };
  for (int k = 0; k < n; k++) {
    const auto A = at(k);
    const auto B = at(k + 1);
    const double ua = A[0], ya = A[1], ub = B[0], yb = B[1];
    const double ta = 0.12 + 0.14 * jsSin(((double)k / n) * M_PI);
    const double tb = 0.12 + 0.14 * jsSin(((double)(k + 1) / n) * M_PI);
    out.quad({P(f, ua, o, ya - ta), P(f, ub, o, yb - tb), P(f, ub, o, yb + 0.08), P(f, ua, o, ya + 0.08)}, V3{f.nx, 0, f.nz}, UV, c, FIXED_);
  }
}
// bank-of-italy.ts:139
inline void balustrade(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double y1, double proj) {
  (slab)(out, f, u0 - 0.1, u1 + 0.1, 0, proj + 0.05, y0 - 0.15, y0, TRIM, Tterracotta());
  (slab)(out, f, u0, u1, 0, proj, y1 - 0.12, y1, TRIM, Tterracotta(), false);
  (panel)(out, f, u0, u1, proj * 0.45, y0, y1 - 0.12, SHADE);
  for (double u = u0 + 0.18; u < u1 - 0.08; u += 0.28) (panel)(out, f, u - 0.07, u + 0.07, proj * 0.75, y0, y1 - 0.12, TRIM);
}

// bank-of-italy.ts:149
inline void streetFront(MeshBuilder& out, const Fr& f, double n, const HY& Y) {
  const double L = f.L;
  const double q = 0.8;
  const double step = (L - 2 * q) / n;
  auto mid = [&](double k) { return q + (k + 0.5) * step; };
  auto edge = [&](double k) { return q + k * step; };

  (panel)(out, f, 0, L, 0, 0, Y.base, GRANITE, Tgranite());
  (panel)(out, f, 0, L, 0, Y.base, Y.top, TERRA, Tterracotta());
  (slab)(out, f, -0.1, L + 0.1, 0, 0.18, 0, Y.plinth, VOUSSOIR, Tgranite(), false);

  // bank-of-italy.ts:162
  for (double y = Y.plinth + 0.6; y < Y.base - 0.2; y += 0.62) (panel)(out, f, 0, L, 0.03, y - 0.06, y + 0.06, JOINT);
  const double nb = jsMax(2, n - 1);
  const double bstep = (L - 2 * q) / nb;
  const double aw = jsMin(3.1, bstep * 0.6);
  const double ay = Y.plinth + 0.35;
  const double ah = Y.base - 1.35 - ay;
  for (int k = 0; k < nb; k++) {
    const double u = q + (k + 0.5) * bstep;
    const double r = aw / 2;
    const double spring = ay + ah - r;
    (arch)(out, f, u, 0.05, ay - 0.1, aw + 1.4, ah + 0.8, VOUSSOIR, 6, Tgranite());
    for (int j = 1; j < 9; j++) if (j != 4 && j != 5) (voussoirJoint)(out, f, u, 0.06, spring, r + 0.02, r + 0.7, ((double)j / 9) * M_PI, JOINT);
    (arch)(out, f, u, 0.07, ay, aw, ah, REVEAL, 6);
    (arch)(out, f, u, 0.09, ay + 0.2, aw - 0.55, ah - 0.45, GLASS, 6);
    (panel)(out, f, u - r + 0.27, u + r - 0.27, 0.1, spring - 0.9, spring - 0.72, SASH);
    for (double d : {-0.33, 0.33}) (panel)(out, f, u + d * (aw - 0.55) - 0.04, u + d * (aw - 0.55) + 0.04, 0.1, ay + 0.2, spring - 0.9, SASH);
    (slab)(out, f, u - 0.34, u + 0.34, 0, 0.22, ay + ah - 0.15, Y.base - 0.3, TRIM, Tgranite(), false);
    (slab)(out, f, u - r - 0.2, u + r + 0.2, 0, 0.25, ay - 0.2, ay + 0.05, VOUSSOIR, Tgranite());
  }

  // bank-of-italy.ts:184
  (panel)(out, f, -0.3, L + 0.3, 0.02, Y.base - 0.45, Y.base, SHADE);
  for (double u = 0.35; u < L - 0.1; u += 0.85) (slab)(out, f, u - 0.1, u + 0.1, 0, 0.6, Y.base - 0.3, Y.base, VOUSSOIR, FIXED_);
  (slab)(out, f, -0.75, L + 0.75, -0.3, 0.8, Y.base, Y.belt, TRIM, Tgranite());
  (panel)(out, f, -0.75, L + 0.75, 0.81, Y.base + 0.12, Y.base + 0.2, JOINT);

  // bank-of-italy.ts:190
  for (double y = Y.belt + 0.6; y < Y.s3 - 0.3; y += 0.62) (panel)(out, f, 0, L, 0.03, y - 0.05, y + 0.05, JOINT);
  for (int k = 0; k < n; k++) {
    const double u = mid(k);
    const double w = jsMin(1.8, step * 0.5);
    (arch)(out, f, u, 0.05, Y.belt + 0.5, w + 0.6, Y.s3 - Y.belt - 0.6, VOUSSOIR, 6, Tterracotta());
    (arch)(out, f, u, 0.07, Y.belt + 0.6, w, Y.s3 - Y.belt - 0.95, GLASS, 6);
    (panel)(out, f, u - 0.04, u + 0.04, 0.08, Y.belt + 0.6, Y.s3 - 0.75, SASH);
    (slab)(out, f, u - 0.18, u + 0.18, 0, 0.15, Y.s3 - 0.6, Y.s3 - 0.15, TRIM, FIXED_, false);
  }

  (slab)(out, f, -0.4, L + 0.4, -0.2, 0.42, Y.s3, Y.balc, TRIM, Tterracotta());
  (panel)(out, f, -0.4, L + 0.4, 0.43, Y.s3 + 0.08, Y.s3 + 0.16, JOINT);

  // bank-of-italy.ts:204
  for (double y = Y.balc + 0.75; y < Y.shaft - 0.1; y += 0.75) (panel)(out, f, 0, L, 0.025, y - 0.035, y + 0.035, JOINT);
  const double ww = jsMin(1.9, step * 0.55);
  for (int s = 0; s < 5; s++) {
    const double y0 = Y.balc + s * Y.floor + 0.55;
    const double y1 = y0 + Y.floor - 1.05;
    for (int k = 0; k < n; k++) {
      const double u = mid(k);
      (panel)(out, f, u - ww / 2 - 0.2, u + ww / 2 + 0.2, 0.04, y0 - 0.1, y1 + 0.2, TRIM);
      (panel)(out, f, u - ww / 2, u + ww / 2, 0.06, y0, y1, GLASS);
      (panel)(out, f, u - 0.05, u + 0.05, 0.07, y0, y1, SASH);
      (panel)(out, f, u - ww / 2, u + ww / 2, 0.07, y0 + (y1 - y0) * 0.55 - 0.04, y0 + (y1 - y0) * 0.55 + 0.04, SASH);
      (slab)(out, f, u - ww / 2 - 0.3, u + ww / 2 + 0.3, 0, 0.2, y0 - 0.22, y0 - 0.06, TRIM, FIXED_);
      if (s == 0) (balustrade)(out, f, u - ww / 2 - 0.15, u + ww / 2 + 0.15, Y.balc, Y.balc + 0.5, 0.3);
      if (s == 4) (balustrade)(out, f, u - ww / 2 - 0.15, u + ww / 2 + 0.15, y0 - 0.06, y0 + 0.5, 0.35);
      if (s % 2 == 0) {
        (slab)(out, f, u - ww / 2 - 0.35, u + ww / 2 + 0.35, 0, 0.28, y1 + 0.3, y1 + 0.5, TRIM, FIXED_);
        (slab)(out, f, u - 0.2, u + 0.2, 0, 0.12, y1 - 0.02, y1 + 0.3, TRIM, FIXED_, false);
      }
    }
  }
  const double s8 = Y.balc + 4 * Y.floor;
  (slab)(out, f, -0.25, L + 0.25, -0.1, 0.25, s8 - 0.05, s8 + 0.2, TRIM, Tterracotta());
  const double ends[2][2] = {{0, q}, {L - q, L}};
  for (const auto& e : ends) {
    const double u0 = e[0], u1 = e[1];
    (slab)(out, f, u0, u1, 0, 0.08, Y.balc, Y.shaft, TERRA, Tterracotta(), false);
    for (double y = Y.balc + 0.75; y < Y.shaft - 0.1; y += 0.75) (panel)(out, f, u0, u1, 0.09, y - 0.04, y + 0.04, JOINT);
  }

  // bank-of-italy.ts:236
  (slab)(out, f, -0.35, L + 0.35, -0.2, 0.35, Y.shaft, Y.course, TRIM, Tterracotta());
  for (int k = 0; k <= n; k++) {
    const double u0 = k == 0 ? 0 : k == n ? L - q : edge(k) - 0.3;
    const double u1 = k == 0 ? q : k == n ? L : edge(k) + 0.3;
    (slab)(out, f, u0, u1, 0, 0.18, Y.course, Y.arches, TRIM, Tterracotta(), false);
    (slab)(out, f, u0 - 0.08, u1 + 0.08, 0, 0.26, Y.arches - 0.3, Y.arches, TRIM, FIXED_, false);
  }
  for (int k = 0; k < n; k++) {
    const double u = mid(k);
    const double w = jsMin(1.9, step * 0.55);
    (arch)(out, f, u, 0.04, Y.course + 0.2, w + 0.45, Y.arches - Y.course - 0.45, TRIM, 6);
    (arch)(out, f, u, 0.06, Y.course + 0.3, w, Y.arches - Y.course - 0.75, GLASS, 6);
    (panel)(out, f, u - 0.04, u + 0.04, 0.07, Y.course + 0.3, Y.arches - 0.45 - w / 2, SASH);
    (slab)(out, f, u - 0.18, u + 0.18, 0, 0.16, Y.arches - 0.55, Y.arches - 0.1, TRIM, FIXED_, false);
    const double fy = (Y.arches + Y.frieze) / 2;
    (panel)(out, f, u - 0.5, u + 0.5, 0.05, fy - 0.38, fy + 0.38, TRIM);
    (panel)(out, f, u - 0.38, u + 0.38, 0.07, fy - 0.28, fy + 0.28, GLASS);
    (swag)(out, f, edge(k) + 0.35, u - 0.55, 0.06, fy + 0.35, 0.35, TRIM);
    (swag)(out, f, u + 0.55, edge(k + 1) - 0.35, 0.06, fy + 0.35, 0.35, TRIM);
  }
  for (int k = 0; k <= n; k++) {
    const double u = k == 0 ? q / 2 : k == n ? L - q / 2 : edge(k);
    const double fy = (Y.arches + Y.frieze) / 2;
    (roundel)(out, f, u, 0.07, fy + 0.05, 0.45, TRIM, 6);
    (roundel)(out, f, u, 0.09, fy + 0.05, 0.26, SHADE);
  }
  (panel)(out, f, -0.2, L + 0.2, 0.02, Y.arches, Y.arches + 0.08, JOINT);

  // bank-of-italy.ts:267
  const double fz = Y.frieze;
  (slab)(out, f, -0.3, L + 0.3, -0.2, 0.3, fz, fz + 0.3, TRIM, Tterracotta());
  (panel)(out, f, -0.3, L + 0.3, 0.31, fz + 0.02, fz + 0.12, SHADE);
  for (double u = 0.25; u < L - 0.1; u += 0.6) (slab)(out, f, u - 0.09, u + 0.09, 0.3, 1.25, fz + 0.3, fz + 0.62, TRIM, FIXED_);
  (panel)(out, f, -1.3, L + 1.3, 0.31, fz + 0.3, fz + 0.62, SHADE);
  (slab)(out, f, -1.35, L + 1.35, -0.2, 1.35, fz + 0.62, Y.top - 0.25, TRIM, Tterracotta());
  (panel)(out, f, -1.35, L + 1.35, 1.36, fz + 0.72, fz + 0.8, JOINT);
  (slab)(out, f, -1.45, L + 1.45, -0.2, 1.45, Y.top - 0.25, Y.top, TERRA, Tterracotta());
}

// bank-of-italy.ts:286
inline void plainWall(MeshBuilder& out, const Fr& f, const HY& Y) {
  const double L = f.L;
  (panel)(out, f, 0, L, 0, 0, Y.top, PLAIN, Tstucco());
  (slab)(out, f, -0.1, L + 0.1, -0.2, 0.3, Y.top - 0.6, Y.top, PLAIN, Tstucco());
  if (L < 4) return;
  const double n = jsMax(1, jsRound((L - 2) / 3.6));
  const double step = (L - 2) / n;
  for (int s = 0; s < 6; s++) {
    const double y0 = Y.balc + s * Y.floor + 0.7;
    for (int k = 0; k < n; k++) {
      const double u = 1 + step * (k + 0.5);
      (panel)(out, f, u - 0.6, u + 0.6, 0.04, y0, y0 + 1.6, GLASS);
    }
  }
}

// bank-of-italy.ts:304
inline void bankOfItaly(MeshBuilder& out, const Fit& fit) {
  const Ring raw = common_ts::rawRing(fit);
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  const Ring ring = area >= 0 ? raw : Ring(raw.rbegin(), raw.rend());

  const double k = (fit.height == 0 || std::isnan(fit.height) ? 35 : fit.height) / 35;
  const HY Y{H0.plinth * k, H0.base * k, H0.belt * k, H0.s3 * k, H0.balc * k, H0.floor * k, H0.shaft * k, H0.course * k, H0.arches * k, H0.frieze * k, H0.top * k};

  const int N = (int)ring.size();
  auto len = [&](int i) { const P2& a = ring[(i + N) % N]; const P2& b = ring[(i + 1) % N]; return jsHypot({b.x - a.x, b.z - a.z}); };
  int front = 0;
  for (int i = 1; i < N; i++) if (len(i) > len(front)) front = i;
  const int side = len(front - 1) > len(front + 1) ? (front - 1 + N) % N : (front + 1) % N;
  const std::set<int> dressed{front, side};

  for (int i = 0; i < N; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % N]);
    if (dressed.count(i)) {
      (streetFront)(out, f, jsMax(2, jsRound((f.L - 1) / 3.3)), Y);
    } else (plainWall)(out, f, Y);
  }
  geo::capPolygon(out, ring, Y.top - 0.1, ROOF, Tmetal());

  // bank-of-italy.ts:331
  const Fr F = frameOf(ring[front], ring[(front + 1) % N]);
  const P2 pc = pt(F, F.L * 0.62, -jsMin(8, F.L * 0.4));
  geo::prism(out, pc.x, pc.z, Y.top - 0.1, Y.top + 2.6, 2.2, 4, PLAIN, Tstucco());
  const bool cornerAtEnd = side == (front + 1) % N;
  const P2 fp = pt(F, cornerAtEnd ? F.L - 1.6 : 1.6, -1.6);
  geo::prism(out, fp.x, fp.z, Y.top, Y.top + 7, 0.07, 6, Rgb{0.86, 0.86, 0.84}, Tmetal(), 0.05);
  geo::prism(out, fp.x, fp.z, Y.top + 7, Y.top + 7.2, 0.13, 6, Rgb{0.82, 0.66, 0.3}, FIXED_, 0.13);
}

}  // namespace boi_ts

inline bool hasBankOfItaly(const std::string& k) { return k == "bankOfItaly"; }
inline bool buildBankOfItaly(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "bankOfItaly") { boi_ts::bankOfItaly(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
