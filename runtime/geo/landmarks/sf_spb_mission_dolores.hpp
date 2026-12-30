// landmarks/sf/showpieces/mission-dolores.ts — missionDolores (lmSPb). Line by line; `// mission-dolores.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace spb {
namespace mission_dolores_ts {

// mission-dolores.ts:38
constexpr double FIXED_ = 0;
inline double Tstucco() { return surfaceTag("stucco"); }
inline double Ttile() { return surfaceTag("tile"); }
inline double Twood() { return surfaceTag("planks"); }
inline double Tbrick() { return surfaceTag("brick"); }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// mission-dolores.ts:43
inline const Rgb WHITE{0.95, 0.95, 0.92};
inline const Rgb TRIM{0.88, 0.88, 0.85};
inline const Rgb SHADOW{0.8, 0.8, 0.78};
inline const Rgb SHADE{0.55, 0.55, 0.54};
inline const Rgb TILE{0.56, 0.3, 0.21};
inline const Rgb TIMBER{0.27, 0.19, 0.13};
inline const Rgb DOOR{0.34, 0.23, 0.15};
inline const Rgb DARK{0.14, 0.13, 0.13};
inline const Rgb BELL{0.36, 0.29, 0.18};
inline const Rgb BRICK{0.6, 0.31, 0.24};
inline const Rgb CROSS{0.2, 0.17, 0.15};

// mission-dolores.ts:61
struct Ys { double ped, ped2, sill, doorTop, doorW, beam, floor, rail, bell0, bell1, mid0, mid1, bellW, cornice, eaves, leanIn, leanOut; };
inline const Ys Y{2.95, 3.33, 1.0, 5.25, 2.55, 7.3, 7.75, 8.65, 9.3, 10.77, 9.74, 11.2, 0.8, 11.3, 10.6, 6.0, 4.2};
constexpr double PITCH = 0.44;

// mission-dolores.ts:86
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }
struct UO { double u, o; };
inline UO inFr(const Fr& f, const P2& p) { return {(p.x - f.ox) * f.tx + (p.z - f.oz) * f.tz, (p.x - f.ox) * f.nx + (p.z - f.oz) * f.nz}; }
inline V3 dir(const Fr& f, double du, double dy, double dn) { return {f.tx * du + f.nx * dn, dy, f.tz * du + f.nz * dn}; }

// mission-dolores.ts:101
inline void face(MeshBuilder& out, const V3& a, const V3& b, const V3& c, const V3& d, const Rgb& col, double tag = FIXED_) {
  const V3 e1{d[0] - a[0], d[1] - a[1], d[2] - a[2]};
  V3 e2{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  if (jsHypot({e2[0], e2[1], e2[2]}) < 1e-6) e2 = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
  const V3 n{e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
  const double k = jsOr1(jsHypot({n[0], n[1], n[2]}));
  out.quad({a, b, c, d}, V3{n[0] / k, n[1] / k, n[2] / k}, UV, col, tag);
}

// mission-dolores.ts:111
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = false, bool back = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, dir(f, 0, 0, 1), UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, dir(f, 0, 0, -1), UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, dir(f, -1, 0, 0), UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, dir(f, 1, 0, 0), UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// mission-dolores.ts:122
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  if (u1 - u0 < 0.01 || y1 - y0 < 0.01) return;
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, dir(f, 0, 0, 1), UV, c, tag);
}
// mission-dolores.ts:128
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 6, double tag = FIXED_) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) panel(out, f, u - r, u + r, o, y0, spring, c, tag);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({P(f, u, o, spring), P(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), P(f, u, o, spring)},
             dir(f, 0, 0, 1), UV, c, tag);
  }
}
// mission-dolores.ts:141
inline void archRing(MeshBuilder& out, const Fr& f, double u, double spring, double r0, double r1, double o, const Rgb& c, int seg = 8, double tag = FIXED_) {
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    auto at = [&](double r, double a) { return P(f, u + jsCos(a) * r, o, spring + jsSin(a) * r); };
    out.quad({at(r1, a0), at(r0, a0), at(r0, a1), at(r1, a1)}, dir(f, 0, 0, 1), UV, c, tag);
  }
}
// mission-dolores.ts:151
inline void wall(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double y1, const Rgb& c = WHITE) {
  panel(out, f, u0, u1, 0, y0, y1, c, Tstucco());
}
// mission-dolores.ts:158
inline void batter(MeshBuilder& out, const Fr& f, double u0, double u1, double du0, double du1, double ob, double ot, double y0, double y1, const Rgb& c) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  const double tag = Tstucco();
  (face)(out, Q(u0 - du0, ob, y0), Q(u1 + du1, ob, y0), Q(u1, ot, y1), Q(u0, ot, y1), c, tag);
  (face)(out, Q(u0 - du0, -0.05, y0), Q(u0 - du0, ob, y0), Q(u0, ot, y1), Q(u0, -0.05, y1), c, tag);
  (face)(out, Q(u1 + du1, ob, y0), Q(u1 + du1, -0.05, y0), Q(u1, -0.05, y1), Q(u1, ot, y1), c, tag);
  (face)(out, Q(u0, -0.05, y1), Q(u0, ot, y1), Q(u1, ot, y1), Q(u1, -0.05, y1), c, tag);
}

// mission-dolores.ts:169
struct Wing { double u0, u1, o0, o1; };
struct Plan { Fr F; double W, D; std::optional<Wing> wing; };

// mission-dolores.ts:172
inline Plan planOf(const Fit& fit) {
  std::vector<P2> ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());
  const int N = (int)ring.size();
  int li = 0;
  double lL = 0;
  for (int i = 0; i < N; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % N];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L > lL) { lL = L; li = i; }
  }
  const Fr A = frameOf(ring[li], ring[(li + 1) % N]);
  std::vector<UO> pts;
  for (const P2& p : ring) pts.push_back(inFr(A, p));
  double uMin = INFINITY, uMax = -INFINITY;
  for (const UO& p : pts) { uMin = jsMin(uMin, p.u); uMax = jsMax(uMax, p.u); }
  double farO = -2 * fit.hz, farL = 0;
  for (int i = 0; i < N; i++) {
    const UO p = pts[i], q = pts[(i + 1) % N];
    const double L = jsHypot({q.u - p.u, q.o - p.o});
    if (std::abs(q.o - p.o) > 0.2 * L) continue;
    const double o = (p.o + q.o) / 2;
    if (o < -3 && L > farL) { farL = L; farO = o; }
  }
  std::vector<UO> wingPts;
  for (const UO& p : pts) if (p.o < farO - 1.0 || p.o > 1.0) wingPts.push_back(p);
  const double naveW = -farO;
  bool frontAtMax;
  if (!wingPts.empty()) {
    double t = 0;
    for (const UO& p : wingPts) t = t + p.u;
    const double wu = t / wingPts.size();
    frontAtMax = uMax - wu < wu - uMin;
  } else frontAtMax = pt(A, uMax, -naveW / 2).z < pt(A, uMin, -naveW / 2).z;
  const Fr F = frontAtMax ? frameOf(pt(A, uMax, 0), pt(A, uMax, -naveW)) : frameOf(pt(A, uMin, -naveW), pt(A, uMin, 0));
  const double D = uMax - uMin;
  std::optional<Wing> wing;
  if (!wingPts.empty()) {
    double wu0 = INFINITY, wu1 = -INFINITY, wo0 = INFINITY, wo1 = -INFINITY;
    for (const UO& p : wingPts) {
      const UO q = inFr(F, pt(A, p.u, p.o));
      wu0 = jsMin(wu0, q.u); wu1 = jsMax(wu1, q.u); wo0 = jsMin(wo0, q.o); wo1 = jsMax(wo1, q.o);
    }
    const double side = wu0 < 0 ? -1 : 1;
    wing = side < 0 ? Wing{wu0, 0, wo0, wo1} : Wing{F.L, wu1, wo0, wo1};
  }
  return {F, F.L, D, wing};
}

// mission-dolores.ts:225
inline void missionDolores(MeshBuilder& out, const Fit& fit) {
  const Plan pl = planOf(fit);
  const Fr& F = pl.F;
  const double W = pl.W, D = pl.D;
  const std::optional<Wing>& wing = pl.wing;
  const double G = fit.grade.value_or(0);
  const double st = Tstucco();
  const double uc = W / 2;
  const double rise = PITCH * (W / 2);
  const double Ye = G + Y.eaves;
  const double Ya = Ye + rise;

  // mission-dolores.ts:235
  const Fr Bk = frameOf(pt(F, W, -D), pt(F, 0, -D));
  const Fr Sl = frameOf(pt(F, 0, -D), pt(F, 0, 0));
  const Fr Sr = frameOf(pt(F, W, 0), pt(F, W, -D));
  wall(out, F, 0, W, 0, Ye);
  (face)(out, P(F, 0, 0, Ye), P(F, W, 0, Ye), P(F, uc, 0, Ya), P(F, uc, 0, Ya), WHITE, st);
  wall(out, Bk, 0, W, 0, Ye, SHADOW);
  (face)(out, P(Bk, 0, 0, Ye), P(Bk, W, 0, Ye), P(Bk, W / 2, 0, Ya), P(Bk, W / 2, 0, Ya), SHADOW, st);
  wall(out, Sl, 0, D, 0, Ye);
  wall(out, Sr, 0, D, 0, Ye);
  for (const Fr& s : {Sl, Sr}) for (double k : {0.22, 0.47, 0.72}) panel(out, s, D * k, D * k + 0.45, 0.02, Ye - 1.6, Ye - 1.1, DARK);

  // mission-dolores.ts:248
  const double ovS = 0.8, ovF = 1.6, ovB = 0.5;
  const double drop = ovS * PITCH;
  auto roofSlope = [&](double sgn) {
    const double ue = sgn < 0 ? -ovS : W + ovS;
    auto Q = [&](double u, double o, double y) { return P(F, u, o, y); };
    const double ye = Ye - drop;
    if (sgn < 0) {
      (face)(out, Q(ue, ovF, ye), Q(uc, ovF, Ya + 0.25), Q(uc, -D - ovB, Ya + 0.25), Q(ue, -D - ovB, ye), TILE, Ttile());
      (face)(out, Q(ue, -D - ovB, ye - 0.05), Q(uc, -D - ovB, Ya - 0.05), Q(uc, ovF, Ya - 0.05), Q(ue, ovF, ye - 0.05), TIMBER, Twood());
    } else {
      (face)(out, Q(uc, ovF, Ya + 0.25), Q(ue, ovF, ye), Q(ue, -D - ovB, ye), Q(uc, -D - ovB, Ya + 0.25), TILE, Ttile());
      (face)(out, Q(uc, -D - ovB, Ya - 0.05), Q(ue, -D - ovB, ye - 0.05), Q(ue, ovF, ye - 0.05), Q(uc, ovF, Ya - 0.05), TIMBER, Twood());
    }
    const double bb = 0.42;
    const double ua = sgn < 0 ? ue : uc, ub = sgn < 0 ? uc : ue;
    const double ya = sgn < 0 ? ye : Ya, yb = sgn < 0 ? Ya : ye;
    (face)(out, Q(ua, ovF, ya - bb), Q(ub, ovF, yb - bb), Q(ub, ovF, yb + 0.25), Q(ua, ovF, ya + 0.25), TIMBER, Twood());
    (face)(out, Q(ub, -D - ovB, yb - bb), Q(ua, -D - ovB, ya - bb), Q(ua, -D - ovB, ya + 0.25), Q(ub, -D - ovB, yb + 0.25), TIMBER, Twood());
    const Fr se = sgn < 0 ? frameOf(pt(F, ue, -D - ovB), pt(F, ue, ovF)) : frameOf(pt(F, ue, ovF), pt(F, ue, -D - ovB));
    panel(out, se, 0, se.L, 0, ye - 0.22, ye + 0.05, TIMBER, Twood());
    for (double o = -0.6; o > -D; o -= 1.6) {
      const double u0 = sgn < 0 ? ue + 0.05 : W;
      const double u1 = sgn < 0 ? 0 : ue - 0.05;
      slab(out, F, u0, u1, o - 0.09, o + 0.09, ye - 0.3, ye - 0.05, TIMBER, Twood(), true);
    }
  };
  roofSlope(-1);
  roofSlope(1);
  for (double k : {-0.62, 0.0, 0.62}) {
    const double u = uc + k * (W / 2);
    const double y = Ya - std::abs(k) * rise - 0.35;
    slab(out, F, u - 0.18, u + 0.18, -0.1, ovF - 0.05, y - 0.3, y, TIMBER, Twood(), true);
  }
  slab(out, F, uc - 0.09, uc + 0.09, ovF - 0.35, ovF - 0.15, Ya + 0.2, Ya + 2.1, CROSS, Twood());
  slab(out, F, uc - 0.5, uc + 0.5, ovF - 0.35, ovF - 0.15, Ya + 1.35, Ya + 1.55, CROSS, Twood());

  // mission-dolores.ts:291
  const double doorW = Y.doorW;
  const std::array<double, 2> pedL{-0.05, uc - doorW / 2 - 0.55};
  const std::array<double, 2> pedR{uc + doorW / 2 + 0.55, W + 0.05};
  for (const auto& pr : {pedL, pedR}) {
    const double u0 = pr[0], u1 = pr[1];
    const double outer = u0 < uc ? -1 : 1;
    const double du0 = outer < 0 ? 0.55 : 0, du1 = outer > 0 ? 0.55 : 0;
    batter(out, F, u0, u1, du0, du1, 1.35, 0.85, G - 0.6, G + Y.ped - 0.2, WHITE);
    slab(out, F, u0 - 0.05, u1 + 0.05, -0.05, 0.95, G + Y.ped - 0.2, G + Y.ped, TRIM, Tstucco());
    slab(out, F, u0 + 0.1, u1 - 0.1, -0.05, 0.8, G + Y.ped, G + Y.ped2, WHITE, Tstucco());
  }
  const double rLow = 0.42;
  for (double k : {0.073, 0.207, 0.793, 0.927}) {
    const double u = k * W;
    const P2 p = pt(F, u, 0.36);
    ColumnOpts co;
    co.order = ColumnOrder::tuscan;
    co.tier = ColumnTier::mid;
    co.tag = Tstucco();
    co.heading = jsAtan2(F.nx, F.nz);
    classicalColumn(out, p.x, p.z, G + Y.ped2, G + Y.beam, rLow, WHITE, co);
  }
  slab(out, F, -0.15, W + 0.15, -0.05, 0.85, G + Y.beam, G + Y.floor - 0.18, WHITE, Tstucco(), true);
  const double dSpring = G + Y.doorTop - doorW / 2;
  slab(out, F, uc - doorW / 2 - 0.35, uc - doorW / 2, -0.05, 0.12, G + Y.sill, dSpring, TRIM, Tstucco());
  slab(out, F, uc + doorW / 2, uc + doorW / 2 + 0.35, -0.05, 0.12, G + Y.sill, dSpring, TRIM, Tstucco());
  slab(out, F, uc - doorW / 2 - 0.45, uc - doorW / 2 + 0.05, -0.05, 0.18, dSpring - 0.2, dSpring, TRIM, Tstucco());
  slab(out, F, uc + doorW / 2 - 0.05, uc + doorW / 2 + 0.45, -0.05, 0.18, dSpring - 0.2, dSpring, TRIM, Tstucco());
  archRing(out, F, uc, dSpring, doorW / 2, doorW / 2 + 0.35, 0.12, TRIM, 8, Tstucco());
  arch(out, F, uc, 0.03, G + Y.sill, doorW, Y.doorTop - Y.sill, DOOR, 8, Twood());
  panel(out, F, uc - 0.03, uc + 0.03, 0.05, G + Y.sill, dSpring + doorW / 2 - 0.05, DARK, Twood());
  const int steps = 5;
  for (int i = 0; i < steps; i++) {
    const double h = ((i + 1) * Y.sill) / steps;
    slab(out, F, pedL[1] - 0.05, pedR[0] + 0.05, -0.05, 1.6 - i * 0.32, G - 0.4, G + h, BRICK, Tbrick());
  }

  // mission-dolores.ts:328
  const double bo = 1.0;
  slab(out, F, -0.35, W + 0.35, -0.05, bo, G + Y.floor - 0.22, G + Y.floor, TIMBER, Twood(), true);
  slab(out, F, -0.35, W + 0.35, bo - 0.1, bo + 0.02, G + Y.rail - 0.12, G + Y.rail, TIMBER, Twood(), true);
  slab(out, F, -0.35, W + 0.35, bo - 0.1, bo + 0.02, G + Y.floor, G + Y.floor + 0.12, TIMBER, Twood());
  for (double u : {-0.35, W + 0.23}) slab(out, F, u, u + 0.12, bo - 0.13, bo + 0.02, G + Y.floor, G + Y.rail, TIMBER, Twood());
  slab(out, F, uc - 0.55, uc + 0.55, bo - 0.12, bo + 0.01, G + Y.floor, G + Y.rail, TIMBER, Twood());
  panel(out, F, 0, W, 0.02, G + Y.floor, G + Y.rail, SHADE, Tstucco());
  for (double u = 0; u < W; u += 0.3) {
    if (std::abs(u + 0.04 - uc) < 0.65) continue;
    auto Q = [&](double uu, double o, double y) { return P(F, uu, o, y); };
    const double y0 = G + Y.floor + 0.12, y1 = G + Y.rail - 0.12;
    (face)(out, Q(u, bo - 0.05, y0), Q(u + 0.09, bo - 0.05, y0), Q(u + 0.09, bo - 0.05, y1), Q(u, bo - 0.05, y1), WHITE, Tstucco());
  }
  for (double u : {-0.35, W + 0.35}) {
    const Fr sf = u < 0 ? frameOf(pt(F, u, -0.05), pt(F, u, bo)) : frameOf(pt(F, u, bo), pt(F, u, -0.05));
    panel(out, sf, 0, sf.L, 0, G + Y.floor + 0.12, G + Y.rail - 0.12, TIMBER, Twood());
  }

  // mission-dolores.ts:350
  const double sp = 0.21 * W;
  for (double u : {uc - sp * 1.5, uc - sp * 0.5, uc + sp * 0.5, uc + sp * 1.5}) {
    slab(out, F, u - 0.32, u + 0.32, -0.05, 0.22, G + Y.floor, G + Y.cornice - 0.25, WHITE, Tstucco());
    slab(out, F, u - 0.4, u + 0.4, -0.05, 0.3, G + Y.cornice - 0.25, G + Y.cornice, TRIM, Tstucco(), true);
  }
  const double cw = sp * 1.5 + 0.55;
  slab(out, F, uc - cw, uc + cw, -0.05, 0.5, G + Y.cornice, G + Y.cornice + 0.3, TRIM, Tstucco(), true);
  const double bw = Y.bellW;
  const std::pair<double, bool> bells[3] = {{uc - sp, false}, {uc, true}, {uc + sp, false}};
  for (const auto& [u, sq] : bells) {
    const double y0 = G + (sq ? Y.mid0 : Y.bell0), y1 = G + (sq ? Y.mid1 : Y.bell1);
    if (sq) {
      panel(out, F, u - bw / 2 - 0.15, u + bw / 2 + 0.15, 0.04, y0 - 0.15, y1 + 0.05, TRIM, Tstucco());
      panel(out, F, u - bw / 2, u + bw / 2, 0.06, y0, y1, DARK);
    } else {
      archRing(out, F, u, y1 - bw / 2, bw / 2, bw / 2 + 0.15, 0.05, TRIM, 6, Tstucco());
      panel(out, F, u - bw / 2 - 0.15, u + bw / 2 + 0.15, 0.04, y0 - 0.15, y0, TRIM, Tstucco());
      arch(out, F, u, 0.06, y0, bw, y1 - y0, DARK, 6);
    }
    const P2 b = pt(F, u, 0.0);
    const double by = y1 - (sq ? 0.25 : 0.5);
    prism(out, b.x, b.z, by - 0.62, by, 0.33, 8, BELL, surfaceTag("metal"), 0.15);
  }
  auto rr = [&](double u) { return Ye + rise * (1 - std::abs(u - uc) / (W / 2)); };
  const std::array<double, 2> rakes[2] = {{0.4, uc - 0.6}, {uc + 0.6, W - 0.4}};
  for (const auto& ab : rakes) {
    const double a = ab[0], b = ab[1];
    auto Q = [&](double u, double y) { return P(F, u, 0.06, y); };
    (face)(out, Q(a, rr(a) - 0.85), Q(b, rr(b) - 0.85), Q(b, rr(b) - 0.6), Q(a, rr(a) - 0.6), TRIM, Tstucco());
  }

  // mission-dolores.ts:383
  if (wing) {
    const bool left = wing->u1 <= 0.01;
    const double uo = left ? wing->u0 : wing->u1;
    const double ui = left ? 0 : W;
    const double of = std::min(wing->o1, -0.3), ob = wing->o0;
    const double yIn = G + Y.leanIn, yOut = G + Y.leanOut;
    const Fr Ff = left ? frameOf(pt(F, uo, of), pt(F, ui, of)) : frameOf(pt(F, ui, of), pt(F, uo, of));
    const Fr Fo = left ? frameOf(pt(F, uo, ob), pt(F, uo, of)) : frameOf(pt(F, uo, of), pt(F, uo, ob));
    const Fr Fb = left ? frameOf(pt(F, ui, ob), pt(F, uo, ob)) : frameOf(pt(F, uo, ob), pt(F, ui, ob));
    const double wl = std::abs(uo - ui);
    auto yAt = [&](double s, bool isFf) { return (left == isFf) ? yOut + (yIn - yOut) * (s / wl) : yIn - (yIn - yOut) * (s / wl); };
    for (int fi = 0; fi < 2; fi++) {
      const Fr& f = fi == 0 ? Ff : Fb;
      const bool isFf = fi == 0;
      const double y0 = yAt(0, isFf), y1 = yAt(f.L, isFf);
      (face)(out, P(f, 0, 0, 0), P(f, f.L, 0, 0), P(f, f.L, 0, y1), P(f, 0, 0, y0), isFf ? WHITE : SHADOW, st);
    }
    panel(out, Fo, 0, Fo.L, 0, 0, yOut, WHITE, st);
    auto Q = [&](double u, double o, double y) { return P(F, u, o, y); };
    const double ue = left ? uo - 0.5 : uo + 0.5;
    const double yl = yOut - 0.5 * (yIn - yOut) / wl;
    if (left) {
      (face)(out, Q(ue, of + 0.5, yl), Q(ui, of + 0.5, yIn + 0.1), Q(ui, ob - 0.4, yIn + 0.1), Q(ue, ob - 0.4, yl), TILE, Ttile());
      (face)(out, Q(ue, ob - 0.4, yl - 0.06), Q(ui, ob - 0.4, yIn), Q(ui, of + 0.5, yIn), Q(ue, of + 0.5, yl - 0.06), TIMBER, Twood());
    } else {
      (face)(out, Q(ui, of + 0.5, yIn + 0.1), Q(ue, of + 0.5, yl), Q(ue, ob - 0.4, yl), Q(ui, ob - 0.4, yIn + 0.1), TILE, Ttile());
      (face)(out, Q(ui, ob - 0.4, yIn), Q(ue, ob - 0.4, yl - 0.06), Q(ue, of + 0.5, yl - 0.06), Q(ui, of + 0.5, yIn), TIMBER, Twood());
    }
    (face)(out, Q(left ? ue : ui, of + 0.5, (left ? yl : yIn + 0.1) - 0.2), Q(left ? ui : ue, of + 0.5, (left ? yIn + 0.1 : yl) - 0.2),
         Q(left ? ui : ue, of + 0.5, left ? yIn + 0.1 : yl), Q(left ? ue : ui, of + 0.5, left ? yl : yIn + 0.1), TIMBER, Twood());
    const double L = Ff.L;
    auto s = [&](double k) { return left ? k : L - k; };
    arch(out, Ff, s(std::min(1.0, L * 0.22)), 0.03, G, 1.0, 2.5, DOOR, 6, Twood());
    const double dw = s(std::max(L - 1.0, L * 0.75));
    panel(out, Ff, dw - 0.5, dw + 0.5, 0.03, G + 0.5, G + 2.8, DARK);
    panel(out, Ff, (s(std::min(1.0, L * 0.22)) + dw) / 2 - 0.4, (s(std::min(1.0, L * 0.22)) + dw) / 2 + 0.4, 0.03, G + 1.5, G + 2.3, DARK);
    for (int i = 0; i < 3; i++) slab(out, Ff, dw - 0.8, dw + 0.8, -0.05, 1.1 - i * 0.33, G - 0.4, G + ((i + 1) * 0.5) / 3, BRICK, Tbrick());
  }
}

}  // namespace mission_dolores_ts
}  // namespace spb
}  // namespace geo
