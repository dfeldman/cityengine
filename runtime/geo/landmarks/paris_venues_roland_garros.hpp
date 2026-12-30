// landmarks/paris/venues/roland-garros.ts — rgChatrier, rgLenglen, rgSimonneMathieu, rgCourts. Line-by-line; `// roland-garros.ts:N`.
// File-local names in geo::roland_garros_ts. Uses paris_venues_bowl.hpp (bowl.ts).
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace roland_garros_ts {
using namespace bowl_ts;
// roland-garros.ts:28
inline const Rgb RG_GREEN = {0.05, 0.27, 0.18};
inline const Rgb SEAT = {0.1, 0.35, 0.22};
inline const Rgb SEAT2 = {0.08, 0.3, 0.19};
inline const Rgb CREAM = {0.86, 0.84, 0.78};
inline const Rgb CREAM_DK = {0.72, 0.7, 0.65};
inline const Rgb CONC = {0.74, 0.73, 0.7};
inline const Rgb GLASS = {0.17, 0.2, 0.22};
inline const Rgb STEEL = {0.86, 0.87, 0.88};
inline const Rgb FABRIC = {0.93, 0.93, 0.91};

inline std::function<Rgb(int, double)> K(const Rgb& c) { return [c](int, double) { return c; }; }

// roland-garros.ts:38
inline Sup lerpS(const Sup& s0, const Sup& s1, double f) { return {s0.a + (s1.a - s0.a) * f, s0.b + (s1.b - s0.b) * f, s0.n + (s1.n - s0.n) * f}; }

// roland-garros.ts:41 — a tier of seats as `rows` bands from ring s0 at y0 to ring s1 at y1, alternating two greens
inline void tier(MeshBuilder& out, const Sup& s0, double y0, const Sup& s1, double y1, int rows, int segs, const Rgb& c0 = SEAT, const Rgb& c1 = SEAT2) {
  for (int r = 0; r < rows; r++) {
    BandOpts o; o.segs = segs;
    const Rgb c = (r % 2 == 0) ? c0 : c1;
    band(out, lerpS(s0, s1, (double)r / rows), y0 + ((y1 - y0) * r) / rows, lerpS(s0, s1, (double)(r + 1) / rows), y0 + ((y1 - y0) * (r + 1)) / rows, IN, K(c), o);
  }
}

// roland-garros.ts:50 — the clay of a show court out to the stands' front wall
inline void courtFloor(MeshBuilder& out, const Sup& wall, double y, double hx, double hz, double wallH) {
  disc(out, wall, y - 0.02, CLAY, 64);
  clayCourt(out, 0, 0, 0, y, hx, hz);
  BandOpts o; o.segs = 64;
  band(out, wall, y - 0.6, wall, y + wallH, IN, K(RG_GREEN), o);
}

// roland-garros.ts:59 — a facade ring of vertical louvres
inline void louvred(MeshBuilder& out, const Sup& s, double g, double top, int fins, double finDepth, double conc) {
  BandOpts o; o.segs = 96;
  band(out, s, g - 0.5, s, g + 4.5, OUT, K(GLASS), o);
  BandOpts o2; o2.segs = 96; o2.tag = conc;
  band(out, s, g + 4.5, s, top, OUT, K(CREAM_DK), o2);
  for (int i = 0; i < fins; i++) {
    const double th = ((double)i / fins) * M_PI * 2;
    const double r = supR(s, th);
    const double dx = jsCos(th);
    const double dz = jsSin(th);
    const double cx = dx * (r + finDepth / 2);
    const double cz = dz * (r + finDepth / 2);
    // roland-garros.ts:68 — a fin: a thin box turned to the ring's radial direction
    const double tx = -dz;
    const double tz = dx;
    const double h0 = g + 4.5;
    const double hw = 0.18;
    auto P = [&](double a, double b, double y) -> V3 { return {cx + dx * a + tx * b, y, cz + dz * a + tz * b}; };
    for (double sgn : {-1.0, 1.0}) quadN(out, {{P(-finDepth / 2, sgn * hw, h0), P(finDepth / 2, sgn * hw, h0), P(finDepth / 2, sgn * hw, top), P(-finDepth / 2, sgn * hw, top)}}, V3{tx * sgn, 0, tz * sgn}, CREAM, conc);
    quadN(out, {{P(finDepth / 2, -hw, h0), P(finDepth / 2, hw, h0), P(finDepth / 2, hw, top), P(finDepth / 2, -hw, top)}}, V3{dx, 0, dz}, CREAM, conc);
  }
  band(out, lerpS(s, s, 0), top, Sup{s.a + finDepth, s.b + finDepth, s.n}, top, UP, K(CREAM), o2);
  band(out, Sup{s.a + finDepth, s.b + finDepth, s.n}, top - 1.2, Sup{s.a + finDepth, s.b + finDepth, s.n}, top, OUT, K(CREAM), o2);
}
}  // namespace roland_garros_ts

// roland-garros.ts:82 — Philippe-Chatrier
inline void rgChatrier(MeshBuilder& out, const Fit& fit) {
  using namespace roland_garros_ts;
  const double conc = surfaceTag("concrete");
  const double metal = surfaceTag("metal");
  const double A = jsMin(jsMax(fit.hx, 40), 60);
  const double B = jsMin(jsMax(fit.hz, 40), 60);
  const double kx = A / 55;
  const double kz = B / 55;
  auto S = [&](double a, double b, double n) -> Sup { return {a * kx, b * kz, n}; };
  auto O = [](int segs, double tag = FIXED) { BandOpts o; o.segs = segs; o.tag = tag; return o; };
  const double g = groundMid(fit);
  const double y = g + 0.4;
  const Sup wall = S(22, 12.5, 7);
  courtFloor(out, wall, y, 20.6, 10.3, 2.4);
  // roland-garros.ts:96 — the lower tier, the boxes, the upper tier
  tier(out, wall, y + 2.4, S(36, 27, 4), g + 13, 8, 80);
  band(out, S(36, 27, 4), g + 13, S(37, 28, 4), g + 13, UP, K(CONC), O(80, conc));
  band(out, S(37, 28, 4), g + 13, S(37, 28, 4), g + 15, IN, K(GLASS), O(80));
  tier(out, S(37, 28, 4), g + 15, S(51, 50, 5), g + 27, 8, 80);
  band(out, S(51, 50, 5), g + 27, S(51, 50, 5), g + 28.2, IN, K(RG_GREEN), O(80));
  band(out, S(51, 50, 5), g + 28.2, S(53.4, 53.4, 6), g + 28.2, UP, K(CONC), O(96, conc));
  louvred(out, S(53.4, 53.4, 6), g, g + 28.2, 112, 1.2, conc);

  // roland-garros.ts:106 — the roof: two rack rails along the long stands' tops, and the eleven wings
  const double zr = 49 * kz;
  const double xr = 55 * kx;
  for (double s : {-1.0, 1.0}) {
    box(out, 0, g + 30.4, s * zr, xr, 1.5, 0.9, STEEL, metal);
    for (int k = 0; k <= 8; k++) {
      const double x = -xr + (2 * xr * k) / 8;
      box(out, x, g + 28.6, s * zr, 0.45, 1.0, 0.45, STEEL, metal);
    }
  }
  const int N = 11;
  const double span = zr + 1;
  const double x0 = 26 * kx;
  const double x1 = 52 * kx;
  auto wingX = [&](int i) -> double { return x0 + ((x1 - x0) * i) / (N - 1); };
  // roland-garros.ts:121 — each wing an aerofoil truss
  auto bow = [&](double z) -> double { return 3.2 * (1 - std::pow(z / span, 2)); };
  const double yb = g + 32;
  for (int i = 0; i < N; i++) {
    const double x = wingX(i);
    const int Kk = 14;
    for (int k = 0; k < Kk; k++) {
      const double za = -span + (2 * span * k) / Kk;
      const double zb = -span + (2 * span * (k + 1)) / Kk;
      strut(out, V3{x, yb + bow(za), za}, V3{x, yb + bow(zb), zb}, 0.5, 0.5, STEEL, metal, false);
      strut(out, V3{x, yb + 3 + bow(za), za}, V3{x, yb + 3 + bow(zb), zb}, 0.6, 0.6, STEEL, metal, false);
      strut(out, V3{x, yb + bow(za), za}, V3{x, yb + 3 + bow(zb), zb}, 0.25, 0.25, STEEL, metal, false);
    }
    for (int k = 0; k <= 7; k++) {
      const double z = -span + (2 * span * k) / 7;
      strut(out, V3{x, yb + bow(z), z}, V3{x, yb + 3 + bow(z), z}, 0.35, 0.35, STEEL, metal, false);
    }
    // roland-garros.ts:136 — the folded fabric between this wing and the next
    if (i + 1 < N) {
      const double xn = wingX(i + 1);
      const int K2 = 8;
      for (int k = 0; k < K2; k++) {
        const double za = -span + (2 * span * k) / K2;
        const double zb = -span + (2 * span * (k + 1)) / K2;
        quadN(out, {{V3{x, yb + 3 + bow(za), za}, V3{x, yb + 3 + bow(zb), zb}, V3{xn, yb + 1.2 + bow(zb), zb}, V3{xn, yb + 1.2 + bow(za), za}}}, V3{-0.4, 1, 0}, FABRIC);
        quadN(out, {{V3{x, yb + 2.6 + bow(za), za}, V3{x, yb + 2.6 + bow(zb), zb}, V3{xn, yb + 0.8 + bow(zb), zb}, V3{xn, yb + 0.8 + bow(za), za}}}, V3{0.4, -1, 0}, Rgb{0.78, 0.79, 0.78});
      }
    }
  }
  // roland-garros.ts:148 — the floodlights' row along each rail's inner face
  for (double s : {-1.0, 1.0}) for (int k = 0; k < 18; k++) box(out, -xr + 3 + ((2 * xr - 6) * k) / 17, g + 29.2, s * (zr - 1), 0.6, 0.3, 0.1, Rgb{1, 0.97, 0.86}, 0.5);
}

// roland-garros.ts:153 — Suzanne-Lenglen
inline void rgLenglen(MeshBuilder& out, const Fit& fit) {
  using namespace roland_garros_ts;
  const double conc = surfaceTag("concrete");
  const double A = jsMin(jsMax(fit.hx, 30), 45);
  const double B = jsMin(jsMax(fit.hz, 28), 44);
  const double kx = A / 40.6;
  const double kz = B / 38.8;
  auto S = [&](double a, double b, double n) -> Sup { return {a * kx, b * kz, n}; };
  auto O = [](int segs, double tag = FIXED) { BandOpts o; o.segs = segs; o.tag = tag; return o; };
  const double g = groundMid(fit);
  const double y = g + 0.4;
  const Sup wall = S(21.5, 12, 6);
  courtFloor(out, wall, y, 20, 10.3, 2.2);
  tier(out, wall, y + 2.2, S(31, 26, 2.6), g + 11, 7, 72);
  band(out, S(31, 26, 2.6), g + 11, S(31.8, 26.8, 2.6), g + 11, UP, K(CONC), O(72, conc));
  band(out, S(31.8, 26.8, 2.6), g + 11, S(31.8, 26.8, 2.6), g + 12.6, IN, K(GLASS), O(72));
  tier(out, S(31.8, 26.8, 2.6), g + 12.6, S(38.4, 36.4, 2.15), g + 20.5, 6, 72);
  band(out, S(38.4, 36.4, 2.15), g + 20.5, S(38.4, 36.4, 2.15), g + 21.6, IN, K(RG_GREEN), O(72));
  // roland-garros.ts:166 — the round drum outside
  const Sup outer = S(40.2, 38.5, 2.05);
  band(out, S(38.4, 36.4, 2.15), g + 21.6, outer, g + 21.6, UP, K(CONC), O(72, conc));
  band(out, outer, g - 0.5, outer, g + 21.6, OUT, [&](int i, double) { return i % 2 == 0 ? CREAM_DK : GLASS; }, O(72, conc));
  const int piers = 36;
  for (int i = 0; i < piers; i++) {
    const double th = ((double)i / piers) * M_PI * 2;
    const V3 p = supAt(S(40.9, 39.2, 2.05), th, 0);
    box(out, p[0], g + 10.5, p[2], 0.7, 11, 0.7, CREAM, conc);
  }
  band(out, S(41.6, 39.9, 2.05), g + 19.8, S(41.6, 39.9, 2.05), g + 22.2, OUT, K(CREAM), O(72, conc));
  band(out, outer, g + 22.2, S(41.6, 39.9, 2.05), g + 22.2, UP, K(CREAM), O(72, conc));
  band(out, outer, g + 19.8, S(41.6, 39.9, 2.05), g + 19.8, DOWN, K(CREAM_DK), O(72, conc));
  // roland-garros.ts:178 — the band of the club's green round the drum
  band(out, S(40.25, 38.55, 2.05), g + 17.6, S(40.25, 38.55, 2.05), g + 19.4, OUT, K(RG_GREEN), O(72));
}

namespace roland_garros_ts {
// roland-garros.ts:186
inline const Rgb PANE = {0.56, 0.68, 0.66};
inline const Rgb PANE_LEAF = {0.22, 0.38, 0.24};
inline const Rgb FRAME = {0.9, 0.91, 0.9};
}  // namespace roland_garros_ts

// roland-garros.ts:192 — Simonne-Mathieu
inline void rgSimonneMathieu(MeshBuilder& out, const Fit& fit) {
  using namespace roland_garros_ts;
  const double conc = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double A = jsMin(jsMax(fit.hx, 30), 45);
  const double B = jsMin(jsMax(fit.hz, 25), 38);
  const double kx = A / 40.8;
  const double kz = B / 33;
  const double g = groundMid(fit);
  const double y = g + 0.3;
  const Sup wall = {21.5 * kx, 11.5 * kz, 8};
  courtFloor(out, wall, y, 20, 10, 1.4);
  const Sup back = {31 * kx, 23 * kz, 5};
  tier(out, wall, y + 1.4, back, g + 6.5, 8, 64);
  BandOpts o64; o64.segs = 64;
  band(out, back, g + 6.5, back, g + 7.3, IN, K(RG_GREEN), o64);

  // roland-garros.ts:211 — the four greenhouses
  const double gx0 = 31 * kx;
  const double gx1 = A;
  const double gz0 = 23 * kz;
  const double gz1 = B;
  const double H = 7.5;
  const double houses[4][4] = {
    {gx0, gx1, -gz1, gz1}, {-gx1, -gx0, -gz1, gz1},
    {-gx0, gx0, gz0, gz1}, {-gx0, gx0, -gz1, -gz0},
  };
  for (const auto& hs : houses) {
    const double x0 = hs[0], x1 = hs[1], z0 = hs[2], z1 = hs[3];
    const bool longX = x1 - x0 > z1 - z0;
    // roland-garros.ts:222 — walls: each face a run of panes
    const double faces[4][6] = {
      {x0, z0, x1, z0, 0, -1}, {x1, z1, x0, z1, 0, 1}, {x0, z1, x0, z0, -1, 0}, {x1, z0, x1, z1, 1, 0},
    };
    for (const auto& fc : faces) {
      const double a[2] = {fc[0], fc[1]}, b[2] = {fc[2], fc[3]}, n[2] = {fc[4], fc[5]};
      const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
      const double m = jsMax(1, jsRound(L / 2.6));
      for (int k = 0; k < m; k++) {
        const double f0 = k / m;
        const double f1 = (k + 1) / m;
        const double pa[2] = {a[0] + (b[0] - a[0]) * f0 + n[0] * 0.02, a[1] + (b[1] - a[1]) * f0 + n[1] * 0.02};
        const double pb[2] = {a[0] + (b[0] - a[0]) * f1 + n[0] * 0.02, a[1] + (b[1] - a[1]) * f1 + n[1] * 0.02};
        const double leaf = 2.2 + 2.4 * std::fabs(jsSin(k * 1.7 + x0 * 0.3 + z0 * 0.2));
        quadN(out, {{V3{pa[0], g - 0.4, pa[1]}, V3{pb[0], g - 0.4, pb[1]}, V3{pb[0], g + leaf, pb[1]}, V3{pa[0], g + leaf, pa[1]}}}, V3{n[0], 0, n[1]}, PANE_LEAF, glass);
        quadN(out, {{V3{pa[0], g + leaf, pa[1]}, V3{pb[0], g + leaf, pb[1]}, V3{pb[0], g + H, pb[1]}, V3{pa[0], g + H, pa[1]}}}, V3{n[0], 0, n[1]}, PANE, glass);
        box(out, pa[0] + n[0] * 0.06, g + H / 2, pa[1] + n[1] * 0.06, n[0] == 0 ? 0.07 : 0.05, H / 2, n[0] == 0 ? 0.05 : 0.07, FRAME, 0);
      }
      box(out, (a[0] + b[0]) / 2 + n[0] * 0.08, g + H, (a[1] + b[1]) / 2 + n[1] * 0.08, n[0] == 0 ? L / 2 : 0.08, 0.12, n[0] == 0 ? 0.08 : L / 2, FRAME, 0);
    }
    // roland-garros.ts:246 — the roof: a low glass vault along the house's length, ribbed in white
    const int K6 = 6;
    const double span = longX ? z1 - z0 : x1 - x0;
    const double rise = jsMin(2.4, span * 0.18);
    auto arc = [&](double t) -> std::array<double, 2> { return {t * span, g + H + jsSin(t * M_PI) * rise}; };
    for (int k = 0; k < K6; k++) {
      const auto uy0 = arc((double)k / K6);
      const auto uy1 = arc((double)(k + 1) / K6);
      const double u0 = uy0[0], y0 = uy0[1], u1 = uy1[0], y1 = uy1[1];
      const std::array<V3, 4> p = longX
        ? std::array<V3, 4>{{V3{x0, y0, z0 + u0}, V3{x1, y0, z0 + u0}, V3{x1, y1, z0 + u1}, V3{x0, y1, z0 + u1}}}
        : std::array<V3, 4>{{V3{x0 + u0, y0, z0}, V3{x0 + u0, y0, z1}, V3{x0 + u1, y1, z1}, V3{x0 + u1, y1, z0}}};
      quadN(out, p, V3{0, 1, 0}, PANE, glass);
    }
    const double ribs = jsMax(2, jsRound((longX ? x1 - x0 : z1 - z0) / 4));
    for (int r = 0; r <= ribs; r++) {
      const double t = r / ribs;
      for (int k = 0; k < K6; k++) {
        const auto uy0 = arc((double)k / K6);
        const auto uy1 = arc((double)(k + 1) / K6);
        const double u0 = uy0[0], y0 = uy0[1], u1 = uy1[0], y1 = uy1[1];
        if (longX) {
          const double x = x0 + (x1 - x0) * t;
          strut(out, V3{x, y0 + 0.08, z0 + u0}, V3{x, y1 + 0.08, z0 + u1}, 0.12, 0.12, FRAME, 0, false);
        } else {
          const double z = z0 + (z1 - z0) * t;
          strut(out, V3{x0 + u0, y0 + 0.08, z}, V3{x0 + u1, y1 + 0.08, z}, 0.12, 0.12, FRAME, 0, false);
        }
      }
    }
  }
  // roland-garros.ts:278 — the garden-level walk round the top of the stands
  BandOpts ow; ow.segs = 64; ow.tag = conc;
  band(out, back, g + 7.3, Sup{gx0 + 0.1, gz0 + 0.1, 8}, g + 7.3, UP, K(CONC), ow);
}

namespace roland_garros_ts {
// roland-garros.ts:287 — the outside courts: each [x, z, bearing, half-length, half-width]
inline const double COURTS[15][5] = {
  {-265.5, 97.4, 21, 18.75, 9.25}, {-246.9, 90.2, 21, 18.75, 9.25}, {-204.4, 83.7, 21, 18.45, 9.25},
  {-156.6, 71.7, 21, 18.75, 9.3}, {-134.3, 63.2, 21, 18.75, 9.25}, {-104.2, 51.7, 21, 18.75, 9.3},
  {-89.2, 90.9, 21, 18.75, 9.3}, {17.3, 2.3, 21, 19.05, 9.35}, {35.5, 55.2, 21, 18.5, 9.3},
  {46.4, -8.8, 21, 19.05, 9.35}, {64.7, 43.9, 21, 18.5, 9.3}, {175.9, -62.7, 21, 17.5, 8.45},
  {199.4, -71.9, 21, 17.5, 8.45}, {234.2, -85.5, 21, 18.2, 9.05}, {258.0, -94.6, 21, 18.2, 9.05},
};
inline constexpr int COURT14 = 2;
// roland-garros.ts:303 — where COURTS' origin lies from the entry's own point
inline constexpr double ORIGIN_X = -110, ORIGIN_Z = 20;
}  // namespace roland_garros_ts

// roland-garros.ts:305 — rgCourts
inline void rgCourts(MeshBuilder& out, const Fit&) {
  using namespace roland_garros_ts;
  const size_t start = out.positions.size();
  for (const auto& ct : COURTS) {
    const double x = ct[0], z = ct[1], brg = ct[2], hx = ct[3], hz = ct[4];
    const double ang = ((90 - brg) * M_PI) / 180;
    const double c = jsCos(ang);
    const double s = jsSin(ang);
    auto P = [&](double u, double y, double v) -> V3 { return {x + u * c - v * s, y, z + u * s + v * c}; };
    quadN(out, {{P(-hx - 1, 0.1, -hz - 1), P(hx + 1, 0.1, -hz - 1), P(hx + 1, 0.1, hz + 1), P(-hx - 1, 0.1, hz + 1)}}, V3{0, 1, 0}, RG_GREEN);
    clayCourt(out, x, z, ang, 0.22, hx, hz);
    // roland-garros.ts:316 — the green windbreak on the fence along the two ends
    for (double e : {-1.0, 1.0}) {
      quadN(out, {{P(e * (hx + 0.9), 0, -hz - 0.9), P(e * (hx + 0.9), 0, hz + 0.9), P(e * (hx + 0.9), 3, hz + 0.9), P(e * (hx + 0.9), 3, -hz - 0.9)}}, V3{c * e, 0, s * e}, RG_GREEN);
      quadN(out, {{P(e * (hx + 0.95), 0, -hz - 0.9), P(e * (hx + 0.95), 0, hz + 0.9), P(e * (hx + 0.95), 3, hz + 0.9), P(e * (hx + 0.95), 3, -hz - 0.9)}}, V3{-c * e, 0, -s * e}, RG_GREEN);
    }
  }
  // roland-garros.ts:322 — the stand round courts 7 and 9
  const Ring outerR = {{15.3, 42.1}, {74.3, 19.4}, {88.4, 55.8}, {29.4, 78.6}};
  const std::vector<Ring> holes = {
    {{20.2, 41.2}, {33.5, 75.8}, {50.8, 69.1}, {37.6, 34.6}},
    {{49.4, 30.0}, {62.7, 64.5}, {80.1, 57.8}, {66.8, 23.3}},
  };
  auto wallRing = [&](const Ring& r, bool inward, const Rgb& col) {
    double a2 = 0;
    for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); a2 += r[i].x * r[j].z - r[j].x * r[i].z; }
    for (size_t i = 0; i < r.size(); i++) {
      const P2 p = r[i];
      const P2 q = r[(i + 1) % r.size()];
      const double ex = q.x - p.x;
      const double ez = q.z - p.z;
      const double l = jsOr1(jsHypot({ex, ez}));
      const double sgn = (a2 > 0 ? 1 : -1) * (inward ? -1 : 1);
      quadN(out, {{V3{p.x, 0, p.z}, V3{q.x, 0, q.z}, V3{q.x, 4.5, q.z}, V3{p.x, 4.5, p.z}}}, V3{(sgn * ez) / l, 0, (-sgn * ex) / l}, col);
    }
  };
  wallRing(outerR, false, CREAM_DK);
  for (const Ring& h : holes) wallRing(h, true, RG_GREEN);
  std::vector<Ring> capRings = {outerR};
  for (const Ring& h : holes) capRings.push_back(h);
  capPolygonWithHoles(out, capRings, 4.5, SEAT, 0);

  // roland-garros.ts:346 — Court 14's round stand
  const double x = COURTS[COURT14][0], z = COURTS[COURT14][1], brg = COURTS[COURT14][2], hx = COURTS[COURT14][3], hz = COURTS[COURT14][4];
  const double ang = ((90 - brg) * M_PI) / 180;
  const double c = jsCos(ang);
  const double s = jsSin(ang);
  const size_t mark = out.positions.size();
  const Sup inner = {hx + 1.2, hz + 1.2, 6};
  const Sup outerS = {28, 26, 2.2};
  BandOpts o48; o48.segs = 48;
  band(out, inner, 0, inner, 1.8, IN, K(RG_GREEN), o48);
  tier(out, inner, 1.8, outerS, 8, 6, 48);
  band(out, outerS, 0, outerS, 8.8, OUT, [&](int i, double) { return i % 2 ? CREAM : CREAM_DK; }, o48);
  band(out, outerS, 8.8, Sup{27.2, 25.2, 2.2}, 8.8, UP, K(CONC), o48);
  band(out, Sup{27.2, 25.2, 2.2}, 8, Sup{27.2, 25.2, 2.2}, 8.8, IN, K(RG_GREEN), o48);
  // roland-garros.ts:358 — (built round the origin; turned and moved onto the court)
  for (size_t i = mark; i < out.positions.size(); i += 3) {
    const double px = out.positions[i];
    const double pz = out.positions[i + 2];
    out.positions[i] = x + px * c - pz * s;
    out.positions[i + 2] = z + px * s + pz * c;
  }
  for (size_t i = mark; i < out.normals.size(); i += 3) {
    const double nx = out.normals[i];
    const double nz = out.normals[i + 2];
    out.normals[i] = nx * c - nz * s;
    out.normals[i + 2] = nx * s + nz * c;
  }
  // roland-garros.ts:366 — everything from COURTS' origin onto the entry's point
  for (size_t i = start; i < out.positions.size(); i += 3) {
    out.positions[i] += ORIGIN_X;
    out.positions[i + 2] += ORIGIN_Z;
  }
}

}  // namespace geo
