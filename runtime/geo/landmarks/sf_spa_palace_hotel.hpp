// landmarks/sf/showpieces/palace-hotel.ts — palaceHotel (lmSPa). Line by line; `// palace-hotel.ts:N` tags.
// signText is a documented no-op (signage.hpp).
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "sf_spa_common.hpp"
#include "../js_tan.hpp"
#include "signage.hpp"

namespace geo {
namespace spa {
namespace palace_ts {
using common_ts::Fr;
using common_ts::frameOf;
using common_ts::P;
using common_ts::pt;
using common_ts::UV;

constexpr double FIXED_ = 0;
constexpr double EMIT_ = 0.5;
inline double Tbrick() { return surfaceTag("brick"); }
inline double Tterracotta() { return surfaceTag("terracotta"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tglass() { return surfaceTag("glass"); }
inline double Tconcrete() { return surfaceTag("concrete"); }

// palace-hotel.ts:37
inline const Rgb BRICK{0.82, 0.69, 0.5};
inline const Rgb BAND{0.74, 0.61, 0.44};
inline const Rgb JOINT{0.5, 0.41, 0.3};
inline const Rgb CREAM{0.91, 0.87, 0.77};
inline const Rgb CREAM_D{0.8, 0.76, 0.66};
inline const Rgb SOFFIT{0.6, 0.57, 0.5};
inline const Rgb DARK{0.12, 0.13, 0.14};
inline const Rgb FRAME{0.08, 0.08, 0.09};
inline const Rgb GLASS{0.24, 0.26, 0.28};
inline const Rgb IRON{0.13, 0.13, 0.13};
inline const Rgb ROOF{0.45, 0.43, 0.41};
inline const Rgb SKY{0.6, 0.68, 0.72};
inline const Rgb BAR{0.3, 0.32, 0.33};
inline const Rgb GOLD{0.85, 0.7, 0.36};
inline const Rgb FLAGS[3] = {{0.7, 0.14, 0.14}, {0.15, 0.2, 0.45}, {0.9, 0.88, 0.82}};

// palace-hotel.ts:53
struct Ys { double base, baseTop, shaft, string, top, corn, eaves, court; };
inline const Ys Y{8.4, 9.6, 29.4, 30.1, 33.6, 34.4, 35.4, 15.5};
constexpr double FLOOR = 3.3;

// palace-hotel.ts:81
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = true, bool back = true) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 4, double tag = FIXED_) {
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

// palace-hotel.ts:114
inline void banded(MeshBuilder& out, const Fr& f, double u0, double u1, double o) {
  (panel)(out, f, u0, u1, o, Y.baseTop, Y.shaft, BAND, Tbrick());
  for (double y = Y.baseTop + 0.7; y < Y.shaft - 0.2; y += 0.7) (panel)(out, f, u0, u1, o + 0.02, y - 0.07, y + 0.07, JOINT);
}
inline void shaftWindow(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, bool bal) {
  (panel)(out, f, u - w / 2, u + w / 2, o + 0.03, y0 + 0.85, y0 + 2.85, GLASS, Tglass());
  (panel)(out, f, u - w / 2 - 0.2, u + w / 2 + 0.2, o + 0.02, y0 + 2.85, y0 + 3.15, CREAM_D, Tterracotta());
  if (bal) {
    (slab)(out, f, u - w / 2 - 0.25, u + w / 2 + 0.25, o, o + 0.45, y0 + 0.65, y0 + 0.85, CREAM, Tterracotta(), true, false);
    (panel)(out, f, u - w / 2 - 0.25, u + w / 2 + 0.25, o + 0.46, y0 + 1.25, y0 + 1.4, IRON, Tmetal());
  } else {
    (panel)(out, f, u - w / 2 - 0.1, u + w / 2 + 0.1, o + 0.02, y0 + 0.7, y0 + 0.85, CREAM_D, Tterracotta());
  }
}
inline void topWindow(MeshBuilder& out, const Fr& f, double u, double o, double w) {
  (arch)(out, f, u, o + 0.02, Y.string + 0.5, w + 0.6, 2.85, CREAM_D, 4, Tterracotta());
  (arch)(out, f, u, o + 0.04, Y.string + 0.6, w, 2.55, GLASS, 4, Tglass());
  (panel)(out, f, u - 0.18, u + 0.18, o + 0.05, Y.string + 2.75, Y.string + 3.35, CREAM);
}
// palace-hotel.ts:141
inline void base(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double pitch) {
  (panel)(out, f, u0, u1, o, 0, Y.base, CREAM, Tterracotta());
  const double n = jsMax(1, jsRound((u1 - u0) / pitch));
  const double step = (u1 - u0) / n;
  for (int i = 0; i < n; i++) {
    const double u = u0 + step * (i + 0.5);
    const double w = jsMin(4.6, step - 2.0);
    if (w < 1.2) continue;
    (panel)(out, f, u - w / 2 - 0.25, u + w / 2 + 0.25, o + 0.02, 0.3, 7.2, FRAME, Tmetal());
    (panel)(out, f, u - w / 2, u + w / 2, o + 0.04, 0.4, 4.6, DARK, Tglass());
    (panel)(out, f, u - w / 2, u + w / 2, o + 0.04, 5.3, 7.0, GLASS, Tglass());
    for (double k : {-1.0, 1.0}) (panel)(out, f, u + (k * w) / 6 - 0.1, u + (k * w) / 6 + 0.1, o + 0.05, 0.4, 7.0, FRAME, Tmetal());
  }
  (panel)(out, f, u0, u1, o + 0.01, 0, 0.3, CREAM_D, Tterracotta());
}
inline void bands(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double ext) {
  (panel)(out, f, u0, u1, o + 0.04, Y.base - 0.1, Y.base + 0.5, CREAM_D, Tterracotta());
  (slab)(out, f, u0 - ext, u1 + ext, o - 0.4, o + 0.55, Y.base + 0.5, Y.baseTop, CREAM, Tterracotta(), true, false);
  (slab)(out, f, u0 - ext * 0.5, u1 + ext * 0.5, o - 0.3, o + 0.25, Y.shaft, Y.string, CREAM, Tterracotta(), true, false);
  (panel)(out, f, u0, u1, o + 0.24, Y.string + 0.35, Y.string + 0.5, IRON, Tmetal());
  (panel)(out, f, u0, u1, o, Y.string, Y.top - 0.8, BRICK, Tbrick());
  (panel)(out, f, u0, u1, o, Y.top - 0.8, Y.corn, CREAM, Tterracotta());
  (slab)(out, f, u0 - ext * 1.4, u1 + ext * 1.4, o - 0.4, o + 0.35, Y.top, Y.corn, CREAM_D, Tterracotta(), false, false);
  (slab)(out, f, u0 - ext * 2.4, u1 + ext * 2.4, o - 0.5, o + 1.3, Y.corn, Y.eaves, CREAM, Tterracotta(), true, false);
  (panel)(out, f, u0 - ext * 2.4, u1 + ext * 2.4, o + 1.31, Y.corn + 0.15, Y.corn + 0.25, SOFFIT);
}
// palace-hotel.ts:173
inline void brackets(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double pitch) {
  const double n = jsMax(1, jsRound((u1 - u0) / pitch));
  const double step = (u1 - u0) / n;
  for (int i = 0; i <= n; i++) {
    const double u = u0 + step * i;
    auto Q = [&](double uu, double oo, double y) { return P(f, uu, oo, y); };
    const double a = u - 0.17, b = u + 0.17, y0 = Y.corn - 0.75, y1 = Y.corn, o1 = o + 1.1;
    out.quad({Q(a, o1, y0 + 0.35), Q(b, o1, y0 + 0.35), Q(b, o1, y1), Q(a, o1, y1)}, V3{f.nx, 0, f.nz}, UV, CREAM, Tterracotta());
    out.quad({Q(a, o, y0), Q(a, o1, y0 + 0.35), Q(a, o1, y1), Q(a, o, y1)}, V3{-f.tx, 0, -f.tz}, UV, CREAM_D, Tterracotta());
    out.quad({Q(b, o1, y0 + 0.35), Q(b, o, y0), Q(b, o, y1), Q(b, o1, y1)}, V3{f.tx, 0, f.tz}, UV, CREAM_D, Tterracotta());
    out.quad({Q(a, o, y0), Q(b, o, y0), Q(b, o1, y0 + 0.35), Q(a, o1, y0 + 0.35)}, V3{0, -1, 0}, UV, SOFFIT, Tterracotta());
    const double c = u + step / 2;
    if (i < n) {
      const double ol = o + 1.15;
      const double s = 0.38;
      out.quad({Q(c - s, ol, Y.eaves), Q(c + s, ol, Y.eaves), Q(c + s * 0.45, ol, Y.eaves + 0.75), Q(c - s * 0.45, ol, Y.eaves + 0.75)}, V3{f.nx, 0, f.nz}, UV, CREAM, Tterracotta());
      out.quad({Q(c + s, ol, Y.eaves), Q(c - s, ol, Y.eaves), Q(c - s * 0.45, ol, Y.eaves + 0.75), Q(c + s * 0.45, ol, Y.eaves + 0.75)}, V3{-f.nx, 0, -f.nz}, UV, CREAM_D, Tterracotta());
    }
  }
}

// palace-hotel.ts:200
inline void front(MeshBuilder& out, const Fr& f) {
  const double L = f.L;
  const double strip = 1.7;
  const double pavW = jsMin(7.2, L * 0.12);
  const double proud = 0.35;
  const double pitch = 3.3;
  const std::array<double, 2> p0{0, pavW};
  const std::array<double, 2> s0{pavW, pavW + strip};
  const std::array<double, 2> r{pavW + strip, L - pavW - strip};
  const std::array<double, 2> s1{L - pavW - strip, L - pavW};
  const std::array<double, 2> p1{L - pavW, L};

  (base)(out, f, 0, L, 0, 6.6);
  (bands)(out, f, 0, L, 0, 0.3);
  (panel)(out, f, r[0], r[1], 0, Y.baseTop, Y.shaft, BRICK, Tbrick());
  for (const auto& ab : {p0, p1}) (slab)(out, f, ab[0], ab[1], -0.1, proud, Y.baseTop, Y.shaft, BRICK, Tbrick(), false, false);
  for (const auto& ab : {s0, s1}) (banded)(out, f, ab[0], ab[1], 0.12);
  const double n = jsMax(1, jsRound((r[1] - r[0]) / pitch));
  const double step = (r[1] - r[0]) / n;
  std::vector<std::array<double, 2>> cols;
  for (int i = 0; i < n; i++) cols.push_back({r[0] + step * (i + 0.5), 0});
  for (const auto& ab : {p0, p1}) for (double t : {0.3, 0.7}) cols.push_back({ab[0] + (ab[1] - ab[0]) * t, proud});
  for (const auto& uo : cols) {
    const double u = uo[0], o = uo[1];
    for (int k = 0; k < 6; k++) {
      const bool bal = o > 0 ? k % 2 == 0 : k == 0 || k == 4;
      (shaftWindow)(out, f, u, o, Y.baseTop + k * FLOOR, 1.25, bal);
    }
    (topWindow)(out, f, u, 0, 1.3);
  }
  (brackets)(out, f, -0.3, L + 0.3, 0, 1.9);
}

// palace-hotel.ts:236
inline void cornerFacet(MeshBuilder& out, const Fr& f, bool middle, bool door) {
  const double L = f.L;
  (panel)(out, f, 0, L, 0, 0, Y.base, CREAM, Tterracotta());
  if (middle) {
    if (door) {
      (panel)(out, f, L / 2 - 1.3, L / 2 + 1.3, 0.02, 0.2, 7.2, FRAME, Tmetal());
      (panel)(out, f, L / 2 - 1.05, L / 2 + 1.05, 0.04, 0.3, 4.4, DARK, Tglass());
      (panel)(out, f, L / 2 - 1.05, L / 2 + 1.05, 0.04, 5.0, 7.0, GLASS, Tglass());
    } else (panel)(out, f, L / 2 - 1.0, L / 2 + 1.0, 0.03, 0.4, 7.0, DARK, Tglass());
    (panel)(out, f, 0, L, 0, Y.baseTop, Y.shaft, BRICK, Tbrick());
    for (int k = 0; k < 6; k++) (shaftWindow)(out, f, L / 2, 0, Y.baseTop + k * FLOOR, 1.15, true);
    (topWindow)(out, f, L / 2, 0, 1.15);
  } else (banded)(out, f, 0, L, 0);
  (bands)(out, f, 0, L, 0, 0.05);
  (brackets)(out, f, 0, L, 0, L);
}

// palace-hotel.ts:256
inline void palaceHotel(MeshBuilder& out, const Fit& fit) {
  const Ring raw = common_ts::rawRing(fit);
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  const Ring ring0 = area >= 0 ? raw : Ring(raw.rbegin(), raw.rend());
  const Ring ring = geo::lmt9::simplifyRing(ring0, 1.0);
  const int N = (int)ring.size();

  const int fi = geo::lmt2::edgeFacing(ring, 0);
  std::vector<double> lens;
  for (int i = 0; i < N; i++) lens.push_back(frameOf(ring[i], ring[(i + 1) % N]).L);
  const double neighbours = (lens[(fi + 1) % N] + lens[(fi - 1 + N) % N]) / 2;
  const int market = lens[fi] <= neighbours ? fi : (fi + 1) % N;
  const int newMont = (market - 1 + N) % N;

  // palace-hotel.ts:274
  const double R = 5;
  const int SEG = 3;
  std::vector<Ring> corners;
  std::vector<double> trims;
  for (int i = 0; i < N; i++) {
    const P2 p = ring[i];
    const P2 prev = ring[(i - 1 + N) % N];
    const P2 next = ring[(i + 1) % N];
    const double d0 = jsOr1(jsHypot({p.x - prev.x, p.z - prev.z}));
    const double d1 = jsOr1(jsHypot({next.x - p.x, next.z - p.z}));
    const double ux = (prev.x - p.x) / d0, uz = (prev.z - p.z) / d0;
    const double vx = (next.x - p.x) / d1, vz = (next.z - p.z) / d1;
    const double cosA = ux * vx + uz * vz;
    const double half = jsAcos(jsMax(-1, jsMin(1, cosA))) / 2;
    double t = R / jsTan(half == 0 || std::isnan(half) ? 1e-3 : half);
    t = jsMin(jsMin(t, d0 / 3), d1 / 3);
    trims.push_back(t);
    const P2 a{p.x + ux * t, p.z + uz * t};
    const P2 b{p.x + vx * t, p.z + vz * t};
    const double bx = ux + vx, bz = uz + vz;
    const double bl = jsOr1(jsHypot({bx, bz}));
    const double rr = t * jsTan(half);
    const double cd = jsHypot({t, rr});
    const P2 c{p.x + (bx / bl) * cd, p.z + (bz / bl) * cd};
    const double a0 = jsAtan2(a.z - c.z, a.x - c.x);
    double a1 = jsAtan2(b.z - c.z, b.x - c.x);
    while (a1 - a0 > M_PI) a1 -= 2 * M_PI;
    while (a1 - a0 < -M_PI) a1 += 2 * M_PI;
    Ring pts;
    for (int k = 0; k <= SEG; k++) {
      const double ang = a0 + ((a1 - a0) * k) / SEG;
      pts.push_back({c.x + jsCos(ang) * rr, c.z + jsSin(ang) * rr});
    }
    corners.push_back(pts);
  }
  Ring outline;
  for (const Ring& c : corners) outline.insert(outline.end(), c.begin(), c.end());

  for (int i = 0; i < N; i++) {
    const P2 a = corners[i][SEG];
    const P2 b = corners[(i + 1) % N][0];
    (front)(out, frameOf(a, b));
    const Ring& c = corners[(i + 1) % N];
    const bool mnCorner = i == newMont;
    for (int k = 0; k < SEG; k++) (cornerFacet)(out, frameOf(c[k], c[k + 1]), k == 1, mnCorner);
  }

  // palace-hotel.ts:322
  const Fr M = frameOf(ring[market], ring[(market + 1) % N]);
  const double depth = frameOf(ring[newMont], ring[market]).L;
  const double cu0 = M.L * 0.22, cu1 = M.L * 0.78;
  const double co0 = -jsMin(42, depth * 0.42), co1 = -13;
  Ring hole{pt(M, cu0, co1), pt(M, cu1, co1), pt(M, cu1, co0), pt(M, cu0, co0)};
  double ha = 0;
  for (int i = 0; i < 4; i++) { const P2& p = hole[i]; const P2& q = hole[(i + 1) % 4]; ha += p.x * q.z - q.x * p.z; }
  if (ha > 0) hole = Ring(hole.rbegin(), hole.rend());
  geo::capPolygonWithHoles(out, {outline, hole}, Y.eaves - 0.1, ROOF, Tconcrete());
  for (int i = 0; i < 4; i++) {
    const Fr f = frameOf(hole[i], hole[(i + 1) % 4]);
    (panel)(out, f, 0, f.L, 0, Y.court, Y.eaves - 0.1, BRICK, Tbrick());
    const double n = jsMax(1, jsRound((f.L - 2) / 3.6));
    const double step = (f.L - 2) / n;
    for (int k = 0; k < n; k++) {
      const double u = 1 + step * (k + 0.5);
      for (double y = Y.court + 3.2; y < Y.shaft; y += FLOOR) (panel)(out, f, u - 0.6, u + 0.6, 0.03, y, y + 1.9, GLASS, Tglass());
    }
    (slab)(out, f, 0, f.L, -0.2, 0.35, Y.eaves - 0.1, Y.eaves + 0.35, CREAM_D, Tterracotta(), false, false);
  }
  {
    const Fr g = frameOf(pt(M, cu0, co1), pt(M, cu1, co1));
    const double w = co1 - co0;
    const double om = -w / 2;
    const double rise = 3.6;
    const double y0 = Y.court, y1 = Y.court + rise;
    const double k = jsHypot({rise, w / 2});
    out.quad({P(g, 0, 0, y0), P(g, g.L, 0, y0), P(g, g.L, om, y1), P(g, 0, om, y1)}, V3{g.nx * rise / k, (w / 2) / k, g.nz * rise / k}, UV, SKY, Tglass());
    out.quad({P(g, g.L, -w, y0), P(g, 0, -w, y0), P(g, 0, om, y1), P(g, g.L, om, y1)}, V3{-g.nx * rise / k, (w / 2) / k, -g.nz * rise / k}, UV, SKY, Tglass());
    out.quad({P(g, 0, -w, y0), P(g, 0, 0, y0), P(g, 0, om, y1), P(g, 0, om, y1)}, V3{-g.tx, 0, -g.tz}, UV, SKY, Tglass());
    out.quad({P(g, g.L, 0, y0), P(g, g.L, -w, y0), P(g, g.L, om, y1), P(g, g.L, om, y1)}, V3{g.tx, 0, g.tz}, UV, SKY, Tglass());
    const double nb = jsRound(g.L / 2.4);
    for (int i = 1; i < nb; i++) {
      const double u = (g.L * i) / nb;
      const double sides[2][2] = {{0, om}, {-w, om}};
      for (const auto& sd : sides) {
        const double oa = sd[0], ob = sd[1];
        const double s = oa == 0 ? 1 : -1;
        const double lift = 0.04;
        out.quad({P(g, u - 0.12, oa, y0 + lift), P(g, u + 0.12, oa, y0 + lift), P(g, u + 0.12, ob, y1 + lift), P(g, u - 0.12, ob, y1 + lift)},
          V3{g.nx * s * rise / k, (w / 2) / k, g.nz * s * rise / k}, UV, BAR, Tmetal());
      }
    }
    (slab)(out, g, 0, g.L, om - 0.2, om + 0.2, y1 - 0.05, y1 + 0.3, BAR, Tmetal(), false, false);
    (slab)(out, g, -0.5, g.L + 0.5, -w - 0.5, 0.5, y0 - 0.4, y0, ROOF, Tconcrete(), false, false);
  }

  // palace-hotel.ts:373
  {
    const Fr J = frameOf(ring[(market + 2) % N], ring[(market + 3) % N]);
    (slab)(out, J, J.L * 0.3, J.L * 0.3 + 9, -14, -6, Y.eaves - 0.1, Y.eaves + 3.2, CREAM_D, Tconcrete(), false);
    (slab)(out, J, J.L * 0.62, J.L * 0.62 + 6, -24, -17, Y.eaves - 0.1, Y.eaves + 2.6, CREAM_D, Tconcrete(), false);
    const P2 c = pt(M, M.L * 0.5, -jsMax(-co0 + 8, depth - 18));
    geo::prism(out, c.x, c.z, Y.eaves - 0.1, Y.eaves + 4.5, 2.2, 8, Rgb{0.4, 0.37, 0.34}, Tmetal(), 0);
  }

  // palace-hotel.ts:382
  {
    const int nm = newMont;
    const P2 a = corners[nm][SEG];
    const P2 b = corners[(nm + 1) % N][0];
    const Fr f = frameOf(a, b);
    const double u = f.L * 0.42;
    const double hw = 6;
    (slab)(out, f, u - hw, u + hw, 0, 4.6, 4.6, 5.3, FRAME, Tmetal());
    out.quad({P(f, u - hw + 0.2, 4.4, 4.58), P(f, u + hw - 0.2, 4.4, 4.58), P(f, u + hw - 0.2, 0.2, 4.58), P(f, u - hw + 0.2, 0.2, 4.58)}, V3{0, -1, 0}, UV, Rgb{1, 0.92, 0.75}, EMIT_);
    for (double s : {-1.0, 1.0}) {
      const P2 p = pt(f, u + s * (hw - 0.3), 4.3);
      geo::prism(out, p.x, p.z, 0, 4.6, 0.09, 6, FRAME, Tmetal(), 0);
    }
    { const P2 nameAt = pt(f, u, 4.62); SignTextOpts o; o.heading = jsAtan2(f.nx, f.nz); o.lit = true; signText(out, "PALACE HOTEL", nameAt.x, 4.95, nameAt.z, 0.42, GOLD, o); }  // palace-hotel.ts:421
    (panel)(out, f, u - 3.2, u + 3.2, 0.05, 0.2, 4.4, DARK, Tglass());
    for (int k = -1; k <= 1; k++) {
      const double pu = u + k * 3.6;
      const V3 p0 = P(f, pu, 0.1, 7.6);
      const V3 p1 = P(f, pu, 3.6, 10.2);
      const double d = 0.06;
      out.quad({V3{p0[0], p0[1] - d, p0[2]}, V3{p1[0], p1[1] - d, p1[2]}, V3{p1[0], p1[1] + d, p1[2]}, V3{p0[0], p0[1] + d, p0[2]}}, V3{f.tx, 0, f.tz}, UV, IRON, Tmetal());
      out.quad({V3{p1[0], p1[1] - d, p1[2]}, V3{p0[0], p0[1] - d, p0[2]}, V3{p0[0], p0[1] + d, p0[2]}, V3{p1[0], p1[1] + d, p1[2]}}, V3{-f.tx, 0, -f.tz}, UV, IRON, Tmetal());
      const V3 q0 = P(f, pu, 1.4, 8.6);
      const Rgb flag = FLAGS[k + 1];
      const std::array<V3, 4> qs{{{q0[0], q0[1] - 2.6, q0[2]}, {p1[0], p1[1] - 2.6, p1[2]}, {p1[0], p1[1] - 0.05, p1[2]}, {q0[0], q0[1] - 0.05, q0[2]}}};
      out.quad(qs, V3{f.tx, 0, f.tz}, UV, flag, FIXED_);
      out.quad({qs[1], qs[0], qs[3], qs[2]}, V3{-f.tx, 0, -f.tz}, UV, flag, FIXED_);
    }
  }
}

}  // namespace palace_ts

inline bool hasPalaceHotel(const std::string& k) { return k == "palaceHotel"; }
inline bool buildPalaceHotel(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "palaceHotel") { palace_ts::palaceHotel(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
