// paris/commercial1/cercleNationalArmees.ts — Cercle National des Armees, 8 place Saint-Augustin, Paris 8e, whole file.
// Line-by-line; `// cercleNationalArmees.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"

namespace geo {

namespace cercle_ts {  // cercleNationalArmees.ts's file-local names
using P = std::array<double, 2>;  // cercleNationalArmees.ts:13
using Q3 = V3;  // cercleNationalArmees.ts:14
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // cercleNationalArmees.ts:15
// cercleNationalArmees.ts:17
struct ConstCercle {
  double GROUND, FLOORS, CORNICE, EAVE_FRAC, INSET;  // storey heights, metres; mansard foot-to-ridge setback
  double BAY, MARGIN, MIN_WALL, WIN_W, WIN_BOT, WIN_TOP, FRAME, LINTEL;
  double RAIL_OUT, RAIL_H;
  std::array<double, 2> RAIL_FLOORS;
  double BAND_OUT, ARCH_W, ARCH_SEG, BAL_H, PILASTER, PILASTER_OUT;
  double DORMER_EVERY, DORMER_W, DORMER_H, DORMER_OUT;
  double SHORT, DOME_IN, DOME_R, DOME_ELONG, DOME_SIDES, DRUM_H, DOME_H, CROWN_W, CROWN_H, MAST_H, FLAG_W, FLAG_H;
};
inline const ConstCercle CERCLE = {5.2, 5, 0.6, 0.8, 3.2, 3.6, 0.9, 2.5, 1.3, 0.35, 2.9, 0.18, 0.3, 0.35, 0.9, {0, 3}, 0.12, 2.2, 5, 0.7, 0.35, 0.1,
                                   2, 1.2, 1.7, 0.9, 2.5, 5.5, 5.6, 1.35, 20, 3.0, 6.6, 2.6, 1.5, 7, 1.8, 1.1};
// cercleNationalArmees.ts:24
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
}  // namespace cercle_ts

// cercleNationalArmees.ts:26 — cercleNationalArmees: rusticated arcade, stone floors, slate mansard and dormers, oval dome on a drum with flag
inline void cercleNationalArmees(MeshBuilder& out, const Fit& fit) {
  using cercle_ts::P;
  using cercle_ts::Q3;
  const cercle_ts::ConstCercle& K = cercle_ts::CERCLE;
  const double H = fit.height;  // cercleNationalArmees.ts:27
  const Rgb stone = hex("#d8ccb2"), stoneLt = hex("#e7dcc4"), stoneDk = hex("#b5a78c"), glass = hex("#4a5a68"), arcGlass = hex("#2f3b46"), iron = hex("#22262a"), slate = hex("#4b535b"), slateDk = hex("#3b4248"), roofFlat = hex("#6c7377"), blue = hex("#2a3f8f"), white = hex("#f1f1ee"), red = hex("#c8283a");  // cercleNationalArmees.ts:28
  std::vector<P> raw;  // cercleNationalArmees.ts:29
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = cercle_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // cercleNationalArmees.ts:30
  const int n = (int)ring.size();  // cercleNationalArmees.ts:31
  const double FLOOR = (H * K.EAVE_FRAC - K.GROUND - K.CORNICE) / K.FLOORS;  // cercleNationalArmees.ts:32
  const double fl0 = K.GROUND, eave = fl0 + K.FLOORS * FLOOR + K.CORNICE, ridge = H;  // cercleNationalArmees.ts:33
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, cercle_ts::UVq, c, 0); };  // cercleNationalArmees.ts:34
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, cercle_ts::UVq, c, 0); };  // cercleNationalArmees.ts:35
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // cercleNationalArmees.ts:36
  auto wall = [&](const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {  // cercleNationalArmees.ts:37
    if (y1 - y0 < 0.01) return;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * off, y0, a[1] + nz * off}, Q3{b[0] + nx * off, y0, b[1] + nz * off}, Q3{b[0] + nx * off, y1, b[1] + nz * off}, Q3{a[0] + nx * off, y1, a[1] + nz * off}}, Q3{nx, 0, nz}, c);  // cercleNationalArmees.ts:40
  };
  auto strip = [&](const P& a, const P& b, double y, double o0, double o1, const Rgb& c) {  // cercleNationalArmees.ts:42
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * o0, y, a[1] + nz * o0}, Q3{b[0] + nx * o0, y, b[1] + nz * o0}, Q3{b[0] + nx * o1, y, b[1] + nz * o1}, Q3{a[0] + nx * o1, y, a[1] + nz * o1}}, Q3{0, 1, 0}, c);  // cercleNationalArmees.ts:44
  };
  auto at = [&](const P& a, const P& u, double s, double v) -> P { const P nn = nrmOf(a, P{a[0] + u[0], a[1] + u[1]}); return P{a[0] + u[0] * s + nn[0] * v, a[1] + u[1] * s + nn[1] * v}; };  // cercleNationalArmees.ts:46

  // cercleNationalArmees.ts:48 the dome stands on the longest smooth run of short edges (the curved bay), pulled back from the wall
  auto len = [&](int i) -> double { return jsHypot({ring[(i + 1) % n][0] - ring[i][0], ring[(i + 1) % n][1] - ring[i][1]}); };  // cercleNationalArmees.ts:49
  int start = 0;  // cercleNationalArmees.ts:50
  for (int i = 0; i < n; i++) if (len(i) >= K.SHORT) { start = (i + 1) % n; break; }  // cercleNationalArmees.ts:51
  double bestChord = 0;
  int bestMid = 0;  // cercleNationalArmees.ts:52 best = { chord, mid }
  for (int k = 0; k < n;) {  // cercleNationalArmees.ts:53
    const int i = (start + k) % n;
    if (len(i) >= K.SHORT) { k++; continue; }  // cercleNationalArmees.ts:55
    int m = 0;
    while (k + m < n && len((start + k + m) % n) < K.SHORT) m++;  // cercleNationalArmees.ts:57
    const P p0 = ring[i], p1 = ring[(start + k + m) % n];
    const double chord = jsHypot({p1[0] - p0[0], p1[1] - p0[1]});  // cercleNationalArmees.ts:58
    if (chord > bestChord) { bestChord = chord; bestMid = (start + k + m / 2) % n; }  // cercleNationalArmees.ts:59
    k += m;  // cercleNationalArmees.ts:60
  }
  const P dm = ring[bestMid], dn = nrmOf(ring[(bestMid + n - 1) % n], ring[(bestMid + 1) % n]);  // cercleNationalArmees.ts:62 outward at the arc's middle
  const P dc = {dm[0] - dn[0] * K.DOME_IN, dm[1] - dn[1] * K.DOME_IN}, dt = {-dn[1], dn[0]};  // cercleNationalArmees.ts:63 dt is along the facade
  const bool hasDome = bestChord > 4;  // cercleNationalArmees.ts:64

  std::vector<P> inset;  // cercleNationalArmees.ts:66
  for (int i = 0; i < n; i++) {
    const P p = ring[i], pa = ring[(i + n - 1) % n], pb = ring[(i + 1) % n], n1 = nrmOf(pa, p), n2 = nrmOf(p, pb);  // cercleNationalArmees.ts:67
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // cercleNationalArmees.ts:68
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // cercleNationalArmees.ts:69
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // cercleNationalArmees.ts:70
  }
  auto nearDome = [&](double x, double z) -> bool { return hasDome && jsHypot({(x - dc[0]) / K.DOME_ELONG, z - dc[1]}) < K.DOME_R + 0.5 && jsHypot({x - dc[0], z - dc[1]}) < K.DOME_R * K.DOME_ELONG + 1.2; };  // cercleNationalArmees.ts:72

  for (int i = 0; i < n; i++) {  // cercleNationalArmees.ts:74
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});  // cercleNationalArmees.ts:75
    if (l < 0.3) continue;  // cercleNationalArmees.ts:76
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    const P u = {(b[0] - a[0]) / l, (b[1] - a[1]) / l};  // cercleNationalArmees.ts:77
    wall(a, b, 0, eave, stone);  // cercleNationalArmees.ts:78
    wall(a, b, eave - K.CORNICE, eave, stoneLt, 0.35);  // cercleNationalArmees.ts:79
    strip(a, b, eave, 0, 0.35, stoneLt);  // cercleNationalArmees.ts:80
    const P A2 = inset[i], B2 = inset[(i + 1) % n];
    const double rise = ridge - eave;
    const Q3 sl = {nx * rise, K.INSET, nz * rise};
    const double sn0 = jsHypot({sl[0], sl[1], sl[2]}), sn = sn0 == 0 ? 1 : sn0;  // cercleNationalArmees.ts:81
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{sl[0] / sn, sl[1] / sn, sl[2] / sn}, slate);  // cercleNationalArmees.ts:82
    if (l < K.MIN_WALL) continue;  // cercleNationalArmees.ts:83
    const double nb = jsMax(1, jsRound((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // cercleNationalArmees.ts:84
    auto P3 = [&](double s2, double v, double y) -> Q3 { const P p = at(a, u, s2, v); return Q3{p[0], y, p[1]}; };  // cercleNationalArmees.ts:85
    const Q3 N = {nx, 0, nz};  // cercleNationalArmees.ts:86
    // cercleNationalArmees.ts:87 ground storey: rusticated bands with round-headed bays, string course with balustrade over it
    wall(a, b, 0, fl0 - 0.2, stoneDk, K.BAND_OUT);  // cercleNationalArmees.ts:88
    wall(a, b, fl0 - 0.2, fl0 + K.BAL_H * 0.2, stoneLt, 0.3);  // cercleNationalArmees.ts:89
    for (double w = 0; w < nb; w++) {  // cercleNationalArmees.ts:90
      const double c = K.MARGIN + (w + 0.5) * bw, hw = jsMin(K.ARCH_W, bw - 0.9) / 2, y0 = 0.4, ys = fl0 - 1.5 - hw * 0.6, o = K.BAND_OUT + 0.02;  // cercleNationalArmees.ts:91
      const double h2s[2] = {hw + 0.2, hw}, vs[2] = {o, o + 0.04};
      const Rgb cols[2] = {stoneLt, arcGlass};
      for (int e = 0; e < 2; e++) {  // cercleNationalArmees.ts:92
        const double h2 = h2s[e], v = vs[e];
        const Rgb col = cols[e];
        q({P3(c - h2, v, y0), P3(c + h2, v, y0), P3(c + h2, v, ys), P3(c - h2, v, ys)}, N, col);  // cercleNationalArmees.ts:93
        for (double k = 0; k < K.ARCH_SEG; k++) {  // cercleNationalArmees.ts:94
          const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;
          tri(P3(c, v, ys), P3(c + h2 * jsCos(t0), v, ys + h2 * 0.8 * jsSin(t0)), P3(c + h2 * jsCos(t1), v, ys + h2 * 0.8 * jsSin(t1)), N, col);  // cercleNationalArmees.ts:96
        }
      }
    }
    // cercleNationalArmees.ts:100 upper floors: lintelled windows, iron balcony rails on two floors, balustraded string courses
    for (double f = 0; f < K.FLOORS; f++) {  // cercleNationalArmees.ts:101
      const double y = fl0 + f * FLOOR;
      const bool rail = std::find(K.RAIL_FLOORS.begin(), K.RAIL_FLOORS.end(), f) != K.RAIL_FLOORS.end();  // cercleNationalArmees.ts:102
      for (double w = 0; w < nb; w++) {  // cercleNationalArmees.ts:103
        const double c = K.MARGIN + (w + 0.5) * bw, hw = K.WIN_W / 2;  // cercleNationalArmees.ts:104
        wall(at(a, u, c - hw - K.FRAME, 0), at(a, u, c + hw + K.FRAME, 0), y + K.WIN_BOT, y + K.WIN_TOP + K.LINTEL, stoneLt, 0.04);  // cercleNationalArmees.ts:105
        wall(at(a, u, c - hw, 0), at(a, u, c + hw, 0), y + K.WIN_BOT + 0.05, y + K.WIN_TOP, glass, 0.08);  // cercleNationalArmees.ts:106
        if (rail) {  // cercleNationalArmees.ts:107
          wall(at(a, u, c - hw - 0.4, 0), at(a, u, c + hw + 0.4, 0), y + K.WIN_BOT, y + K.WIN_BOT + K.RAIL_H, iron, K.RAIL_OUT);  // cercleNationalArmees.ts:108
          strip(at(a, u, c - hw - 0.4, 0), at(a, u, c + hw + 0.4, 0), y + K.WIN_BOT, 0, K.RAIL_OUT, stoneDk);  // cercleNationalArmees.ts:109
        }
      }
      if (f > 0) wall(a, b, y - 0.1, y + 0.15, stoneLt, 0.15);  // cercleNationalArmees.ts:112 string course
      if (f == K.FLOORS - 1) wall(a, b, eave - K.CORNICE - K.BAL_H, eave - K.CORNICE, stoneLt, 0.12);  // cercleNationalArmees.ts:113 attic balustrade under the cornice
      for (double w = 0; w <= nb; w++) {  // cercleNationalArmees.ts:114
        const double s2 = K.MARGIN + w * bw - K.PILASTER / 2;
        wall(at(a, u, jsMax(0, s2), 0), at(a, u, jsMin(l, s2 + K.PILASTER), 0), y, y + FLOOR, stoneLt, K.PILASTER_OUT);  // cercleNationalArmees.ts:116
      }
    }
    // cercleNationalArmees.ts:119 mansard dormers: round-headed stone frames, glass, slate cheeks and roof
    const double slope = K.INSET / rise;  // cercleNationalArmees.ts:120
    for (double w = 0; w < nb; w += K.DORMER_EVERY) {  // cercleNationalArmees.ts:121
      const double c = K.MARGIN + (w + 0.5) * bw, hw = K.DORMER_W / 2, yb = eave + 0.5, yt = yb + K.DORMER_H, o = jsMax(0.1, K.DORMER_OUT - (yb - eave) * slope);  // cercleNationalArmees.ts:122
      const P cp = at(a, u, c, 0);  // cercleNationalArmees.ts:123
      if (nearDome(cp[0] - nx * 1.5, cp[1] - nz * 1.5)) continue;  // cercleNationalArmees.ts:124
      auto on = [&](double yy) -> double { return -(yy - eave) * slope; };  // cercleNationalArmees.ts:125 slate surface offset at height yy (negative = inward)
      const double f0 = on(yb) + o;  // cercleNationalArmees.ts:126
      q({P3(c - hw, f0, yb), P3(c + hw, f0, yb), P3(c + hw, f0, yt), P3(c - hw, f0, yt)}, N, stoneLt);  // cercleNationalArmees.ts:127
      q({P3(c - hw + 0.18, f0 + 0.03, yb + 0.2), P3(c + hw - 0.18, f0 + 0.03, yb + 0.2), P3(c + hw - 0.18, f0 + 0.03, yt - 0.15), P3(c - hw + 0.18, f0 + 0.03, yt - 0.15)}, N, glass);  // cercleNationalArmees.ts:128
      for (double k = 0; k < 3; k++) {  // cercleNationalArmees.ts:129
        const double t0 = M_PI * k / 3, t1 = M_PI * (k + 1) / 3, ya = yt;  // cercleNationalArmees.ts:130
        tri(P3(c, f0, ya), P3(c + hw * jsCos(t0), f0, ya + hw * 0.8 * jsSin(t0)), P3(c + hw * jsCos(t1), f0, ya + hw * 0.8 * jsSin(t1)), N, stoneLt);  // cercleNationalArmees.ts:131
      }
      for (const double sg : {-1.0, 1.0}) {  // cercleNationalArmees.ts:133 slate cheeks back to the roof
        std::array<Q3, 4> pts = {P3(c + sg * hw, f0, yb), P3(c + sg * hw, on(yt + hw * 0.8), yb + (yt + hw * 0.8 - yb) * 0.0 + (yt - yb) * 0.0), P3(c + sg * hw, on(yt + hw * 0.8), yt + hw * 0.8), P3(c + sg * hw, f0, yt)};  // cercleNationalArmees.ts:134
        if (sg < 0) std::reverse(pts.begin(), pts.end());  // cercleNationalArmees.ts:135
        q(pts, Q3{u[0] * sg, 0, u[1] * sg}, slateDk);  // cercleNationalArmees.ts:136
      }
    }
  }

  // cercleNationalArmees.ts:141 the dome: stone drum with arched windows and statue plinths, an oval slate dome, a balustraded crown and a flagpole
  if (hasDome) {  // cercleNationalArmees.ts:142
    const double S = K.DOME_SIDES, R = K.DOME_R, E = K.DOME_ELONG, y0 = eave - 0.5, y1 = ridge + K.DRUM_H;  // cercleNationalArmees.ts:143
    auto pt = [&](double rr, double k) -> P { const double th = (2 * M_PI * k) / S; return P{dc[0] + dt[0] * rr * E * jsCos(th) + dn[0] * rr * jsSin(th), dc[1] + dt[1] * rr * E * jsCos(th) + dn[1] * rr * jsSin(th)}; };  // cercleNationalArmees.ts:144
    auto r3 = [&](double rr, double y, double k) -> Q3 { const P p = pt(rr, k); return Q3{p[0], y, p[1]}; };  // cercleNationalArmees.ts:145
    auto face = [&](double k) -> Q3 { const double m = (2 * M_PI * (k + 0.5)) / S, cx = jsCos(m) / E, sz = jsSin(m), l = jsHypot({cx, sz}); return Q3{(dt[0] * cx + dn[0] * sz) / l, 0, (dt[1] * cx + dn[1] * sz) / l}; };  // cercleNationalArmees.ts:146
    for (double k = 0; k < S; k++) {  // cercleNationalArmees.ts:147
      const Q3 nm = face(k);  // cercleNationalArmees.ts:148
      q({r3(R, y0, k), r3(R, y0, k + 1), r3(R, y1, k + 1), r3(R, y1, k)}, nm, stone);  // cercleNationalArmees.ts:149
      q({r3(R + 0.3, y1 - 0.5, k), r3(R + 0.3, y1 - 0.5, k + 1), r3(R + 0.3, y1, k + 1), r3(R + 0.3, y1, k)}, nm, stoneLt);  // cercleNationalArmees.ts:150 drum cornice
      q({r3(R + 0.3, y1, k), r3(R + 0.3, y1, k + 1), r3(R, y1 + 0.3, k + 1), r3(R, y1 + 0.3, k)}, Q3{nm[0], 0.6, nm[2]}, stoneLt);  // cercleNationalArmees.ts:151
      if (std::fmod(k, 2) == 0) {  // cercleNationalArmees.ts:152 arched window on every other face
        const P cm = pt(R + 0.06, k + 0.5);
        const double m = (2 * M_PI * (k + 0.5)) / S;  // cercleNationalArmees.ts:153
        const double tx = (-dt[0] * jsSin(m) * E + dn[0] * jsCos(m)), tz = (-dt[1] * jsSin(m) * E + dn[1] * jsCos(m)), tl0 = jsHypot({tx, tz}), tl = tl0 == 0 ? 1 : tl0;  // cercleNationalArmees.ts:154
        const double px = tx / tl, pz = tz / tl, w2 = 0.55, ya = ridge + 0.3, yh = ya + 1.6;  // cercleNationalArmees.ts:155
        q({Q3{cm[0] - px * w2, ya, cm[1] - pz * w2}, Q3{cm[0] + px * w2, ya, cm[1] + pz * w2}, Q3{cm[0] + px * w2, yh, cm[1] + pz * w2}, Q3{cm[0] - px * w2, yh, cm[1] - pz * w2}}, nm, arcGlass);  // cercleNationalArmees.ts:156
        for (double j = 0; j < 3; j++) {  // cercleNationalArmees.ts:157
          const double t0 = M_PI * j / 3, t1 = M_PI * (j + 1) / 3;
          tri(Q3{cm[0], yh, cm[1]}, Q3{cm[0] + px * w2 * jsCos(t0), yh + w2 * 0.9 * jsSin(t0), cm[1] + pz * w2 * jsCos(t0)}, Q3{cm[0] + px * w2 * jsCos(t1), yh + w2 * 0.9 * jsSin(t1), cm[1] + pz * w2 * jsCos(t1)}, nm, arcGlass);  // cercleNationalArmees.ts:159
        }
      }
      // cercleNationalArmees.ts:162 statue plinths on the drum cornice every fifth vertex
      if (std::fmod(k, 5) == 0) {  // cercleNationalArmees.ts:163
        const P p = pt(R + 0.1, k);
        const double sw = 0.4;  // cercleNationalArmees.ts:164
        const double sides[4][4] = {{-sw, -sw, sw, -sw}, {sw, -sw, sw, sw}, {sw, sw, -sw, sw}, {-sw, sw, -sw, -sw}};
        for (const auto& sd : sides) {  // cercleNationalArmees.ts:165
          const double ax = sd[0], az = sd[1], bx = sd[2], bz = sd[3];
          q({Q3{p[0] + ax, y1, p[1] + az}, Q3{p[0] + bx, y1, p[1] + bz}, Q3{p[0] + bx, y1 + 1.8, p[1] + bz}, Q3{p[0] + ax, y1 + 1.8, p[1] + az}}, Q3{(ax + bx) / 2 / sw, 0, (az + bz) / 2 / sw}, stoneLt);  // cercleNationalArmees.ts:166
        }
      }
      // cercleNationalArmees.ts:168 the slate dome: a swelling oval profile, ribs by alternating tone
      const std::array<P, 7> prof = {P{1, 0.3}, P{1.02, 1.3}, P{0.93, 3.0}, P{0.74, 4.6}, P{0.5, 5.7}, P{0.3, 6.3}, P{K.CROWN_W / (2 * R * E) + 0.02, K.DOME_H}};  // cercleNationalArmees.ts:169
      for (size_t j = 0; j + 1 < prof.size(); j++) {  // cercleNationalArmees.ts:170
        const double r0 = prof[j][0], h0 = prof[j][1], r1 = prof[j + 1][0], h1 = prof[j + 1][1];
        const Q3 dn2 = {nm[0] * (h1 - h0), (r0 - r1) * R, nm[2] * (h1 - h0)};
        const double dl0 = jsHypot({dn2[0], dn2[1], dn2[2]}), dl = dl0 == 0 ? 1 : dl0;  // cercleNationalArmees.ts:171
        q({r3(R * r0, y1 + h0, k), r3(R * r0, y1 + h0, k + 1), r3(R * r1, y1 + h1, k + 1), r3(R * r1, y1 + h1, k)}, Q3{dn2[0] / dl, dn2[1] / dl, dn2[2] / dl}, std::fmod(k, 2) != 0 ? slate : slateDk);  // cercleNationalArmees.ts:172
      }
    }
    // cercleNationalArmees.ts:175 balustraded crown: a stone square with corner statues, then the mast and flag
    const double yc = y1 + K.DOME_H, cw = K.CROWN_W / 2;  // cercleNationalArmees.ts:176
    const std::array<P, 4> cp = {P{-cw, -cw}, P{cw, -cw}, P{cw, cw}, P{-cw, cw}};  // cercleNationalArmees.ts:177
    for (int j = 0; j < 4; j++) {  // cercleNationalArmees.ts:178
      const double x0 = cp[j][0], z0 = cp[j][1], x1 = cp[(j + 1) % 4][0], z1 = cp[(j + 1) % 4][1];
      const Q3 nz = {(x0 + x1) / 2 / cw, 0, (z0 + z1) / 2 / cw};  // cercleNationalArmees.ts:179
      q({Q3{dc[0] + x0, yc, dc[1] + z0}, Q3{dc[0] + x1, yc, dc[1] + z1}, Q3{dc[0] + x1, yc + K.CROWN_H, dc[1] + z1}, Q3{dc[0] + x0, yc + K.CROWN_H, dc[1] + z0}}, nz, stoneLt);  // cercleNationalArmees.ts:180
      q({Q3{dc[0] + x0 * 0.9, yc + K.CROWN_H, dc[1] + z0 * 0.9}, Q3{dc[0] + x1 * 0.9, yc + K.CROWN_H, dc[1] + z1 * 0.9}, Q3{dc[0] + x1 * 0.9, yc + K.CROWN_H + 0.2, dc[1] + z1 * 0.9}, Q3{dc[0] + x0 * 0.9, yc + K.CROWN_H + 0.2, dc[1] + z0 * 0.9}}, nz, stoneDk);  // cercleNationalArmees.ts:181
    }
    q({Q3{dc[0] - cw, yc + K.CROWN_H, dc[1] - cw}, Q3{dc[0] - cw, yc + K.CROWN_H, dc[1] + cw}, Q3{dc[0] + cw, yc + K.CROWN_H, dc[1] + cw}, Q3{dc[0] + cw, yc + K.CROWN_H, dc[1] - cw}}, Q3{0, 1, 0}, stoneDk);  // cercleNationalArmees.ts:183
    const double mx = 0.07, ym = yc + K.CROWN_H;  // cercleNationalArmees.ts:184
    const double msides[4][4] = {{-mx, -mx, mx, -mx}, {mx, -mx, mx, mx}, {mx, mx, -mx, mx}, {-mx, mx, -mx, -mx}};
    for (const auto& sd : msides) {  // cercleNationalArmees.ts:185
      const double ax = sd[0], az = sd[1], bx = sd[2], bz = sd[3];
      q({Q3{dc[0] + ax, ym, dc[1] + az}, Q3{dc[0] + bx, ym, dc[1] + bz}, Q3{dc[0] + bx, ym + K.MAST_H, dc[1] + bz}, Q3{dc[0] + ax, ym + K.MAST_H, dc[1] + az}}, Q3{(ax + bx) / 2 / mx, 0, (az + bz) / 2 / mx}, iron);  // cercleNationalArmees.ts:186
    }
    const double ft = ym + K.MAST_H, fw = K.FLAG_W / 3, fx = dt[0], fz = dt[1];  // cercleNationalArmees.ts:187
    const Rgb flagCols[3] = {blue, white, red};
    for (int j = 0; j < 3; j++) {  // cercleNationalArmees.ts:188
      const Rgb c = flagCols[j];
      const double s0 = j * fw + mx, s1 = (j + 1) * fw + mx;  // cercleNationalArmees.ts:189
      for (const double sg : {1.0, -1.0}) {  // cercleNationalArmees.ts:190
        std::array<Q3, 4> pts = {Q3{dc[0] + fx * s0, ft - K.FLAG_H, dc[1] + fz * s0}, Q3{dc[0] + fx * s1, ft - K.FLAG_H, dc[1] + fz * s1}, Q3{dc[0] + fx * s1, ft, dc[1] + fz * s1}, Q3{dc[0] + fx * s0, ft, dc[1] + fz * s0}};  // cercleNationalArmees.ts:191
        if (!(sg > 0)) std::reverse(pts.begin(), pts.end());
        q(pts, Q3{-fz * sg, 0, fx * sg}, c);  // cercleNationalArmees.ts:192
      }
    }
  }

  // cercleNationalArmees.ts:197 flat zinc roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // cercleNationalArmees.ts:198
  int guard = 0;  // cercleNationalArmees.ts:199
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // cercleNationalArmees.ts:200
  while (idx.size() > 3 && guard++ < 600) {  // cercleNationalArmees.ts:201
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // cercleNationalArmees.ts:203
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];  // cercleNationalArmees.ts:204
      if (cross(a, b, c) <= 1e-9) continue;  // cercleNationalArmees.ts:205
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // cercleNationalArmees.ts:206
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // cercleNationalArmees.ts:207
    }
    if (!cut) break;  // cercleNationalArmees.ts:209
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // cercleNationalArmees.ts:211
}
}  // namespace geo
