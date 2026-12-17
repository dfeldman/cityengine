// paris/commercial1/felixPotin.ts — Felix Potin building, Paris, whole file. Line-by-line; `// felixPotin.ts:N` tags.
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

namespace potin_ts {  // felixPotin.ts's file-local names
using P = std::array<double, 2>;  // felixPotin.ts:11
using Q3 = V3;
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // felixPotin.ts:12
// felixPotin.ts:14
struct PotinConst {
  double GROUND, MEZZ, FLOORS, CORNICE, ATTIC, INSET, EAVE_FRAC;  // storey heights, metres
  double BAY, MARGIN, MIN_WALL, WIN_W, WIN_BOT, WIN_TOP, FRAME, LINTEL;
  double RAIL_OUT, RAIL_H, PILASTER, PILASTER_OUT;
  std::array<double, 2> BALCONY_FLOORS;
  double SHOP_TOP, CANOPY_Y, CANOPY_OUT, CANOPY_H, BAND_OUT, ARCH_W, ARCH_SEG;
  double TOWER_R, TOWER_SIDES, TOWER_SINK, TOWER_RISE, DOME_H, LANTERN_W, LANTERN_H, SPIRE_H;
};
inline const PotinConst POTIN = {5.4, 3.6, 4, 0.45, 1.6, 1.4, 0.74, 3.3, 1.0, 3, 1.15, 0.1, 2.2, 0.15, 0.25, 0.45, 0.95, 0.45, 0.1, {1, 3}, 4.2, 4.5, 1.6, 0.35, 0.08, 2.0, 5, 4.6, 12, 1.2, 2.6, 3.0, 0.9, 1.5, 1.0};
// felixPotin.ts:23
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
}  // namespace potin_ts

// felixPotin.ts:25 — felixPotin: shopfronts under a canopy, arched mezzanine, balconied floors, zinc mansard and a corbelled corner tower with dome
inline void felixPotin(MeshBuilder& out, const Fit& fit) {
  using potin_ts::P;
  using potin_ts::Q3;
  const potin_ts::PotinConst& K = potin_ts::POTIN;  // felixPotin.ts:26
  const double H = fit.height;  // felixPotin.ts:26
  const Rgb stone = hex("#dccb9f"), stoneLt = hex("#ebdfbd"), stoneDk = hex("#b8a780"), glass = hex("#3a4652"), shopGlass = hex("#5d6a70"), iron = hex("#22262a"), canopy = hex("#6e6a5a"), zinc = hex("#7d8387"), roofFlat = hex("#7a7f82"), gold = hex("#b08a3e"), blind = hex("#c5d0c0");  // felixPotin.ts:27
  std::vector<P> raw;  // felixPotin.ts:28
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = potin_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // felixPotin.ts:29
  const int n = (int)ring.size();  // felixPotin.ts:30
  const double FLOOR = (H * K.EAVE_FRAC - K.GROUND - K.MEZZ - K.CORNICE) / K.FLOORS;  // felixPotin.ts:31
  const double fl0 = K.GROUND + K.MEZZ;  // felixPotin.ts:32
  const double eave = fl0 + K.FLOORS * FLOOR + K.CORNICE;  // felixPotin.ts:33
  const double ridge = eave + K.ATTIC;  // felixPotin.ts:34
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, potin_ts::UVq, c, 0); };  // felixPotin.ts:35
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, potin_ts::UVq, c, 0); };  // felixPotin.ts:36
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // felixPotin.ts:37
  auto wall = [&](const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {  // felixPotin.ts:38
    if (y1 - y0 < 0.01) return;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * off, y0, a[1] + nz * off}, Q3{b[0] + nx * off, y0, b[1] + nz * off}, Q3{b[0] + nx * off, y1, b[1] + nz * off}, Q3{a[0] + nx * off, y1, a[1] + nz * off}}, Q3{nx, 0, nz}, c);
  };
  auto strip = [&](const P& a, const P& b, double y, double o0, double o1, const Rgb& c) {  // felixPotin.ts:43
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * o0, y, a[1] + nz * o0}, Q3{b[0] + nx * o0, y, b[1] + nz * o0}, Q3{b[0] + nx * o1, y, b[1] + nz * o1}, Q3{a[0] + nx * o1, y, a[1] + nz * o1}}, Q3{0, 1, 0}, c);
  };
  auto at = [&](const P& a, const P& u, double s, double v) -> P { const P nn = nrmOf(a, P{a[0] + u[0], a[1] + u[1]}); return P{a[0] + u[0] * s + nn[0] * v, a[1] + u[1] * s + nn[1] * v}; };  // felixPotin.ts:47

  // felixPotin.ts:49 the corner tower stands on the edge that turns hardest at both ends (the chamfer)
  auto turn = [&](int i) -> double {  // felixPotin.ts:50
    const P a = ring[(i + n - 1) % n], b = ring[i], c = ring[(i + 1) % n];
    const double d1 = jsAtan2(b[1] - a[1], b[0] - a[0]), d2 = jsAtan2(c[1] - b[1], c[0] - b[0]);
    double d = std::fabs(d2 - d1); if (d > M_PI) d = 2 * M_PI - d;
    return d;
  };
  int tv = 0; double tb = -1;  // felixPotin.ts:51
  for (int i = 0; i < n; i++) { const double s = turn((i + n - 1) % n) + turn(i) + turn((i + 1) % n); if (s > tb) { tb = s; tv = i; } }  // felixPotin.ts:52
  const P tp = ring[tv], e1 = nrmOf(ring[(tv + n - 1) % n], tp), e2 = nrmOf(tp, ring[(tv + 1) % n]);  // felixPotin.ts:53
  const double tl0 = jsHypot({e1[0] + e2[0], e1[1] + e2[1]}), tl = tl0 == 0 ? 1 : tl0;
  const P tn = {(e1[0] + e2[0]) / tl, (e1[1] + e2[1]) / tl};  // felixPotin.ts:54
  const P tc = {tp[0] - tn[0] * (K.TOWER_R - K.TOWER_SINK), tp[1] - tn[1] * (K.TOWER_R - K.TOWER_SINK)};  // felixPotin.ts:55

  std::vector<P> inset;  // felixPotin.ts:57
  for (int i = 0; i < n; i++) {
    const P p = ring[i], pa = ring[(i + n - 1) % n], pb = ring[(i + 1) % n];
    const P n1 = nrmOf(pa, p), n2 = nrmOf(p, pb);  // felixPotin.ts:59
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // felixPotin.ts:60
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // felixPotin.ts:61
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // felixPotin.ts:62
  }

  for (int i = 0; i < n; i++) {  // felixPotin.ts:65
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 0.3) continue;  // felixPotin.ts:67
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;
    const P u = {ux, uz};  // felixPotin.ts:68
    wall(a, b, 0, eave, stone);  // felixPotin.ts:69
    wall(a, b, K.GROUND - 0.5, K.GROUND + 0.2, stoneLt, K.BAND_OUT + 0.1);  // felixPotin.ts:70 carved band over the shopfronts
    wall(a, b, fl0 - 0.2, fl0 + 0.15, stoneLt, 0.2);  // felixPotin.ts:71 string course under the first floor
    wall(a, b, eave - K.CORNICE, eave, stoneLt, 0.25);  // felixPotin.ts:72
    strip(a, b, eave, 0, 0.25, stoneLt);  // felixPotin.ts:73
    const P A2 = inset[i], B2 = inset[(i + 1) % n];
    const double rise = ridge - eave;
    const Q3 sl = {nx * rise, K.INSET, nz * rise};  // felixPotin.ts:74
    const double sn0 = jsHypot({sl[0], sl[1], sl[2]}), sn = sn0 == 0 ? 1 : sn0;  // felixPotin.ts:75
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{sl[0] / sn, sl[1] / sn, sl[2] / sn}, zinc);  // felixPotin.ts:76
    if (l < K.MIN_WALL) continue;  // felixPotin.ts:77
    const double nb = jsMax(1, jsRound((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // felixPotin.ts:78
    auto P3 = [&](double s, double v, double y) -> Q3 { const P p = at(a, u, s, v); return Q3{p[0], y, p[1]}; };  // felixPotin.ts:79
    // felixPotin.ts:80 shopfront: tall glazing between stone piers, a canopy over it
    wall(a, b, 0, K.SHOP_TOP, stoneDk, K.BAND_OUT);  // felixPotin.ts:81
    for (double w = 0; w < nb; w++) {  // felixPotin.ts:82
      const double c = K.MARGIN + (w + 0.5) * bw, hw = bw / 2 - 0.35;
      wall(at(a, u, c - hw, 0), at(a, u, c + hw, 0), 0.3, K.SHOP_TOP - 0.2, shopGlass, K.BAND_OUT + 0.04);  // felixPotin.ts:84
      wall(at(a, u, c - 0.04, 0), at(a, u, c + 0.04, 0), 0.3, K.SHOP_TOP - 0.2, iron, K.BAND_OUT + 0.06);  // felixPotin.ts:85
    }
    const P cl = at(a, u, 0.3, 0), cr = at(a, u, l - 0.3, 0);  // felixPotin.ts:87
    wall(cl, cr, K.CANOPY_Y, K.CANOPY_Y + K.CANOPY_H, canopy, K.CANOPY_OUT);  // felixPotin.ts:88
    strip(cl, cr, K.CANOPY_Y + K.CANOPY_H, 0, K.CANOPY_OUT, canopy);  // felixPotin.ts:89
    strip(cl, cr, K.CANOPY_Y, 0, K.CANOPY_OUT, iron);  // felixPotin.ts:90
    // felixPotin.ts:91 mezzanine: arched windows between stone piers
    for (double w = 0; w < nb; w++) {  // felixPotin.ts:92
      const double c = K.MARGIN + (w + 0.5) * bw, hw = jsMin(K.ARCH_W, bw - 0.7) / 2, y0 = K.GROUND + 0.5, ys = K.GROUND + K.MEZZ - 1.0 - hw * 0.5, o = K.BAND_OUT + 0.02;  // felixPotin.ts:93
      struct Ring { double h2, v; Rgb col; };
      for (const Ring& rg : {Ring{hw + 0.12, o, stoneLt}, Ring{hw, o + 0.03, blind}}) {  // felixPotin.ts:94
        const double h2 = rg.h2, v = rg.v; const Rgb col = rg.col;
        q({P3(c - h2, v, y0), P3(c + h2, v, y0), P3(c + h2, v, ys), P3(c - h2, v, ys)}, Q3{nx, 0, nz}, col);  // felixPotin.ts:95
        for (double k = 0; k < K.ARCH_SEG; k++) {  // felixPotin.ts:96
          const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;  // felixPotin.ts:97
          tri(P3(c, v, ys), P3(c + h2 * jsCos(t0), v, ys + h2 * 0.8 * jsSin(t0)), P3(c + h2 * jsCos(t1), v, ys + h2 * 0.8 * jsSin(t1)), Q3{nx, 0, nz}, col);  // felixPotin.ts:98
        }
      }
    }
    // felixPotin.ts:103 upper floors
    for (double f = 0; f < K.FLOORS; f++) {  // felixPotin.ts:104
      const double y = fl0 + f * FLOOR;
      const bool bal = f == K.BALCONY_FLOORS[0] || f == K.BALCONY_FLOORS[1];  // felixPotin.ts:105
      for (double w = 0; w < nb; w++) {  // felixPotin.ts:106
        const double c = K.MARGIN + (w + 0.5) * bw, s0 = c - K.WIN_W / 2 - K.FRAME, s1 = c + K.WIN_W / 2 + K.FRAME;  // felixPotin.ts:107
        wall(at(a, u, s0, 0), at(a, u, s1, 0), y + K.WIN_BOT, y + K.WIN_TOP + K.LINTEL, stoneLt, 0.04);  // felixPotin.ts:108
        wall(at(a, u, c - K.WIN_W / 2, 0), at(a, u, c + K.WIN_W / 2, 0), y + K.WIN_BOT + 0.05, y + K.WIN_TOP, glass, 0.08);  // felixPotin.ts:109
        const double rb = bal ? K.RAIL_OUT : 0.15, rl = bal ? 0.9 : 0.15;  // felixPotin.ts:110
        wall(at(a, u, c - K.WIN_W / 2 - rl, 0), at(a, u, c + K.WIN_W / 2 + rl, 0), y + K.WIN_BOT, y + K.WIN_BOT + K.RAIL_H, iron, rb);  // felixPotin.ts:111
        if (bal) strip(at(a, u, c - K.WIN_W / 2 - rl, 0), at(a, u, c + K.WIN_W / 2 + rl, 0), y + K.WIN_BOT, 0, rb, stoneDk);  // felixPotin.ts:112
      }
      for (double w = 0; w <= nb; w++) {  // felixPotin.ts:114
        const double s = K.MARGIN + w * bw - K.PILASTER / 2;
        wall(at(a, u, jsMax(0, s), 0), at(a, u, jsMin(l, s + K.PILASTER), 0), y, y + FLOOR, stoneLt, K.PILASTER_OUT);  // felixPotin.ts:116
      }
    }
  }

  // felixPotin.ts:121 the corner tower: a corbelled drum with a balcony ring per tier, a stone dome and a lantern
  const double S = K.TOWER_SIDES, R = K.TOWER_R, yt = eave + K.TOWER_RISE;  // felixPotin.ts:122
  auto pt = [&](double rr, double k) -> P { return P{tc[0] + rr * jsCos((2 * M_PI * k) / S), tc[1] + rr * jsSin((2 * M_PI * k) / S)}; };  // felixPotin.ts:123
  auto ring3 = [&](double rr, double y, double k) -> Q3 { const P p = pt(rr, k); return Q3{p[0], y, p[1]}; };  // felixPotin.ts:124
  auto face = [&](double k) -> Q3 { const double m = (2 * M_PI * (k + 0.5)) / S; return Q3{jsCos(m), 0, jsSin(m)}; };  // felixPotin.ts:125
  const double sideW = 2 * R * jsSin(M_PI / S);  // felixPotin.ts:126
  for (double k = 0; k < S; k++) {  // felixPotin.ts:127
    const Q3 nm = face(k);
    const double mid = (2 * M_PI * (k + 0.5)) / S;  // felixPotin.ts:128
    const bool onFront = nm[0] * tn[0] + nm[2] * tn[1] > -0.2;  // felixPotin.ts:129 skip the faces buried in the building
    if (!onFront) continue;  // felixPotin.ts:130
    q({ring3(R, fl0, k), ring3(R, fl0, k + 1), ring3(R, yt, k + 1), ring3(R, yt, k)}, nm, stone);  // felixPotin.ts:131
    q({ring3(R + 0.15, eave - K.CORNICE, k), ring3(R + 0.15, eave - K.CORNICE, k + 1), ring3(R + 0.15, eave, k + 1), ring3(R + 0.15, eave, k)}, nm, stoneLt);  // felixPotin.ts:132
    // felixPotin.ts:133 corbels: a flared ring below the first floor
    q({ring3(R - 0.6, fl0 - 0.8, k), ring3(R - 0.6, fl0 - 0.8, k + 1), ring3(R + 0.2, fl0, k + 1), ring3(R + 0.2, fl0, k)}, Q3{nm[0], -0.4, nm[2]}, stoneDk);  // felixPotin.ts:134
    const double px = jsCos(mid + M_PI / 2), pz = jsSin(mid + M_PI / 2);  // felixPotin.ts:135
    for (double f = 0; f < K.FLOORS + 1; f++) {  // felixPotin.ts:136
      const double y = fl0 + f * FLOOR, top = f == K.FLOORS ? yt - 1.2 : y + FLOOR;  // felixPotin.ts:137
      if (top - y < 1.8) continue;  // felixPotin.ts:138
      const P c = pt(R + 0.08, k + 0.5);  // felixPotin.ts:139
      const double w2 = jsMin(0.6, sideW * 0.2);  // felixPotin.ts:140
      q({Q3{c[0] - px * w2, y + 0.4, c[1] - pz * w2}, Q3{c[0] + px * w2, y + 0.4, c[1] + pz * w2}, Q3{c[0] + px * w2, jsMin(y + 2.3, top - 0.3), c[1] + pz * w2}, Q3{c[0] - px * w2, jsMin(y + 2.3, top - 0.3), c[1] - pz * w2}}, nm, glass);  // felixPotin.ts:141
      if (std::fmod(f, 2) == 1 || f == K.FLOORS) {  // felixPotin.ts:142 balcony bands round the drum
        const double rr = R + 0.5;
        q({ring3(rr, y + 0.1, k), ring3(rr, y + 0.1, k + 1), ring3(rr, y + 1.0, k + 1), ring3(rr, y + 1.0, k)}, nm, iron);  // felixPotin.ts:144
        q({ring3(R, y + 0.1, k), ring3(rr, y + 0.1, k), ring3(rr, y + 0.1, k + 1), ring3(R, y + 0.1, k + 1)}, Q3{0, -1, 0}, stoneDk);  // felixPotin.ts:145
      }
    }
    // felixPotin.ts:148 dome (stone, a flattened bulb), eaves ring at the top of the drum
    q({ring3(R + 0.3, yt, k), ring3(R + 0.3, yt, k + 1), ring3(R * 0.95, yt + 0.5, k + 1), ring3(R * 0.95, yt + 0.5, k)}, Q3{nm[0], 0.5, nm[2]}, stoneLt);  // felixPotin.ts:149
    const std::array<P, 6> prof = {P{0.95, 0.5}, P{1.0, 0.45}, P{0.9, 1.2}, P{0.65, 2.0}, P{0.35, 2.6}, P{0.12, K.DOME_H}};  // felixPotin.ts:150
    for (size_t j = 0; j + 1 < prof.size(); j++) {  // felixPotin.ts:151
      const double r0 = prof[j][0], h0 = prof[j][1], r1 = prof[j + 1][0], h1 = prof[j + 1][1], sl2 = (r0 - r1) * R;  // felixPotin.ts:152
      const Q3 dn = {nm[0] * (h1 - h0), sl2, nm[2] * (h1 - h0)};
      const double dl0 = jsHypot({dn[0], dn[1], dn[2]}), dl = dl0 == 0 ? 1 : dl0;  // felixPotin.ts:153
      q({ring3(R * r0, yt + h0, k), ring3(R * r0, yt + h0, k + 1), ring3(R * r1, yt + h1, k + 1), ring3(R * r1, yt + h1, k)}, Q3{dn[0] / dl, dn[1] / dl, dn[2] / dl}, j % 2 ? stone : stoneLt);  // felixPotin.ts:154
    }
  }
  // felixPotin.ts:157 lantern and finial on top
  const double yd = yt + K.DOME_H, lw = K.LANTERN_W / 2;  // felixPotin.ts:158
  const std::array<P, 4> lp = {P{-lw, -lw}, P{lw, -lw}, P{lw, lw}, P{-lw, lw}};  // felixPotin.ts:159
  for (int j = 0; j < 4; j++) {  // felixPotin.ts:160
    const double x0 = lp[j][0], z0 = lp[j][1], x1 = lp[(j + 1) % 4][0], z1 = lp[(j + 1) % 4][1];
    q({Q3{tc[0] + x0, yd, tc[1] + z0}, Q3{tc[0] + x1, yd, tc[1] + z1}, Q3{tc[0] + x1, yd + K.LANTERN_H, tc[1] + z1}, Q3{tc[0] + x0, yd + K.LANTERN_H, tc[1] + z0}}, Q3{(x0 + x1) / 2 / lw, 0, (z0 + z1) / 2 / lw}, j % 2 ? gold : stoneLt);  // felixPotin.ts:162
    tri(Q3{tc[0] + x0, yd + K.LANTERN_H, tc[1] + z0}, Q3{tc[0] + x1, yd + K.LANTERN_H, tc[1] + z1}, Q3{tc[0], yd + K.LANTERN_H + K.SPIRE_H, tc[1]}, Q3{(x0 + x1) / 2 / lw, 0.6, (z0 + z1) / 2 / lw}, stoneDk);  // felixPotin.ts:163
  }

  // felixPotin.ts:166 flat zinc roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // felixPotin.ts:167
  int guard = 0;  // felixPotin.ts:168
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // felixPotin.ts:169
  while (idx.size() > 3 && guard++ < 400) {  // felixPotin.ts:170
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // felixPotin.ts:172
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];
      if (cross(a, b, c) <= 1e-9) continue;  // felixPotin.ts:174
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // felixPotin.ts:175
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // felixPotin.ts:176
    }
    if (!cut) break;  // felixPotin.ts:178
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // felixPotin.ts:180
}
}  // namespace geo
