// paris/commercial1/liszt7.ts — 7 place Franz-Liszt, Paris 10e, whole file. Line-by-line; `// liszt7.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"

namespace geo {

namespace liszt7_ts {  // liszt7.ts's file-local names
using P = std::array<double, 2>;  // liszt7.ts:12
using Q3 = V3;
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // liszt7.ts:13
// liszt7.ts:15
struct Liszt7Const {
  double GROUND, FLOORS, CORNICE, MANSARD, INSET, EAVE_FRAC;  // storey heights, metres
  double BAY, MARGIN, MIN_WALL, WIN_W, WIN_BOT, WIN_TOP, FRAME, LINTEL;
  double RAIL_OUT, RAIL_H, PILASTER, PILASTER_OUT, BAND_OUT, AWNING_H, AWNING_OUT;
  std::array<double, 2> BALCONY_FLOORS;  // floors (0 = first above the shops) with a continuous balcony
  double DORMER_W, DORMER_H, DORMER_EVERY;
  double TIP_RADIUS, NOTCH_CLEAR;  // the bay keeps this far from the courtyard notch
  double ORIEL_R, ORIEL_SIDES, ORIEL_ARC, ORIEL_FROM, ORIEL_TO;  // the bay rises over floors ORIEL_FROM..ORIEL_TO-1
};
inline const Liszt7Const LISZT7 = {4.6, 5, 0.5, 4.2, 2.4, 0.83, 3.1, 0.9, 3, 1.05, 0.1, 2.4, 0.14, 0.3, 0.28, 0.95, 0.3, 0.06, 0.08, 0.8, 0.9, {1, 4}, 0.9, 1.5, 1, 3.5, 11, 2.0, 5, 2.6, 1, 4};
inline bool balc(double f) { return f == LISZT7.BALCONY_FLOORS[0] || f == LISZT7.BALCONY_FLOORS[1]; }  // BALCONY_FLOORS.includes(f)
// liszt7.ts:26
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
}  // namespace liszt7_ts

// liszt7.ts:28 — liszt7: Haussmann corner block with shops under a red awning, balconies, a slate mansard and a glazed corner bay
inline void liszt7(MeshBuilder& out, const Fit& fit) {
  using liszt7_ts::P;
  using liszt7_ts::Q3;
  const liszt7_ts::Liszt7Const& K = liszt7_ts::LISZT7;  // liszt7.ts:29
  const double H = fit.height;  // liszt7.ts:29
  const Rgb stone = hex("#e3d7bd"), stoneLt = hex("#efe6d0"), stoneDk = hex("#c4b79c"), glass = hex("#4b5d70"), shopGlass = hex("#2f3a44"), iron = hex("#1d2124"), slate = hex("#4f5560"), slateLt = hex("#5d6470"), awning = hex("#8c2a2a"), roofFlat = hex("#6c7176");  // liszt7.ts:30
  std::vector<P> raw;  // liszt7.ts:31
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = liszt7_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // liszt7.ts:32
  const int n = (int)ring.size();  // liszt7.ts:33
  const double FLOOR = (H * K.EAVE_FRAC - K.GROUND - K.CORNICE) / K.FLOORS;  // liszt7.ts:34
  const double fl0 = K.GROUND;  // liszt7.ts:35
  const double eave = fl0 + K.FLOORS * FLOOR + K.CORNICE;  // liszt7.ts:36
  const double ridge = eave + K.MANSARD;  // liszt7.ts:37
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, liszt7_ts::UVq, c, 0); };  // liszt7.ts:38
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, liszt7_ts::UVq, c, 0); };  // liszt7.ts:39
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // liszt7.ts:40
  auto wall = [&](const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {  // liszt7.ts:41
    if (y1 - y0 < 0.01) return;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * off, y0, a[1] + nz * off}, Q3{b[0] + nx * off, y0, b[1] + nz * off}, Q3{b[0] + nx * off, y1, b[1] + nz * off}, Q3{a[0] + nx * off, y1, a[1] + nz * off}}, Q3{nx, 0, nz}, c);
  };
  auto strip = [&](const P& a, const P& b, double y, double o0, double o1, const Rgb& c) {  // liszt7.ts:46
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * o0, y, a[1] + nz * o0}, Q3{b[0] + nx * o0, y, b[1] + nz * o0}, Q3{b[0] + nx * o1, y, b[1] + nz * o1}, Q3{a[0] + nx * o1, y, a[1] + nz * o1}}, Q3{0, 1, 0}, c);
  };
  auto at = [&](const P& a, const P& u, double s, double v) -> P { const P nn = nrmOf(a, P{a[0] + u[0], a[1] + u[1]}); return P{a[0] + u[0] * s + nn[0] * v, a[1] + u[1] * s + nn[1] * v}; };  // liszt7.ts:50

  // liszt7.ts:52 the glazed corner bay stands where the plan turns hardest within TIP_RADIUS
  auto turn = [&](int i) -> double {  // liszt7.ts:53 convex turns only
    const P a = ring[(i + n - 1) % n], b = ring[i], c = ring[(i + 1) % n];
    const double d1 = jsAtan2(b[1] - a[1], b[0] - a[0]), d2 = jsAtan2(c[1] - b[1], c[0] - b[0]);
    double d = d2 - d1; if (d > M_PI) d -= 2 * M_PI; if (d < -M_PI) d += 2 * M_PI;
    return jsMax(0, d);
  };
  int tv = 0; double tb = -1;  // liszt7.ts:54
  std::vector<P> reflex;  // liszt7.ts:55 courtyard notch corners
  for (int j = 0; j < n; j++) if (turn(j) == 0 && std::fabs(jsAtan2(ring[(j + 1) % n][1] - ring[j][1], ring[(j + 1) % n][0] - ring[j][0]) - jsAtan2(ring[j][1] - ring[(j + n - 1) % n][1], ring[j][0] - ring[(j + n - 1) % n][0])) > 0.5) reflex.push_back(ring[j]);
  for (int i = 0; i < n; i++) {  // liszt7.ts:56
    bool near = false;
    for (const P& r : reflex) if (jsHypot({r[0] - ring[i][0], r[1] - ring[i][1]}) < K.NOTCH_CLEAR) { near = true; break; }
    if (near) continue;
    double sum = 0;
    for (int j = 0; j < n; j++) if (jsHypot({ring[j][0] - ring[i][0], ring[j][1] - ring[i][1]}) < K.TIP_RADIUS) sum += turn(j);
    if (sum > tb) { tb = sum; tv = i; }
  }
  const P tp = ring[tv];  // liszt7.ts:57
  std::vector<P> clus;
  for (const P& p : ring) if (jsHypot({p[0] - tp[0], p[1] - tp[1]}) < K.TIP_RADIUS) clus.push_back(p);
  double csx = 0, csz = 0; for (const P& p : clus) csx = csx + p[0]; for (const P& p : clus) csz = csz + p[1];
  const P cen = {csx / clus.size(), csz / clus.size()};  // liszt7.ts:58
  double msx = 0, msz = 0; for (const P& p : ring) msx = msx + p[0]; for (const P& p : ring) msz = msz + p[1];
  const P mid = {msx / n, msz / n};  // liszt7.ts:59
  const double dl00 = jsHypot({mid[0] - cen[0], mid[1] - cen[1]}), dl0 = dl00 == 0 ? 1 : dl00;  // liszt7.ts:60
  const P tn = {-(mid[0] - cen[0]) / dl0, -(mid[1] - cen[1]) / dl0};  // liszt7.ts:61 outward at the corner

  std::vector<P> inset;  // liszt7.ts:63
  for (int i = 0; i < n; i++) {
    const P p = ring[i], pa = ring[(i + n - 1) % n], pb = ring[(i + 1) % n];
    const P n1 = nrmOf(pa, p), n2 = nrmOf(p, pb);  // liszt7.ts:65
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // liszt7.ts:66
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // liszt7.ts:67
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // liszt7.ts:68
  }

  for (int i = 0; i < n; i++) {  // liszt7.ts:71
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 0.3) continue;  // liszt7.ts:73
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;
    const P u = {ux, uz};  // liszt7.ts:74
    wall(a, b, 0, eave, stone);  // liszt7.ts:75
    wall(a, b, fl0 - 0.2, fl0 + 0.25, stoneLt, 0.14);  // liszt7.ts:76 string course over the shops
    wall(a, b, eave - K.CORNICE, eave, stoneLt, 0.28);  // liszt7.ts:77
    strip(a, b, eave, 0, 0.28, stoneLt);  // liszt7.ts:78
    const P A2 = inset[i], B2 = inset[(i + 1) % n];
    const double rise = ridge - eave;
    const Q3 sl = {nx * rise, K.INSET, nz * rise};  // liszt7.ts:79
    const double sn0 = jsHypot({sl[0], sl[1], sl[2]}), sn = sn0 == 0 ? 1 : sn0;  // liszt7.ts:80
    // liszt7.ts:81 mansard: steep lower slope to 75% of the rise, then a flatter upper one
    const double k1 = 0.78, k2 = 0.52;
    const P mA = {a[0] + (A2[0] - a[0]) * k2, a[1] + (A2[1] - a[1]) * k2}, mB = {b[0] + (B2[0] - b[0]) * k2, b[1] + (B2[1] - b[1]) * k2};  // liszt7.ts:82
    const double ym = eave + rise * k1;  // liszt7.ts:83
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{mB[0], ym, mB[1]}, Q3{mA[0], ym, mA[1]}}, Q3{sl[0] / sn, sl[1] / sn * 0.6, sl[2] / sn}, slate);  // liszt7.ts:84
    q({Q3{mA[0], ym, mA[1]}, Q3{mB[0], ym, mB[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{0, 1, 0}, slateLt);  // liszt7.ts:85
    if (l < K.MIN_WALL) continue;  // liszt7.ts:86
    const double nb = jsMax(1, jsRound((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // liszt7.ts:87
    auto P3 = [&](double s2, double v, double y) -> Q3 { const P p = at(a, u, s2, v); return Q3{p[0], y, p[1]}; };  // liszt7.ts:88
    // liszt7.ts:89 roof-edge rail
    wall(a, b, ridge, ridge + 0.45, iron, -K.INSET * 0.92);  // liszt7.ts:90
    // liszt7.ts:91 shops: glazed fronts between pilasters, red awning band over them
    wall(a, b, 0, fl0 - 0.2, stoneDk, K.BAND_OUT);  // liszt7.ts:92
    for (double w = 0; w < nb; w++) {  // liszt7.ts:93
      const double c = K.MARGIN + (w + 0.5) * bw, hw = bw / 2 - 0.35;
      q({P3(c - hw, K.BAND_OUT + 0.03, 0.35), P3(c + hw, K.BAND_OUT + 0.03, 0.35), P3(c + hw, K.BAND_OUT + 0.03, fl0 - 1.35), P3(c - hw, K.BAND_OUT + 0.03, fl0 - 1.35)}, Q3{nx, 0, nz}, shopGlass);  // liszt7.ts:95
      q({P3(c - hw - 0.1, K.AWNING_OUT, fl0 - 1.1 - K.AWNING_H), P3(c + hw + 0.1, K.AWNING_OUT, fl0 - 1.1 - K.AWNING_H), P3(c + hw + 0.1, K.BAND_OUT + 0.04, fl0 - 1.1), P3(c - hw - 0.1, K.BAND_OUT + 0.04, fl0 - 1.1)}, Q3{nx * 0.6, -0.5, nz * 0.6}, awning);  // liszt7.ts:96
    }
    // liszt7.ts:98 upper floors: tall windows with rails; continuous balconies on the marked floors; pedimented first-floor windows
    for (double f = 0; f < K.FLOORS; f++) {  // liszt7.ts:99
      const double y = fl0 + f * FLOOR;
      if (f == 0 || f == K.FLOORS - 1 || liszt7_ts::balc(f)) wall(a, b, y + K.WIN_BOT, y + 0.02 + FLOOR * 0.02, stoneLt, 0.03);  // liszt7.ts:101 cheap plinth line
      if (f > 0) strip(a, b, y + 0.01, 0, 0.08, stoneLt);  // liszt7.ts:102
      if (liszt7_ts::balc(f)) {  // liszt7.ts:103
        wall(a, b, y + K.WIN_BOT, y + K.WIN_BOT + K.RAIL_H, iron, K.RAIL_OUT);  // liszt7.ts:104
        strip(a, b, y + K.WIN_BOT, 0, K.RAIL_OUT, stoneDk);  // liszt7.ts:105
      }
      for (double w = 0; w < nb; w++) {  // liszt7.ts:107
        const double c = K.MARGIN + (w + 0.5) * bw;
        const double s0 = c - K.WIN_W / 2 - K.FRAME, s1 = c + K.WIN_W / 2 + K.FRAME;  // liszt7.ts:109
        wall(at(a, u, s0, 0), at(a, u, s1, 0), y + K.WIN_BOT, y + K.WIN_TOP + K.LINTEL, stoneLt, 0.04);  // liszt7.ts:110
        wall(at(a, u, c - K.WIN_W / 2, 0), at(a, u, c + K.WIN_W / 2, 0), y + K.WIN_BOT + 0.05, y + K.WIN_TOP, glass, 0.08);  // liszt7.ts:111
        if (f == 0) tri(P3(c - K.WIN_W / 2 - 0.25, 0.05, y + K.WIN_TOP + K.LINTEL), P3(c + K.WIN_W / 2 + 0.25, 0.05, y + K.WIN_TOP + K.LINTEL), P3(c, 0.08, y + K.WIN_TOP + K.LINTEL + 0.55), Q3{nx, 0, nz}, stoneLt);  // liszt7.ts:112 pediment
        if (!liszt7_ts::balc(f)) {  // liszt7.ts:113
          wall(at(a, u, c - K.WIN_W / 2 - 0.2, 0), at(a, u, c + K.WIN_W / 2 + 0.2, 0), y + K.WIN_BOT, y + K.WIN_BOT + K.RAIL_H * 0.9, iron, K.RAIL_OUT * 0.6);  // liszt7.ts:114
        }
        if (f == K.FLOORS - 1 && std::fmod(w, K.DORMER_EVERY) == 0) {  // liszt7.ts:116
          // liszt7.ts:117 a pedimented dormer standing out of the lower mansard slope
          const double dv = -K.INSET * k2 * 0.5, y0 = eave + 0.55, y1 = y0 + K.DORMER_H, hd = K.DORMER_W / 2;  // liszt7.ts:118
          q({P3(c - hd - 0.12, dv + 0.02, y0), P3(c + hd + 0.12, dv + 0.02, y0), P3(c + hd + 0.12, dv + 0.02, y1), P3(c - hd - 0.12, dv + 0.02, y1)}, Q3{nx, 0, nz}, stoneLt);  // liszt7.ts:119
          q({P3(c - hd, dv + 0.05, y0 + 0.1), P3(c + hd, dv + 0.05, y0 + 0.1), P3(c + hd, dv + 0.05, y1 - 0.1), P3(c - hd, dv + 0.05, y1 - 0.1)}, Q3{nx, 0, nz}, glass);  // liszt7.ts:120
          tri(P3(c - hd - 0.18, dv + 0.03, y1), P3(c + hd + 0.18, dv + 0.03, y1), P3(c, dv + 0.03, y1 + 0.5), Q3{nx, 0, nz}, stoneLt);  // liszt7.ts:121
          wall(at(a, u, c - hd, 0), at(a, u, c + hd, 0), y0, y0 + 0.4, iron, dv + 0.2);  // liszt7.ts:122
        }
      }
      for (double w = 0; w <= nb; w++) {  // liszt7.ts:125
        const double s2 = K.MARGIN + w * bw - K.PILASTER / 2;
        wall(at(a, u, jsMax(0, s2), 0), at(a, u, jsMin(l, s2 + K.PILASTER), 0), y, y + FLOOR, stoneLt, K.PILASTER_OUT);  // liszt7.ts:127
      }
    }
  }

  // liszt7.ts:132 the corner bay: a half-polygon prism of glazing over several floors, each with a stone slab and rail
  const double S = K.ORIEL_SIDES, R = K.ORIEL_R, a0 = jsAtan2(tn[1], tn[0]) - K.ORIEL_ARC / 2;  // liszt7.ts:133
  const double yA = fl0 + K.ORIEL_FROM * FLOOR, yB = fl0 + K.ORIEL_TO * FLOOR;  // liszt7.ts:134
  auto pr = [&](double rr, double k) -> P { return P{cen[0] + rr * jsCos(a0 + K.ORIEL_ARC * k / S) - tn[0] * 0.3, cen[1] + rr * jsSin(a0 + K.ORIEL_ARC * k / S) - tn[1] * 0.3}; };  // liszt7.ts:135
  auto r3 = [&](double rr, double y, double k) -> Q3 { const P p = pr(rr, k); return Q3{p[0], y, p[1]}; };  // liszt7.ts:136
  for (double k = 0; k < S; k++) {  // liszt7.ts:137
    const double m = a0 + K.ORIEL_ARC * (k + 0.5) / S;  // liszt7.ts:138
    const Q3 nm = {jsCos(m), 0, jsSin(m)};
    q({r3(R, yA, k + 1), r3(R, yA, k), r3(R, yA - 0.5, k), r3(R, yA - 0.5, k + 1)}, nm, stoneLt);  // liszt7.ts:139 reversed
    for (double f = K.ORIEL_FROM; f < K.ORIEL_TO; f++) {  // liszt7.ts:140
      const double y = fl0 + f * FLOOR;
      q({r3(R, y, k), r3(R, y, k + 1), r3(R, y + FLOOR - 0.35, k + 1), r3(R, y + FLOOR - 0.35, k)}, nm, glass);  // liszt7.ts:142
      q({r3(R + 0.12, y + FLOOR - 0.35, k), r3(R + 0.12, y + FLOOR - 0.35, k + 1), r3(R + 0.12, y + FLOOR, k + 1), r3(R + 0.12, y + FLOOR, k)}, nm, stoneLt);  // liszt7.ts:143
      q({r3(R + 0.1, y, k), r3(R + 0.1, y, k + 1), r3(R + 0.1, y + 0.9, k + 1), r3(R + 0.1, y + 0.9, k)}, nm, iron);  // liszt7.ts:144
    }
    q({r3(R + 0.15, yB - 0.1, k), r3(R + 0.15, yB - 0.1, k + 1), r3(R + 0.15, yB + 0.9, k + 1), r3(R + 0.15, yB + 0.9, k)}, nm, iron);  // liszt7.ts:146 rail on top of the bay
  }
  for (double k = 0; k < S; k++) {  // liszt7.ts:148 the flat tops of the bay (slab) as fans
    const Q3 c0 = {cen[0] - tn[0] * 0.3, yB, cen[1] - tn[1] * 0.3};  // liszt7.ts:149
    tri(c0, r3(R + 0.12, yB, k), r3(R + 0.12, yB, k + 1), Q3{0, 1, 0}, stoneDk);  // liszt7.ts:150
  }
  for (double f = K.ORIEL_FROM; f < K.ORIEL_TO; f++) for (double k = 0; k < S; k++) {  // liszt7.ts:152
    const double y = fl0 + f * FLOOR;
    q({r3(R, y, k), r3(R, y, k + 1), r3(R, y, k + 1), r3(R, y, k)}, Q3{0, -1, 0}, stoneDk);  // liszt7.ts:154
  }

  // liszt7.ts:157 flat roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // liszt7.ts:158
  int guard = 0;  // liszt7.ts:159
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // liszt7.ts:160
  while (idx.size() > 3 && guard++ < 400) {  // liszt7.ts:161
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // liszt7.ts:163
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];
      if (cross(a, b, c) <= 1e-9) continue;  // liszt7.ts:165
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // liszt7.ts:166
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // liszt7.ts:167
    }
    if (!cut) break;  // liszt7.ts:169
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // liszt7.ts:171
}
}  // namespace geo
