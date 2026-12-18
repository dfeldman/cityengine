// lmT10: sf/districts/venues.ts (oraclePark, chaseCenter). Line-by-line; `// venues.ts:N` tags.
// sign() / signText() are documented no-ops (signage side channel): the GIANTS lettering and the CHASE CENTER sign are left as comments.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt10 {
namespace venues_ts {

inline const Rgb BRICK{0.55, 0.36, 0.29};
inline const Rgb STONE{0.80, 0.77, 0.71};
inline const Rgb STEEL{0.62, 0.64, 0.66};
inline const Rgb SEAT{0.10, 0.22, 0.15};
inline const Rgb DECK{0.55, 0.55, 0.53};
inline const Rgb GRASS{0.31, 0.50, 0.24};
inline const Rgb GRASS_2{0.36, 0.55, 0.27};
inline const Rgb DIRT{0.56, 0.40, 0.29};
inline const Rgb WALL_GREEN{0.08, 0.22, 0.16};
inline const Rgb WARN{0.52, 0.36, 0.26};
inline const Rgb BRICK_LT{0.61, 0.42, 0.33};
inline double T_BRICK() { return surfaceTag("brick"); }
inline double T_CONC() { return surfaceTag("concrete"); }
inline double T_METAL() { return surfaceTag("metal"); }
inline double T_GLASS() { return surfaceTag("glass"); }

inline const double SURVEY[][2] = {  // venues.ts:60
  {18.7, 133.0}, {4.5, 118.7}, {-40.1, 74.0}, {-80.2, 33.9}, {-129.6, -16.9}, {-119.5, -25.9}, {-123.0, -44.6},
  {-147.8, -80.0}, {-113.9, -113.5}, {-99.0, -115.5}, {-83.8, -118.2}, {-60.9, -133.0}, {-33.6, -119.3},
  {23.7, -95.8}, {134.8, -41.0}, {132.7, -12.1}, {140.8, -6.7}, {147.8, 5.6}, {98.2, 56.1}, {57.2, 96.5}, {27.9, 124.1},
};
inline const double HP[2] = {-38, -20};
inline constexpr double FX = 0.997;
inline constexpr double FZ = 0.076;

struct Moments { double a, cx, cz; };
// venues.ts:100
inline Moments moments(const Ring& ring) {
  double a = 0, cx = 0, cz = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 p = ring[i];
    const P2 q = ring[(i + 1) % ring.size()];
    const double w = p.x * q.z - q.x * p.z;
    a += w;
    cx += (p.x + q.x) * w;
    cz += (p.z + q.z) * w;
  }
  if (std::fabs(a) < 1e-6) return {1, 0, 0};
  return {std::fabs(a / 2), cx / (3 * a), cz / (3 * a)};
}
// venues.ts:118
inline std::vector<double> support(const Ring& ring, const Moments& c, int n) {
  std::vector<double> h((size_t)n, -INFINITY);
  for (int k = 0; k < n; k++) {
    const double a = ((double)k / n) * M_PI * 2;
    const double dx = jsCos(a);
    const double dz = jsSin(a);
    for (const P2& p : ring) h[k] = jsMax(h[k], (p.x - c.cx) * dx + (p.z - c.cz) * dz);
  }
  return h;
}

inline const double FENCE[][2] = {{-58, 76}, {-45, 90}, {-30, 112}, {-18, 122}, {-5, 119}, {10, 117}, {25, 112}, {40, 102}, {58, 88}};
inline constexpr int NFENCE = 9;
// venues.ts:140
inline double lerpAt(double t) {
  if (t <= FENCE[0][0]) return FENCE[0][1];
  for (int i = 1; i < NFENCE; i++) {
    if (t <= FENCE[i][0]) {
      const double a = FENCE[i - 1][0], va = FENCE[i - 1][1];
      const double b = FENCE[i][0], vb = FENCE[i][1];
      return va + ((vb - va) * (t - a)) / (b - a);
    }
  }
  return FENCE[NFENCE - 1][1];
}
// venues.ts:148
inline std::array<double, 2> dirAt(double deg) {
  const double a = (deg * M_PI) / 180;
  return {FX * jsCos(a) - FZ * jsSin(a), FX * jsSin(a) + FZ * jsCos(a)};
}
// venues.ts:153
inline double rayHit(const Ring& ring, const P2& c, double dx, double dz) {
  double best = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double ex = b.x - a.x;
    const double ez = b.z - a.z;
    const double den = dx * ez - dz * ex;
    if (std::fabs(den) < 1e-9) continue;
    const double t = ((a.x - c.x) * ez - (a.z - c.z) * ex) / den;
    const double s = ((a.x - c.x) * dz - (a.z - c.z) * dx) / den;
    if (t > 1 && s >= 0 && s <= 1) best = jsMin(best, t);
  }
  return std::isfinite(best) ? best : 100;
}

struct RibPt { double qx, qz, tx, tz, ix, iz, h, b, s; };

inline double jsAcosClamped(double v) { return jsAcos(jsMax(-1, jsMin(1, v))); }

// venues.ts:178
inline void oraclePark(MeshBuilder& out, const Fit& fit) {
  Ring surveyRing;
  for (const auto& p : SURVEY) surveyRing.push_back({p[0], p[1]});
  const Ring ring = fit.ring && fit.ring->size() >= 6 ? *fit.ring : surveyRing;
  const Moments ms = moments(surveyRing);
  const Moments mr = moments(ring);
  const double scale = std::sqrt(mr.a / ms.a);
  const int N_SUP = 360;
  std::vector<double> hs = support(surveyRing, ms, N_SUP);
  for (double& v : hs) v = v * scale;
  const std::vector<double> hr = support(ring, mr, N_SUP);
  double turn = 0;
  double bestErr = INFINITY;
  for (int k = 0; k < N_SUP; k++) {
    double err = 0;
    for (int i = 0; i < N_SUP; i++) { const double d = hr[(i + k) % N_SUP] - hs[i]; err += d * d; }
    if (err < bestErr) { bestErr = err; turn = ((double)k / N_SUP) * M_PI * 2; }
  }
  const double ct = jsCos(turn);
  const double st = jsSin(turn);
  auto at = [&](double sx, double sz) -> P2 {
    return {mr.cx + scale * ((sx - ms.cx) * ct - (sz - ms.cz) * st), mr.cz + scale * ((sx - ms.cx) * st + (sz - ms.cz) * ct)};
  };
  auto dirT = [&](double dx, double dz) -> std::array<double, 2> { return {dx * ct - dz * st, dx * st + dz * ct}; };
  const auto fxz = dirT(FX, FZ);
  const double fx = fxz[0], fz = fxz[1];
  const P2 coveMid = at(79.25, -68.4);
  const P2 home = at(HP[0], HP[1]);
  const P2 C = at(HP[0] + FX * 62, HP[1] + FZ * 62);

  Ring field;
  for (double d = -58; d <= 58; d += 4) {
    const auto du = dirAt(d);
    const double r = lerpAt(d);
    field.push_back(at(HP[0] + du[0] * r, HP[1] + du[1] * r));
  }
  for (double d = 58; d <= 302; d += 16) {
    const auto du = dirAt(d);
    field.push_back(at(HP[0] + du[0] * 21, HP[1] + du[1] * 21));
  }

  const double cvL = jsOr1(jsHypot({coveMid.x - C.x, coveMid.z - C.z}));
  const double cvx = (coveMid.x - C.x) / cvL;
  const double cvz = (coveMid.z - C.z) / cvL;
  const int N = 64;
  auto lift = [&](double beta) -> double { return 11 + 33 * std::pow((1 + jsCos(beta)) / 2, 1.2); };
  std::vector<RibPt> R;
  for (int i = 0; i <= N; i++) {
    const double a = ((double)i / N) * M_PI * 2;
    const double dx = jsCos(a);
    const double dz = jsSin(a);
    const double beta = jsAcosClamped(-(dx * fx + dz * fz));
    const double h = lift(beta);
    const double deep = 24 + 260 * std::pow((1 + jsCos(beta)) / 2, 4);
    const double rf = rayHit(field, C, dx, dz);
    const double ro = jsMin(rayHit(ring, C, dx, dz) - 1.2, rf + deep);
    const double ri = jsMax(6, jsMin(ro - 6, rf));
    const double rt = jsMin(ro - 5, ri + 7 + (h - 11) * 1.45);
    R.push_back({C.x + dx * ro, C.z + dz * ro, C.x + dx * rt, C.z + dz * rt, C.x + dx * ri, C.z + dz * ri, h, beta, (dx * cvx + dz * cvz)});
  }

  for (int i = 0; i < N; i++) {
    const RibPt p = R[i];
    const RibPt q = R[i + 1];
    const V3 n{(p.qx + q.qx) / 2 - C.x, 0.1, (p.qz + q.qz) / 2 - C.z};
    auto y = [&](const RibPt& k) -> double { return jsMin(12.5, k.h - 1); };
    const bool cove = p.s > 0.55 && q.s > 0.55;
    const bool city = jsCos(p.b) > -0.25;
    const double baseTop = cove ? 7.4 : y(p);
    const double baseTopQ = cove ? 7.4 : y(q);
    out.quad({{{p.qx, 0, p.qz}, {q.qx, 0, q.qz}, {q.qx, baseTopQ, q.qz}, {p.qx, baseTop, p.qz}}}, n, UVQ, cove ? WALL_GREEN : BRICK, cove ? T_METAL() : T_BRICK());
    out.quad({{{p.qx, baseTop, p.qz}, {q.qx, baseTopQ, q.qz}, {q.qx, q.h, q.qz}, {p.qx, p.h, p.qz}}}, n, UVQ,
             (city || cove) ? (i % 2 == 0 ? BRICK : BRICK_LT) : (i % 2 == 0 ? STONE : DECK), (city || cove) ? T_BRICK() : T_CONC());
    out.quad({{{p.qx, p.h, p.qz}, {q.qx, q.h, q.qz}, {q.tx, q.h, q.tz}, {p.tx, p.h, p.tz}}}, {0, 1, 0}, UVQ, DECK, T_CONC());
    out.quad({{{p.qx, p.h, p.qz}, {q.qx, q.h, q.qz}, {q.qx, q.h + 1.1, q.qz}, {p.qx, p.h + 1.1, p.qz}}}, n, UVQ, STONE, T_CONC());

    if (p.h > 30 && q.h > 30) {
      auto on = [&](const RibPt& k, double t) -> std::array<double, 2> { return {k.tx + (k.qx - k.tx) * t, k.tz + (k.qz - k.tz) * t}; };
      const auto i0 = on(p, 0.12);
      const auto i1 = on(q, 0.12);
      const auto o0 = on(p, 0.9);
      const auto o1 = on(q, 0.9);
      const double top0 = p.h + 8;
      const double top1 = q.h + 8;
      out.quad({{{i0[0], p.h, i0[1]}, {i1[0], q.h, i1[1]}, {i1[0], top1, i1[1]}, {i0[0], top0, i0[1]}}}, {C.x - i0[0], 0, C.z - i0[1]}, UVQ, {0.24, 0.28, 0.33}, T_GLASS());
      out.quad({{{o0[0], p.h, o0[1]}, {o1[0], q.h, o1[1]}, {o1[0], top1, o1[1]}, {o0[0], top0, o0[1]}}}, n, UVQ, STONE, T_CONC());
      out.quad({{{i0[0], top0, i0[1]}, {i1[0], top1, i1[1]}, {o1[0], top1, o1[1]}, {o0[0], top0, o0[1]}}}, {0, 1, 0}, UVQ, DECK, T_METAL());
    }

    const int decks = 3;
    auto P = [&](const RibPt& k0, double t) -> std::array<double, 2> { return {k0.ix + (k0.tx - k0.ix) * t, k0.iz + (k0.tz - k0.iz) * t}; };
    for (int k = 0; k < decks; k++) {
      const double t0 = (double)k / decks;
      const double t1 = (double)(k + 1) / decks;
      const double y0 = 2.2 + (p.h - 2.2) * t0;
      const double y1 = 2.2 + (p.h - 2.2) * t1;
      const double z0 = 2.2 + (q.h - 2.2) * t0;
      const double z1 = 2.2 + (q.h - 2.2) * t1;
      const auto A = P(p, t0);
      const auto B = P(p, t1);
      const auto E = P(q, t0);
      const auto G = P(q, t1);
      out.quad({{{A[0], y0, A[1]}, {E[0], z0, E[1]}, {G[0], z1, G[1]}, {B[0], y1, B[1]}}}, {C.x - (A[0] + B[0]) / 2, 6, C.z - (A[1] + B[1]) / 2}, UVQ, SEAT, T_CONC());
      if (k > 0) {
        out.quad({{{A[0], y0 - (p.h - 2.2) / decks * 0.55, A[1]}, {E[0], z0 - (q.h - 2.2) / decks * 0.55, E[1]}, {E[0], z0, E[1]}, {A[0], y0, A[1]}}}, {C.x - A[0], 0, C.z - A[1]}, UVQ, DECK, T_CONC());
      }
    }
  }

  capPolygon(out, field, 0.35, GRASS, T_CONC());
  for (size_t i = 0; i < field.size(); i++) {
    const P2 a = field[i];
    const P2 b = field[(i + 1) % field.size()];
    const P2 ia{home.x + (a.x - home.x) * 0.955, home.z + (a.z - home.z) * 0.955};
    const P2 ib{home.x + (b.x - home.x) * 0.955, home.z + (b.z - home.z) * 0.955};
    out.quad({{{a.x, 0.4, a.z}, {b.x, 0.4, b.z}, {ib.x, 0.4, ib.z}, {ia.x, 0.4, ia.z}}}, {0, 1, 0}, UVQ, WARN, T_CONC());
  }
  auto fan = [&](double r0, double r1, double a0, double a1, double step) -> Ring {
    Ring pts;
    for (double d = a0; d <= a1; d += step) { const auto du = dirAt(d); pts.push_back(at(HP[0] + du[0] * r1, HP[1] + du[1] * r1)); }
    for (double d = a1; d >= a0; d -= step) { const auto du = dirAt(d); pts.push_back(at(HP[0] + du[0] * r0, HP[1] + du[1] * r0)); }
    return pts;
  };
  capPolygon(out, fan(0, 48, -47, 47, 6), 0.42, DIRT, T_CONC());
  capPolygon(out, fan(7, 42, -40, 40, 6), 0.46, GRASS_2, T_CONC());
  const P2 mound = at(HP[0] + FX * 18.4, HP[1] + FZ * 18.4);
  prism(out, mound.x, mound.z, 0.42, 0.72, 2.7, 10, DIRT, T_CONC());

  for (double d = -58; d < 58; d += 4) {
    const auto uv0 = dirAt(d);
    const auto uv1 = dirAt(d + 4);
    const double r0 = lerpAt(d);
    const double r1 = lerpAt(d + 4);
    const P2 a = at(HP[0] + uv0[0] * r0, HP[1] + uv0[1] * r0);
    const P2 b = at(HP[0] + uv1[0] * r1, HP[1] + uv1[1] * r1);
    const bool tall = d < -6 && d > -54;
    const double h = tall ? 7.4 : 2.6;
    out.quad({{{a.x, 0.4, a.z}, {b.x, 0.4, b.z}, {b.x, h, b.z}, {a.x, h, a.z}}}, {home.x - a.x, 0, home.z - a.z}, UVQ, WALL_GREEN, T_METAL());
    out.quad({{{a.x, h, a.z}, {b.x, h, b.z}, {b.x, h + 0.18, b.z}, {a.x, h + 0.18, a.z}}}, {0, 1, 0}, UVQ, {0.9, 0.88, 0.84}, 0);
  }
  for (double d : {-45.0, 45.0}) {
    const auto du = dirAt(d);
    const double r = lerpAt(d);
    const P2 p = at(HP[0] + du[0] * r, HP[1] + du[1] * r);
    box(out, p.x, 12, p.z, 0.3, 12, 0.3, {0.92, 0.42, 0.10}, T_METAL());
  }

  auto rimAt = [&](const P2& q) -> double {
    const double L = jsOr1(jsHypot({q.x - C.x, q.z - C.z}));
    const double beta = jsAcosClamped(-(((q.x - C.x) / L) * fx + ((q.z - C.z) / L) * fz));
    return lift(beta);
  };
  const P2 sb = at(HP[0] + dirAt(16)[0] * 126, HP[1] + dirAt(16)[1] * 126);
  const double sbh = jsAtan2(home.x - sb.x, home.z - sb.z);
  const double sby = rimAt(sb) + 5.5;
  boxAlong(out, sb.x, sby, sb.z, 23, 5.5, 0.9, sbh, {0.08, 0.09, 0.11}, T_METAL());
  boxAlong(out, sb.x, sby, sb.z, 22, 4.8, 1.2, sbh, {0.10, 0.14, 0.18}, EMIT);
  const P2 glove = at(100, 40);
  const double gy = rimAt(glove);
  box(out, glove.x, gy + 3.2, glove.z, 3.6, 3.2, 2.2, {0.42, 0.30, 0.22}, T_CONC());
  box(out, glove.x, gy + 7.0, glove.z, 3.2, 1.2, 1.6, {0.42, 0.30, 0.22}, T_CONC());
  const P2 coke = at(92, 52);
  const double cy = rimAt(coke);
  prism(out, coke.x, coke.z, cy, cy + 12, 2.2, 10, {0.66, 0.10, 0.12}, T_METAL(), 1.1);
  prism(out, coke.x, coke.z, cy + 12, cy + 15, 1.1, 10, {0.66, 0.10, 0.12}, T_METAL(), 0.9);

  for (double d : {-40.0, -14.0, 14.0, 40.0, 72.0, -72.0}) {
    const double a = ((d + 180) * M_PI) / 180;
    const double dx = fx * jsCos(a) - fz * jsSin(a);
    const double dz = fx * jsSin(a) + fz * jsCos(a);
    const double r = rayHit(ring, C, dx, dz) - 6;
    const double x = C.x + dx * r;
    const double z = C.z + dz * r;
    const double beta = jsAcosClamped(-(dx * fx + dz * fz));
    const double y = lift(beta);
    for (double k : {-1.0, 1.0}) box(out, x + dz * k * 3, y + 7, z - dx * k * 3, 0.35, 7, 0.35, STEEL, T_METAL());
    box(out, x, y + 13.6, z, 4.2, 0.9, 1.2, {0.86, 0.87, 0.88}, EMIT);
  }

  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt g = edgeAt(ring, (int)i);
    if (g.L < 26) continue;
    if ((g.nx * fx + g.nz * fz) > -0.25) continue;
    TowerFace tf; tf.kind = FaceKind::punched; tf.arched = true; tf.wall = BRICK; tf.glass = Rgb{0.13, 0.13, 0.15};
    tf.pitch = 9.5; tf.floor = 12.4; tf.solid = 0.28; tf.material = "brick";
    faceOn(out, ring, (int)i, 0, 12.4, tf, -0.5);
  }

  const P2 gate = at(HP[0] - FX * 60, HP[1] - FZ * 60);
  prism(out, gate.x, gate.z, 0, 21, 10, 12, BRICK, T_BRICK());
  prism(out, gate.x, gate.z, 21, 23.6, 11, 12, STONE, T_CONC(), 10.4);
  prism(out, gate.x, gate.z, 0.2, 9, 7.6, 12, {0.14, 0.15, 0.17}, T_GLASS());
  {  // venues.ts:450
    const auto oxz = dirT(-FX, -FZ);
    const double ox = oxz[0], oz = oxz[1];
    SignTextOpts sto; sto.lit = true; sto.heading = jsAtan2(ox, oz);
    signText(out, "GIANTS", gate.x + ox * 10.8, 25.8, gate.z + oz * 10.8, 2.4, Rgb{0.92, 0.45, 0.12}, sto);
  }
}

// venues.ts:445
inline Ring ellipse(double hx, double hz, int n = 40) {
  Ring pts;
  for (int i = 0; i < n; i++) {
    const double t = ((double)i / n) * M_PI * 2;
    pts.push_back({jsCos(t) * hx, jsSin(t) * hz});
  }
  return pts;
}

// venues.ts:455
inline void chaseCenter(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(30, fit.hx);
  const double hz = jsMax(30, fit.hz);
  const Rgb SKIN{0.80, 0.81, 0.82};
  const Rgb GLASS{0.42, 0.55, 0.62};
  const Rgb DARK{0.20, 0.24, 0.28};
  capPolygon(out, ellipse(hx * 1.2, hz * 1.18, 28), 0.12, {0.74, 0.73, 0.70}, T_CONC());
  capPolygon(out, ellipse(hx * 1.02, hz * 1.02, 32), 0.3, {0.66, 0.65, 0.63}, T_CONC());
  {
    TowerFace f; f.kind = FaceKind::curtain; f.wall = DARK; f.glass = Rgb{0.16, 0.19, 0.23}; f.pitch = 5; f.floor = 6.5; f.solid = 0.14; f.material = "glass";
    faceBand(out, ellipse(hx, hz), 0, 6.5, f);
  }
  {
    TowerFace f; f.kind = FaceKind::bands; f.wall = SKIN; f.glass = GLASS; f.pitch = 3.2; f.floor = 5.8; f.solid = 0.66; f.material = "metal";
    faceBand(out, ellipse(hx * 1.008, hz * 1.008), 6.5, 30, f);
  }
  {
    TowerFace f; f.kind = FaceKind::fins; f.wall = SKIN; f.glass = Rgb{0.66, 0.67, 0.68}; f.pitch = 3.2; f.solid = 0.72; f.depth = 0.4; f.material = "metal";
    faceBand(out, ellipse(hx * 1.028, hz * 1.026), 30, 36, f);
  }
  {
    TowerFace f; f.kind = FaceKind::blank; f.wall = {0.58, 0.59, 0.60}; f.material = "metal";
    faceBand(out, ellipse(hx * 1.032, hz * 1.03), 36, 37.4, f);
  }
  const double lids[3][2] = {{1.0, 37.4}, {0.72, 39.2}, {0.36, 40.2}};
  for (int k = 0; k < 2; k++) {
    const double f0 = lids[k][0], y0 = lids[k][1];
    const double f1 = lids[k + 1][0], y1 = lids[k + 1][1];
    const Ring r0 = ellipse(hx * f0, hz * f0, 32);
    const Ring r1 = ellipse(hx * f1, hz * f1, 32);
    for (size_t i = 0; i < r0.size(); i++) {
      const size_t j = (i + 1) % r0.size();
      out.quad({{{r0[i].x, y0, r0[i].z}, {r0[j].x, y0, r0[j].z}, {r1[j].x, y1, r1[j].z}, {r1[i].x, y1, r1[i].z}}}, {r0[i].x, 8, r0[i].z}, UVQ, {0.70, 0.71, 0.72}, T_METAL());
    }
  }
  capPolygon(out, ellipse(hx * 0.36, hz * 0.36, 32), 40.2, {0.70, 0.71, 0.72}, T_METAL());
  const double lumps[3][2] = {{-0.3, 0.2}, {0.22, -0.15}, {0.05, 0.4}};
  for (const auto& l : lumps) box(out, hx * l[0], 40.0, hz * l[1], 8, 1.8, 6, {0.64, 0.65, 0.66}, T_METAL());
  box(out, 0, 9.0, hz * 1.05, 22, 0.5, hz * 0.1, SKIN, T_METAL());
  for (double k : {-1.0, 1.0}) box(out, k * 18, 4.6, hz * 1.13, 0.5, 4.6, 0.5, STEEL, T_METAL());
  box(out, 0, 4.2, hz * 1.0, 20, 4.2, 0.9, {0.24, 0.36, 0.46}, T_GLASS());
  {  // venues.ts:538
    SignSpec ss; ss.type = "flat"; ss.text = "CHASE CENTER"; ss.h = 2.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.10, 0.22, 0.48}; ss.lit = "self"; ss.standoff = 2.4;
    sign(out, ss, signPoint(0, 33.2, hz * 1.026, 0.0));
  }
}

}  // namespace venues_ts

inline bool hasVenues(const std::string& k) { return k == "oraclePark" || k == "chaseCenter"; }
inline bool buildVenues(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "oraclePark") venues_ts::oraclePark(out, fit);
  else if (k == "chaseCenter") venues_ts::chaseCenter(out, fit);
  else return false;
  return true;
}

}  // namespace lmt10
}  // namespace geo
