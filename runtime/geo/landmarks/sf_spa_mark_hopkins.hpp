// landmarks/sf/showpieces/mark-hopkins.ts — intercontinentalMarkHopkins (lmF1, for lmSPa's dispatch). Line by line; `// mark-hopkins.ts:N` tags.
// File helpers are called as (name)(args) so geo:: names found by argument-dependent lookup never compete.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <string>
#include <vector>
#include "sf_spa_common.hpp"
#include "kit.hpp"
#include "sf_lmt9_common.hpp"

namespace geo {
namespace spa {
namespace mh_ts {

constexpr double FIXED_ = 0;
constexpr double EMIT = 0.5;
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tterracotta() { return surfaceTag("terracotta"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tconcrete() { return surfaceTag("concrete"); }
inline double Tfoliage() { return surfaceTag("foliage"); }

// mark-hopkins.ts:38
inline const Rgb WALL{0.82, 0.73, 0.58};
inline const Rgb RUSTIC{0.74, 0.66, 0.53};
inline const Rgb JOINT{0.5, 0.45, 0.37};
inline const Rgb TRIM{0.88, 0.83, 0.72};
inline const Rgb SHADOW{0.55, 0.5, 0.42};
inline const Rgb GLASS{0.17, 0.19, 0.22};
inline const Rgb LOUNGE{0.26, 0.31, 0.36};
inline const Rgb DARK{0.11, 0.11, 0.12};
inline const Rgb ROOF{0.5, 0.49, 0.47};
inline const Rgb TILE{0.55, 0.3, 0.22};
inline const Rgb BACK{0.76, 0.71, 0.62};
inline const Rgb PAVING{0.54, 0.52, 0.49};
inline const Rgb HEDGE{0.18, 0.31, 0.16};
inline const Rgb TREE{0.2, 0.36, 0.18};
inline const Rgb BRONZE{0.2, 0.19, 0.16};
inline const Rgb LAMP{1, 0.86, 0.56};
inline const Rgb POLE{0.88, 0.88, 0.86};
inline const Rgb RED{0.72, 0.13, 0.15};
inline const Rgb WHITE{0.93, 0.92, 0.9};
inline const Rgb BLUE{0.13, 0.18, 0.42};
inline const std::array<Rgb, 3> FLAGS{{{0.72, 0.13, 0.15}, {0.14, 0.22, 0.52}, {0.93, 0.92, 0.9}}};

// mark-hopkins.ts:65
struct YT { double base, band, storey, first, wingCornice, wing, towerCornice, tower, porch, infill, strip, annex; };
inline const YT Y{9.6, 10.4, 3.22, 11.0, 55.0, 62.0, 73.2, 79.0, 17.2, 12.0, -3.0, 7.0};

using A2 = std::array<double, 2>;
// mark-hopkins.ts:83
inline const std::vector<A2>& OUTER() {
  static const std::vector<A2> r{
      {0.71, 19.17}, {30.8, 23.74}, {37.72, 24.79}, {40.47, 6.4}, {45.41, -25.76}, {47.24, -37.58}, {3.48, -44.2}, {3.34, -43.31},
      {-11.27, -45.52}, {-13.0, -34.31}, {-17.34, -6.18}, {-12.5, -5.44}, {-8.89, -0.43}, {-10.27, 0.49}, {-10.77, 1.21}, {-10.77, 2.28},
      {-10.96, 2.99}, {-10.81, 3.64}, {-10.16, 4.05}, {-9.22, 4.2}, {-8.26, 5.46}, {-8.44, 6.22}, {-8.29, 7.0}, {-7.44, 7.46},
      {-6.84, 7.38}, {-5.82, 8.79}, {-6.12, 9.61}, {-5.94, 10.33}, {-5.39, 10.75}, {-4.39, 10.84}, {-3.8, 11.37}, {-3.35, 11.37},
      {-1.36, 10.03}, {1.5, 14.01}};
  return r;
}

enum class Kind { tower, wing, infill, strip, annex };
struct PartDef { Kind kind; std::vector<A2> ring; };
// mark-hopkins.ts:93
inline const std::vector<PartDef>& PARTS() {
  static const std::vector<PartDef> r{
      {Kind::tower, {{1.5, 14.0}, {-12.5, -5.4}, {-12.2, -7.7}, {1.3, -17.1}, {3.8, -16.7}, {17.6, 2.6}, {17.2, 4.8}, {3.8, 14.4}}},
      {Kind::wing, {{-17.3, -6.2}, {-13.0, -34.3}, {6.0, -31.5}, {3.8, -16.7}, {1.3, -17.1}, {-12.2, -7.7}, {-12.5, -5.4}}},
      {Kind::wing, {{1.5, 14.0}, {3.8, 14.4}, {17.2, 4.8}, {17.6, 2.6}, {33.7, 5.25}, {30.8, 23.8}, {0.7, 19.2}}},
      {Kind::annex, {{33.7, 5.25}, {40.5, 6.4}, {37.7, 24.8}, {30.8, 23.8}}},
      {Kind::infill, {{6.1, -31.8}, {45.4, -25.8}, {40.5, 6.4}, {33.7, 5.25}, {17.6, 2.6}, {3.8, -16.7}, {6.0, -31.5}}},
      {Kind::strip, {{-11.3, -45.6}, {3.4, -43.8}, {47.2, -37.6}, {45.4, -25.8}, {6.1, -31.8}, {6.0, -31.5}, {-13.0, -34.3}}},
  };
  return r;
}
// mark-hopkins.ts:102
inline const A2 PORCH_A{-8.9, -0.4};
inline const A2 PORCH_B{-1.4, 10.0};
constexpr double PORCH_DEPTH = 3.4;
inline const A2 CORNER{-20.7, 15.9};
inline const A2 WING_W{-17.3, -6.2};
inline const A2 WING_N{0.7, 19.2};

struct BB { double cx, cz; };
// mark-hopkins.ts:113 register(fit)
inline std::function<P2(const A2&)> registerFit(const Fit& fit) {
  const bool hasRing = fit.ring && fit.ring->size() >= 3;
  auto bbox = [](const std::vector<P2>& pts) -> BB {
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const P2& p : pts) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
    return {(x0 + x1) / 2, (z0 + z1) / 2};
  };
  auto turn = [](double m, double a) {
    return [m, a](const A2& p) -> P2 {
      const double x = p[0], z = p[1] * m;
      return {x * jsCos(a) - z * jsSin(a), x * jsSin(a) + z * jsCos(a)};
    };
  };
  auto mapAll = [](const std::function<P2(const A2&)>& f) { std::vector<P2> v; for (const A2& p : OUTER()) v.push_back(f(p)); return v; };
  if (!hasRing) {
    std::vector<P2> o;
    for (const A2& p : OUTER()) o.push_back({p[0], p[1]});
    const BB b = bbox(o);
    return [b](const A2& p) -> P2 { return {p[0] - b.cx, p[1] - b.cz}; };
  }
  const Ring ring = *fit.ring;
  const BB rb = bbox(ring);
  auto score = [&](double m, double a) -> double {
    const std::vector<P2> pts = mapAll(turn(m, a));
    const BB b = bbox(pts);
    double s = 0;
    for (const P2& r : ring) {
      double d = INFINITY;
      for (const P2& q : pts) d = jsMin(d, jsHypot({q.x - b.cx + rb.cx - r.x, q.z - b.cz + rb.cz - r.z}));
      s += jsMin(d, 6);
    }
    return s;
  };
  double bm = 1, ba = 0, bs = INFINITY;
  for (double m : {1.0, -1.0}) {
    for (int k = 0; k < 360; k += 2) {
      const double a = (k * M_PI) / 180;
      const double s = score(m, a);
      if (s < bs) { bm = m; ba = a; bs = s; }
    }
  }
  for (double d = -2; d <= 2; d += 0.1) {
    const double a = ba + (d * M_PI) / 180;
    const double s = score(bm, a);
    if (s < bs) { ba = a; bs = s; }
  }
  const auto f = turn(bm, ba);
  const std::vector<P2> pts = mapAll(f);
  const BB b = bbox(pts);
  // mark-hopkins.ts:153 a last nudge
  double dx = rb.cx - b.cx, dz = rb.cz - b.cz;
  double sx = 0, sz = 0;
  int n = 0;
  for (const P2& r : ring) {
    const P2* bq = nullptr;
    double bd = 1.5;
    for (const P2& q : pts) { const double d = jsHypot({q.x + dx - r.x, q.z + dz - r.z}); if (d < bd) { bd = d; bq = &q; } }
    if (bq) { sx += r.x - bq->x - dx; sz += r.z - bq->z - dz; n++; }
  }
  if (n > 3) { dx += sx / n; dz += sz / n; }
  return [f, dx, dz](const A2& p) -> P2 { const P2 q = f(p); return {q.x + dx, q.z + dz}; };
}

// mark-hopkins.ts:170 an edge's frame (the file's own)
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  double L = jsHypot({b.x - a.x, b.z - a.z});
  if (!(L != 0) || std::isnan(L)) L = 1;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }
using common_ts::UV;

// mark-hopkins.ts:186
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = false) {
  auto Q = [&](double u, double o, double y) { return (P)(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// mark-hopkins.ts:197
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({(P)(f, u0, o, y0), (P)(f, u1, o, y0), (P)(f, u1, o, y1), (P)(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
// mark-hopkins.ts:202
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 4, double tag = FIXED_) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) (panel)(out, f, u - r, u + r, o, y0, spring, c, tag);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({(P)(f, u, o, spring), (P)(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), (P)(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), (P)(f, u, o, spring)},
             V3{f.nx, 0, f.nz}, UV, c, tag);
  }
}
// mark-hopkins.ts:215
inline void flagpole(MeshBuilder& out, const V3& a, const V3& b, const Fr& f, double w, double h, const Rgb& c, bool stars = false) {
  geo::beam(out, a, b, jsMax(0.04, w * 0.025), POLE);
  auto at = [&](double du, double dy) -> V3 { return {b[0] + f.tx * du, b[1] + dy, b[2] + f.tz * du}; };
  const std::array<V3, 4> q{at(0.1, -h - 0.2), at(w, -h - 0.2), at(w, -0.2), at(0.1, -0.2)};
  out.quad(q, V3{f.nx, 0, f.nz}, UV, c, FIXED_);
  out.quad({q[3], q[2], q[1], q[0]}, V3{-f.nx, 0, -f.nz}, UV, c, FIXED_);
  if (stars) {
    for (int k : {1, 3, 5}) {
      const double y0 = -0.2 - h + (h * k) / 7, y1 = y0 + h / 7;
      const std::array<V3, 4> s{at(0.1, y0), at(w, y0), at(w, y1), at(0.1, y1)};
      for (int d : {1, -1}) {
        std::array<V3, 4> q2;
        for (int j = 0; j < 4; j++) q2[j] = {s[j][0] + f.nx * 0.02 * d, s[j][1], s[j][2] + f.nz * 0.02 * d};
        if (d < 0) q2 = {q2[3], q2[2], q2[1], q2[0]};
        out.quad(q2, V3{f.nx * d, 0, f.nz * d}, UV, WHITE, FIXED_);
      }
    }
    const std::array<V3, 4> cq{at(0.1, -0.2 - h * 0.55), at(0.1 + w * 0.4, -0.2 - h * 0.55), at(0.1 + w * 0.4, -0.2), at(0.1, -0.2)};
    for (int d : {1, -1}) {
      std::array<V3, 4> q2;
      for (int j = 0; j < 4; j++) q2[j] = {cq[j][0] + f.nx * 0.04 * d, cq[j][1], cq[j][2] + f.nz * 0.04 * d};
      if (d < 0) q2 = {q2[3], q2[2], q2[1], q2[0]};
      out.quad(q2, V3{f.nx * d, 0, f.nz * d}, UV, BLUE, FIXED_);
    }
  }
}
// mark-hopkins.ts:242
inline bool inside(const P2& p, const std::vector<P2>& ring) {
  bool c = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2& a = ring[i];
    const P2& b = ring[j];
    if ((a.z > p.z) != (b.z > p.z) && p.x < ((b.x - a.x) * (p.z - a.z)) / (b.z - a.z) + a.x) c = !c;
  }
  return c;
}
inline double area(const std::vector<P2>& r) { double s = 0; for (size_t i = 0; i < r.size(); i++) { const P2& a = r[i]; const P2& b = r[(i + 1) % r.size()]; s += a.x * b.z - b.x * a.z; } return s / 2; }

struct Part { Kind kind; Ring ring; double top; };

// mark-hopkins.ts:259
inline void wall(MeshBuilder& out, const Fr& f, const Part& part, double yb, double g, bool front, const std::function<double(double)>& occl,
                 const std::function<double(const P2&)>& ground) {
  const double L = f.L;
  const double top = part.top;
  const bool tall = part.kind == Kind::tower || part.kind == Kind::wing;
  const Rgb col = tall ? WALL : BACK;
  (panel)(out, f, 0, L, 0, yb, top, col, Tterracotta());
  if (L < 1.5) return;
  if (tall && yb < g + Y.base) {
    (panel)(out, f, 0, L, 0.01, yb, g + Y.base, RUSTIC, Tgranite());
    if (front) for (double y = g + Y.base - 0.9; y > yb + 0.2; y -= 1.1) (panel)(out, f, 0, L, 0.03, y - 0.06, y + 0.06, JOINT);
    (slab)(out, f, -0.15, L + 0.15, -0.3, 0.3, g + Y.base, g + Y.band, TRIM, Tgranite());
    (slab)(out, f, -0.1, L + 0.1, -0.3, 0.18, g + Y.band + 6.1, g + Y.band + 6.4, TRIM, Tterracotta());
  }
  // mark-hopkins.ts:274 the bays
  const int n = (int)jsMax(1, jsRound((L - 1.6) / 3.1));
  const double step = (L - 1.6) / n;
  const double crownAt = part.kind == Kind::tower ? g + Y.towerCornice : part.kind == Kind::wing ? g + Y.wingCornice : top - 0.8;
  for (int i = 0; i < n; i++) {
    const double u = 0.8 + step * (i + 0.5);
    const double lo = jsMax(yb, occl(u));
    const double gy = ground((pt)(f, u, 1));
    const bool twin = part.kind == Kind::tower && n >= 4 && i > 0 && i < n - 1;
    for (double y = g + Y.first; y + 1.9 < crownAt - 0.3; y += Y.storey) {
      if (y < lo + 0.3) continue;
      if (front) (panel)(out, f, u - (twin ? 1.2 : 0.78), u + (twin ? 1.2 : 0.78), 0.03, y - 0.22, y + 2.05, TRIM);
      if (twin) { for (int s : {-1, 1}) (panel)(out, f, u + s * 0.55 - 0.42, u + s * 0.55 + 0.42, 0.05, y, y + 1.85, GLASS); }
      else (panel)(out, f, u - 0.56, u + 0.56, 0.05, y, y + 1.85, GLASS);
    }
    if (lo < g + Y.base - 2) {
      if (tall && front && gy < g + 1.5 && gy > g - 2.5) {
        (arch)(out, f, u, 0.04, jsMax(gy, g) + 1.0, 2.1, 7.2, SHADOW, 3);
        (arch)(out, f, u, 0.06, jsMax(gy, g) + 1.3, 1.5, 6.6, GLASS, 3);
      } else {
        for (double y : {g + 1.4, g + 5.6}) if (y > jsMax(lo, gy) + 0.5 && y + 2.1 < top - 0.4) (panel)(out, f, u - 0.56, u + 0.56, 0.05, y, y + 2.1, GLASS);
      }
    }
    for (double y = jsMin(g - 2.4, top - 2.6); y > jsMax(lo, gy) + 0.6; y -= Y.storey) (panel)(out, f, u - 0.56, u + 0.56, 0.05, y, y + 1.8, GLASS);
    if (part.kind == Kind::wing) {
      for (double y : {g + Y.wingCornice + 1.3, g + Y.wingCornice + 4.4}) (arch)(out, f, u, 0.05, y, 1.2, 2.2, GLASS, 2);
    } else if (part.kind == Kind::tower) {
      (arch)(out, f, u, 0.05, g + Y.towerCornice + 1.0, 1.5, 2.3, GLASS, 2);
      (arch)(out, f, u, 0.05, g + Y.tower - 3.9, 2.0, 3.4, LOUNGE, 3);
    }
  }
  if (!tall) {
    (slab)(out, f, -0.1, L + 0.1, -0.3, 0.15, top, top + 0.7, BACK, Tconcrete());
    return;
  }
  // mark-hopkins.ts:318
  if (front && L > 4) for (double u : {0.45, L - 0.45}) (slab)(out, f, u - 0.45, u + 0.45, 0, 0.22, jsMax(yb, g + Y.band), crownAt, TRIM, Tterracotta());
  (slab)(out, f, -0.4, L + 0.4, -0.3, 0.7, crownAt, crownAt + 0.7, TRIM, Tterracotta(), true);
  (panel)(out, f, -0.4, L + 0.4, 0.71, crownAt + 0.15, crownAt + 0.3, SHADOW);
  const double ph = part.kind == Kind::tower ? 2.2 : 1.6;
  (slab)(out, f, -0.3, L + 0.3, -0.3, 0.35, top - 0.4, top, TRIM, Tterracotta());
  (slab)(out, f, -0.2, L + 0.2, -0.25, 0.2, top, top + ph, col, Tterracotta());
  const int k = (int)jsMax(1, jsRound(L / 1.6));
  for (int i = 0; i < k; i++) {
    const double u = (L / k) * (i + 0.5);
    const double y = top + ph;
    out.quad({(P)(f, u - 0.42, 0.2, y), (P)(f, u + 0.42, 0.2, y), (P)(f, u, 0.2, y + 0.8), (P)(f, u, 0.2, y + 0.8)}, V3{f.nx, 0, f.nz}, UV, TRIM, FIXED_);
  }
}

// mark-hopkins.ts:341
inline void frontispiece(MeshBuilder& out, const Fr& f, double g) {
  const double L = f.L;
  const double D = PORCH_DEPTH;
  const double top = g + Y.porch;
  (slab)(out, f, 0, L, -0.5, D, -1, top, TRIM, Tgranite());
  Fr F = f;
  F.ox = f.ox + f.nx * D;
  F.oz = f.oz + f.nz * D;
  (panel)(out, F, 0, L, 0.01, -1, g + 8.4, RUSTIC, Tgranite());
  for (double y = g + 7.5; y > g; y -= 1.1) (panel)(out, F, 0, L, 0.03, y - 0.06, y + 0.06, JOINT);
  const double m = L / 2;
  for (int s : {-1, 0, 1}) {
    const double u = m + s * (L / 3.3);
    (arch)(out, F, u, 0.05, g, 3.3, 7.4, SHADOW, 5);
    (arch)(out, F, u, 0.07, g, 2.7, 6.9, DARK, 5);
    (slab)(out, F, u - 0.3, u + 0.3, 0, 0.25, g + 6.7, g + 7.6, TRIM, Tgranite());
  }
  (slab)(out, F, -0.2, L + 0.2, -0.2, 0.35, g + 8.4, g + 9.0, TRIM, Tgranite());
  (slab)(out, F, 1.4, L - 1.4, 0, 0.6, g + 9.0, g + 15.6, TRIM, Tterracotta());
  for (int s : {-1, 0, 1}) {
    const double u = m + s * (L / 3.3);
    for (double y : {g + 9.8, g + 12.9}) {
      (panel)(out, F, u - 1.0, u + 1.0, 0.62, y - 0.2, y + 2.4, SHADOW);
      for (double d : {-0.42, 0.42}) (panel)(out, F, u + d - 0.36, u + d + 0.36, 0.64, y, y + 2.2, GLASS);
    }
  }
  for (double u : {1.4, L - 1.4}) (slab)(out, F, u - 0.5, u + 0.5, 0, 0.8, g + 9.0, top, TRIM, Tterracotta());
  (slab)(out, F, -0.3, L + 0.3, -D, 0.9, top - 0.9, top - 0.3, TRIM, Tterracotta(), true);
  (slab)(out, F, -0.2, L + 0.2, 0.55, 0.85, top - 0.3, top + 0.9, TRIM, Tterracotta());
  for (double u = 0.4; u < L - 0.2; u += 0.5) (panel)(out, F, u - 0.08, u + 0.08, 0.86, top - 0.2, top + 0.7, SHADOW);
  geo::capPolygon(out, Ring{(pt)(f, L, 0), (pt)(f, L, D), (pt)(f, 0, D), (pt)(f, 0, 0)}, top - 0.3, ROOF, Tconcrete());
  (slab)(out, F, m - 5.8, m + 5.8, 0, 3.4, g + 4.6, g + 5.1, DARK, Tmetal(), true);
  for (int s : {-1, 1}) { const P2 p = (pt)(F, m + s * 5.4, 3.1); geo::prism(out, p.x, p.z, g - 1, g + 4.6, 0.09, 6, BRONZE, Tmetal()); }
  for (int i = 0; i < 3; i++) {
    const P2 p = (pt)(F, -3.2 - i * 1.7, 2.4);
    (flagpole)(out, V3{p.x, g - 0.5, p.z}, V3{p.x, g + 7.5, p.z}, F, 1.6, 1.0, FLAGS[i]);
  }
  (slab)(out, F, m - 6, m + 6, 0, 1.0, g - 1.5, g + 0.15, PAVING, Tgranite());
}

// mark-hopkins.ts:385
inline void gatePier(MeshBuilder& out, const P2& p, double y0) {
  geo::prism(out, p.x, p.z, y0 - 1, y0 + 4.2, 0.72, 4, RUSTIC, Tgranite(), 0.72);
  geo::prism(out, p.x, p.z, y0 + 4.2, y0 + 4.7, 0.95, 4, TRIM, Tgranite(), 0.85);
  geo::prism(out, p.x, p.z, y0 + 4.7, y0 + 5.6, 0.3, 6, LAMP, EMIT, 0.38);
  geo::prism(out, p.x, p.z, y0 + 5.6, y0 + 5.95, 0.45, 6, BRONZE, Tmetal(), 0.06);
}

// mark-hopkins.ts:394
inline void intercontinentalMarkHopkins(MeshBuilder& out, const Fit& fit) {
  const auto map = (registerFit)(fit);
  auto M = [&](const A2& p) -> P2 { return map(p); };
  const std::function<double(const P2&)> ground = [&](const P2& p) -> double {
    if (fit.groundAt) return fit.groundAt(p.x, p.z);
    return fit.grade ? *fit.grade : 0;
  };
  P2 pa = M(PORCH_A), pb = M(PORCH_B);
  {
    const Fr f0 = (frameOf)(pa, pb);
    const P2 c = M(CORNER);
    if ((c.x - pa.x) * f0.nx + (c.z - pa.z) * f0.nz < 0) std::swap(pa, pb);
  }
  const Fr PF = (frameOf)(pa, pb);
  const double g = jsMax(0, ground((pt)(PF, PF.L / 2, PORCH_DEPTH + 4)));

  auto topOf = [&](Kind k) -> double {
    switch (k) {
      case Kind::tower: return g + Y.tower;
      case Kind::wing: return g + Y.wing;
      case Kind::infill: return jsMax(4, g + Y.infill);
      case Kind::strip: return jsMax(4, g + Y.strip);
      default: return jsMax(4, g + Y.annex);
    }
  };
  std::vector<Part> parts;
  for (const PartDef& p : PARTS()) {
    Ring ring;
    for (const A2& q : p.ring) ring.push_back(M(q));
    if ((area)(ring) < 0) ring = Ring(ring.rbegin(), ring.rend());
    parts.push_back({p.kind, ring, topOf(p.kind)});
  }
  const Ring porch{(pt)(PF, 0, 0), (pt)(PF, 0, PORCH_DEPTH), (pt)(PF, PF.L, PORCH_DEPTH), (pt)(PF, PF.L, 0)};
  const P2 fwd{PF.nx, PF.nz};
  auto against = [&](const P2& q, const Part* self) -> double {
    double t = -1;
    for (const Part& o : parts) if (&o != self && (inside)(q, o.ring)) t = jsMax(t, o.top);
    if (self->kind == Kind::tower && (inside)(q, porch)) t = jsMax(t, g + Y.porch);
    return t;
  };

  // mark-hopkins.ts:427
  for (const Part& part : parts) {
    const Ring& r = part.ring;
    for (size_t i = 0; i < r.size(); i++) {
      const Fr f = (frameOf)(r[i], r[(i + 1) % r.size()]);
      if (f.L < 0.3) continue;
      double yb = INFINITY;
      for (double t : {0.1, 0.3, 0.5, 0.7, 0.9}) yb = jsMin(yb, against((pt)(f, f.L * t, 0.5), &part));
      yb = jsMax(-1, yb);
      if (yb >= part.top - 0.1) continue;
      const bool front = f.nx * fwd.x + f.nz * fwd.z > -0.25;
      const std::function<double(double)> occl = [&, f, yb](double u) -> double { return jsMax(yb, against((pt)(f, u, 0.5), &part)); };
      (wall)(out, f, part, yb, g, front, occl, ground);
    }
    if (part.kind == Kind::annex) {
      geo::lmt9::stripRoof(out, r, part.top + 0.7, 3.2, TILE, "tile");
    } else geo::capPolygon(out, r, part.top - 0.05, ROOF, Tconcrete());
  }

  const Part& tower = parts[0];
  const Ring& tr = tower.ring;
  const double yt = tower.top;
  // mark-hopkins.ts:452
  for (size_t i = 0; i < tr.size(); i++) {
    const P2& a = tr[i];
    const P2& b = tr[(i + 1) % tr.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 4) {
      const P2 c{(a.x + b.x) / 2, (a.z + b.z) / 2};
      geo::prism(out, c.x, c.z, yt - 0.4, yt + 3.4, 0.85, 8, WALL, Tterracotta());
      geo::prism(out, c.x, c.z, yt + 3.4, yt + 3.8, 1.0, 8, TRIM, Tterracotta());
      geo::prism(out, c.x, c.z, yt + 3.8, yt + 6.0, 0.85, 8, TRIM, Tterracotta(), 0.05);
    }
  }
  for (size_t i = 0; i < tr.size(); i++) {
    const Fr f = (frameOf)(tr[i], tr[(i + 1) % tr.size()]);
    if (f.L < 12) continue;
    for (double t : {1.0 / 3, 2.0 / 3}) { const P2 p = (pt)(f, f.L * t, 0); geo::pinnacle(out, p.x, p.z, yt + 2.2, 3.4, 0.7, TRIM); }
  }
  double cx = 0, cz = 0;
  for (const P2& p : tr) { cx += p.x; cz += p.z; }
  cx /= tr.size();
  cz /= tr.size();
  const Fr along{cx, cz, PF.tx, PF.tz, PF.nx, PF.nz, 1};
  (slab)(out, along, -5, 5, -4, 2.5, yt, yt + 4.2, WALL, Tterracotta());
  (slab)(out, along, -5.3, 5.3, -4.3, 2.8, yt + 4.2, yt + 4.7, TRIM, Tterracotta());
  for (double u : {-2.5, 0.0, 2.5}) (arch)(out, along, u, 2.51, yt + 0.8, 1.2, 2.6, GLASS, 2);
  (flagpole)(out, V3{cx, yt + 4.7, cz}, V3{cx, yt + 18, cz}, along, 4.2, 2.6, RED, true);

  // mark-hopkins.ts:480
  for (const Part* w : {&parts[1], &parts[2]}) {
    const size_t wn = w->ring.size();
    for (size_t i = 0; i < wn; i++) {
      const P2& a = w->ring[(i + wn - 1) % wn];
      const P2& p = w->ring[i];
      const P2& b = w->ring[(i + 1) % wn];
      const double cr = (p.x - a.x) * (b.z - p.z) - (p.z - a.z) * (b.x - p.x);
      if (cr <= 0 || (inside)(P2{p.x + (p.x - cx) * 0.02, p.z + (p.z - cz) * 0.02}, tr)) continue;
      bool near = false;
      for (const P2& q : tr) if (jsHypot({q.x - p.x, q.z - p.z}) < 3) near = true;
      if (near) continue;
      geo::pinnacle(out, p.x, p.z, w->top + 1.6, 3.0, 0.8, TRIM);
    }
  }

  // mark-hopkins.ts:495
  (frontispiece)(out, PF, g);
  const P2 ww = M(WING_W), wn = M(WING_N), corner = M(CORNER);
  auto inset = [](const P2& p, const P2& toward, double d) -> P2 {
    const double L = jsOr1(jsHypot({toward.x - p.x, toward.z - p.z}));
    return {p.x + ((toward.x - p.x) * d) / L, p.z + ((toward.z - p.z) * d) / L};
  };
  const P2 fc{(ww.x + wn.x + corner.x + pa.x + pb.x) / 5, (ww.z + wn.z + corner.z + pa.z + pb.z) / 5};
  Ring court{M({-12.5, -5.4}), M({1.5, 14.0}), inset(wn, fc, 1.5), inset(corner, fc, 3.0), inset(ww, fc, 1.5)};
  if ((area)(court) < 0) court = Ring(court.rbegin(), court.rend());
  geo::capPolygon(out, court, g + 0.06, PAVING, Tgranite());
  for (const P2& at : {(pt)(PF, -1.6, PORCH_DEPTH + 1.6), (pt)(PF, PF.L + 1.6, PORCH_DEPTH + 1.6), inset(ww, fc, 3.2), inset(wn, fc, 3.2)}) (gatePier)(out, at, g);
  const Fr bedF = (frameOf)(ww, wn);
  for (double t : {0.1, 0.9}) {
    const P2 c = inset((pt)(bedF, bedF.L * t, 0), fc, 4.5);
    Fr bf = bedF;
    bf.ox = c.x;
    bf.oz = c.z;
    (slab)(out, bf, -2.4, 2.4, -1.2, 1.2, g - 0.5, g + 0.7, HEDGE, Tfoliage());
    geo::prism(out, c.x, c.z, g + 0.7, g + 2.4, 0.18, 5, BRONZE, FIXED_);
    geo::prism(out, c.x, c.z, g + 2.4, g + 6.4, 1.8, 7, TREE, Tfoliage(), 0.6);
  }
}

}  // namespace mh_ts

inline bool hasMarkHopkins(const std::string& k) { return k == "intercontinentalMarkHopkins"; }
inline bool buildMarkHopkins(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "intercontinentalMarkHopkins") { mh_ts::intercontinentalMarkHopkins(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
