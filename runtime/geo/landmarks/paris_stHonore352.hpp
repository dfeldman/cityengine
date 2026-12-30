// paris/commercial1/stHonore352.ts — 352 rue Saint-Honore, Paris 1er, whole file. Line-by-line; `// stHonore352.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"

namespace geo {

namespace sth352_ts {  // stHonore352.ts's file-local names
using P = std::array<double, 2>;  // stHonore352.ts:12
using Q3 = V3;
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // stHonore352.ts:13
// stHonore352.ts:15
struct Const352 {
  std::array<double, 4> FLOORS;  // ground, piano nobile, two upper floors: relative heights
  double CORNICE, MANSARD, INSET, EAVE_FRAC;
  double STREET_NZ;  // an edge faces the street when its outward normal's local z is below this
  double BAY;  // window spacing
  double DOOR_AT, DOOR_W, DOOR_H;  // door centre as a fraction of the street front, width and height of the arch's crown
  std::array<double, 2> SHOP_L, SHOP_R;  // shopfronts as fractions of the front: [from, to] (right one starts after the door)
  double WIN_W, WIN_BOT, WIN_TOP, FRAME, RAIL_H, RAIL_OUT, SLAB_OUT, ARCH_SEG;
  double DORMER_W, DORMER_H, BAND_OUT;
};
inline const Const352 STHONORE352 = {{1.3, 1.05, 0.9, 0.85}, 0.5, 4.0, 2.2, 0.8, -0.8, 2.9, 0.36, 2.5, 3.7, {0.35, 2.9}, {0.62, 0.99}, 1.05, 0.15, 2.5, 0.14, 0.95, 0.3, 0.45, 8, 0.9, 1.5, 0.06};
// stHonore352.ts:25
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
}  // namespace sth352_ts

// stHonore352.ts:27 — stHonore352: street front with an arched blue door between two shopfronts, scroll balcony, slate mansard
inline void stHonore352(MeshBuilder& out, const Fit& fit) {
  using sth352_ts::P;
  using sth352_ts::Q3;
  const sth352_ts::Const352& K = sth352_ts::STHONORE352;  // stHonore352.ts:28
  const double H = fit.height;  // stHonore352.ts:28
  const Rgb stone = hex("#d8be88"), stoneLt = hex("#e6d5a8"), stoneDk = hex("#bba374"), party = hex("#b8aa90"), glass = hex("#46586a"), shopGlass = hex("#2f3a44");  // stHonore352.ts:29
  const Rgb door = hex("#1d2c48"), iron = hex("#33505e"), slate = hex("#4f5560"), slateLt = hex("#5d6470"), roofFlat = hex("#6c7176"), timber = hex("#6a2418"), awning = hex("#a8221c"), gold = hex("#d6b04a");  // stHonore352.ts:30
  std::vector<P> raw;  // stHonore352.ts:31
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = sth352_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // stHonore352.ts:32
  const int n = (int)ring.size();  // stHonore352.ts:33
  double sumW = 0; for (const double v : K.FLOORS) sumW = sumW + v;  // stHonore352.ts:34
  std::vector<double> fh;  // stHonore352.ts:35
  for (const double w : K.FLOORS) fh.push_back(w * (H * K.EAVE_FRAC - K.CORNICE) / sumW);
  std::vector<double> fy = {0};  // stHonore352.ts:36 floor levels, last = eave base
  for (const double h : fh) fy.push_back(fy.back() + h);
  const double eave = fy.back() + K.CORNICE, ridge = eave + K.MANSARD, fl0 = fh[0];  // stHonore352.ts:37
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, sth352_ts::UVq, c, 0); };  // stHonore352.ts:38
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, sth352_ts::UVq, c, 0); };  // stHonore352.ts:39
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // stHonore352.ts:40
  auto faces = [&](int i) -> bool { const P a = ring[i], b = ring[(i + 1) % n]; return jsHypot({b[0] - a[0], b[1] - a[1]}) > 2 && nrmOf(a, b)[1] < K.STREET_NZ; };  // stHonore352.ts:41
  // stHonore352.ts:42 only the longest run of -z-facing edges is the street front (courtyard returns face -z too)
  auto elen = [&](int i) -> double { return jsHypot({ring[(i + 1) % n][0] - ring[i][0], ring[(i + 1) % n][1] - ring[i][1]}); };  // stHonore352.ts:43
  std::set<int> street;  // stHonore352.ts:44
  {  // stHonore352.ts:45
    double best = 0;
    for (int i = 0; i < n; i++) {
      if (!faces(i) || faces((i + n - 1) % n)) continue;
      std::vector<int> run = {i};
      while (faces((run.back() + 1) % n) && (int)run.size() < n) run.push_back((run.back() + 1) % n);
      double t = 0; for (const int e : run) t = t + elen(e);
      if (t > best) { best = t; street.clear(); for (const int e : run) street.insert(e); }
    }
  }
  auto isStreet = [&](int i) -> bool { return street.count(i) > 0; };  // stHonore352.ts:46

  // stHonore352.ts:48 inset only where the mansard stands: vertices on street edges move in along their normals
  std::vector<P> inset;
  for (int i = 0; i < n; i++) {  // stHonore352.ts:49
    const P p = ring[i];
    const bool e0 = isStreet((i + n - 1) % n), e1 = isStreet(i);
    const P n1 = nrmOf(ring[(i + n - 1) % n], p), n2 = nrmOf(p, ring[(i + 1) % n]);  // stHonore352.ts:51
    if (!e0 && !e1) { inset.push_back(P{p[0], p[1]}); continue; }  // stHonore352.ts:52
    if (e0 && !e1) { inset.push_back(P{p[0] - n1[0] * K.INSET, p[1] - n1[1] * K.INSET}); continue; }  // stHonore352.ts:53
    if (!e0 && e1) { inset.push_back(P{p[0] - n2[0] * K.INSET, p[1] - n2[1] * K.INSET}); continue; }  // stHonore352.ts:54
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // stHonore352.ts:55
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // stHonore352.ts:56
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // stHonore352.ts:57
  }

  for (int i = 0; i < n; i++) {  // stHonore352.ts:60
    if (isStreet(i) && isStreet((i + n - 1) % n)) continue;  // stHonore352.ts:61 a later edge of a run: drawn with the run's first
    int j = i;  // stHonore352.ts:62 a run of street edges (the kink at a cadastre vertex is a few centimetres) is one facade along its chord
    if (isStreet(i)) while (isStreet((j + 1) % n) && (j + 1) % n != i) j++;  // stHonore352.ts:63
    const P a = ring[i], b = ring[(j + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});  // stHonore352.ts:64
    if (l < 0.05) continue;  // stHonore352.ts:65
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;  // stHonore352.ts:66
    auto P3 = [&](double s, double v, double y) -> Q3 { return Q3{a[0] + ux * s + nx * v, y, a[1] + uz * s + nz * v}; };  // stHonore352.ts:67
    auto wl = [&](double s0, double s1, double y0, double y1, const Rgb& c, double v = 0) { if (y1 - y0 > 0.005 && s1 > s0) q({P3(s0, v, y0), P3(s1, v, y0), P3(s1, v, y1), P3(s0, v, y1)}, Q3{nx, 0, nz}, c); };  // stHonore352.ts:68
    auto sl = [&](double s0, double s1, double y, double v0, double v1, const Rgb& c) { q({P3(s0, v0, y), P3(s1, v0, y), P3(s1, v1, y), P3(s0, v1, y)}, Q3{0, 1, 0}, c); };  // stHonore352.ts:69
    if (!isStreet(i)) {  // stHonore352.ts:70 party wall or side return: plain, to the roof line
      wl(0, l, 0, ridge, party);
      continue;
    }
    wl(0, l, 0, eave, stone);  // stHonore352.ts:74
    wl(0, l, eave - K.CORNICE, eave, stoneLt, 0.26); sl(0, l, eave, 0, 0.26, stoneLt);  // stHonore352.ts:75
    wl(0, l, fl0 - 0.12, fl0 + 0.2, stoneLt, 0.1);  // stHonore352.ts:76 string course over the shops
    const P A2 = inset[i], B2 = inset[(j + 1) % n];
    const double rise = ridge - eave, k1 = 0.78, k2 = 0.52;  // stHonore352.ts:77
    const P mA = {a[0] + (A2[0] - a[0]) * k2, a[1] + (A2[1] - a[1]) * k2}, mB = {b[0] + (B2[0] - b[0]) * k2, b[1] + (B2[1] - b[1]) * k2};
    const double ym = eave + rise * k1;  // stHonore352.ts:78
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{mB[0], ym, mB[1]}, Q3{mA[0], ym, mA[1]}}, Q3{nx, 0.4, nz}, slate);  // stHonore352.ts:79
    q({Q3{mA[0], ym, mA[1]}, Q3{mB[0], ym, mB[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{0, 1, 0}, slateLt);  // stHonore352.ts:80
    tri(Q3{a[0], eave, a[1]}, Q3{a[0], ridge, a[1]}, Q3{A2[0], ridge, A2[1]}, Q3{-ux, 0, -uz}, slate);  // stHonore352.ts:81 close the slope's ends against the party walls
    tri(Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{b[0], ridge, b[1]}, Q3{ux, 0, uz}, slate);  // stHonore352.ts:82
    wl(0, l, ridge, ridge + 0.4, iron, -K.INSET * 0.9);  // stHonore352.ts:83

    // stHonore352.ts:85 ground floor: arched blue door between two shopfronts
    const double dc = l * K.DOOR_AT, dw = K.DOOR_W / 2, spr = K.DOOR_H - dw;  // stHonore352.ts:86 arch springs at spr
    wl(0, l, 0, fl0 - 0.12, stoneDk, K.BAND_OUT);  // stHonore352.ts:87
    auto shop = [&](double s0, double s1, const Rgb& c, bool withAwning) {  // stHonore352.ts:88
      if (s1 - s0 < 0.5) return;
      wl(s0, s1, 0.3, fl0 - 1.1, shopGlass, K.BAND_OUT + 0.04);  // stHonore352.ts:90
      wl(s0 - 0.15, s0, 0, fl0 - 0.2, c, K.BAND_OUT + 0.08); wl(s1, s1 + 0.15, 0, fl0 - 0.2, c, K.BAND_OUT + 0.08);  // stHonore352.ts:91 jambs
      wl(s0 - 0.15, s1 + 0.15, 0, 0.3, c, K.BAND_OUT + 0.08);  // stHonore352.ts:92 stall riser
      wl(s0 - 0.15, s1 + 0.15, fl0 - 1.1, fl0 - 0.2, c, K.BAND_OUT + 0.08);  // stHonore352.ts:93 fascia
      if (withAwning) q({P3(s0 - 0.1, 0.9, fl0 - 1.5), P3(s1 + 0.1, 0.9, fl0 - 1.5), P3(s1 + 0.1, K.BAND_OUT + 0.08, fl0 - 1.1), P3(s0 - 0.1, K.BAND_OUT + 0.08, fl0 - 1.1)}, Q3{nx * 0.6, -0.5, nz * 0.6}, awning);  // stHonore352.ts:94
    };
    shop(K.SHOP_L[0], jsMax(K.SHOP_L[0] + 0.6, dc - dw - 0.7), timber, false);  // stHonore352.ts:97
    shop(jsMin(l - 1, dc + dw + 0.7), l - 0.2, stoneDk, true);  // stHonore352.ts:98
    // stHonore352.ts:99 the door: pale surround, arched dark leaves with two roundels
    wl(dc - dw - 0.3, dc - dw, 0, spr, stoneLt, 0.1); wl(dc + dw, dc + dw + 0.3, 0, spr, stoneLt, 0.1);  // stHonore352.ts:100
    auto arc = [&](double r, double v, const Rgb& c, const Q3& nrm, double r0 = 0) {  // stHonore352.ts:101
      for (double k = 0; k < K.ARCH_SEG; k++) {
        const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;  // stHonore352.ts:103
        q({P3(dc + jsCos(t0) * r0, v, spr + jsSin(t0) * r0), P3(dc + jsCos(t0) * r, v, spr + jsSin(t0) * r), P3(dc + jsCos(t1) * r, v, spr + jsSin(t1) * r), P3(dc + jsCos(t1) * r0, v, spr + jsSin(t1) * r0)}, nrm, c);  // stHonore352.ts:104
      }
    };
    arc(dw + 0.3, 0.1, stoneLt, Q3{nx, 0, nz}, dw);  // stHonore352.ts:107
    wl(dc - dw, dc + dw, 0, spr, door, 0.06); arc(dw, 0.06, door, Q3{nx, 0, nz});  // stHonore352.ts:108
    for (const double sx : {-0.5, 0.5}) {  // stHonore352.ts:109 carved roundels, upper panels, lower panels
      const double cx = dc + sx * dw * 0.95;
      for (double k = 0; k < 8; k++) { const double t0 = M_PI * 2 * k / 8, t1 = M_PI * 2 * (k + 1) / 8, r = 0.38; tri(P3(cx, 0.09, spr - 0.1), P3(cx + jsCos(t0) * r, 0.09, spr - 0.1 + jsSin(t0) * r), P3(cx + jsCos(t1) * r, 0.09, spr - 0.1 + jsSin(t1) * r), Q3{nx, 0, nz}, hex("#16223a")); }  // stHonore352.ts:111
      wl(cx - 0.4, cx + 0.4, 0.45, 1.5, hex("#243759"), 0.09);  // stHonore352.ts:112
    }
    wl(dc - 0.03, dc + 0.03, 0, spr + dw, hex("#0e1626"), 0.1);  // stHonore352.ts:114 meeting stile
    // stHonore352.ts:115 mascaron keystone and two consoles carrying the balcony slab
    wl(dc - 0.22, dc + 0.22, fl0 - 0.2, fl0 + 0.45, stoneLt, 0.2); wl(dc - 0.12, dc + 0.12, fl0 - 0.05, fl0 + 0.35, gold, 0.24);  // stHonore352.ts:116
    for (const double sx : {-1.0, 1.0}) {  // stHonore352.ts:117
      const double cx = dc + sx * (dw + 0.55);
      wl(cx - 0.2, cx + 0.2, spr - 0.8, fl0 + 0.05, stoneLt, 0.28);  // stHonore352.ts:119
      wl(cx - 0.14, cx + 0.14, spr - 1.4, spr - 0.8, stoneLt, 0.2);  // stHonore352.ts:120
    }

    // stHonore352.ts:123 upper floors on the door's axis: bays each side of it
    std::vector<double> bays;
    for (double s = dc; s > 0.9; s -= K.BAY) bays.push_back(s);  // stHonore352.ts:125
    for (double s = dc + K.BAY; s < l - 0.9; s += K.BAY) bays.push_back(s);  // stHonore352.ts:126
    for (size_t f = 1; f < K.FLOORS.size(); f++) {  // stHonore352.ts:127
      const double y = fy[f];
      const bool tall = f == 1;  // stHonore352.ts:128
      wl(0, l, y - 0.1, y + 0.1, stoneLt, 0.07);  // stHonore352.ts:129 string course
      if (tall) {  // stHonore352.ts:130 wrought-iron scroll balcony the full front: slab, rail and a row of scroll medallions
        sl(0, l, y + K.WIN_BOT, 0, K.SLAB_OUT, stoneDk); wl(0, l, y + K.WIN_BOT - 0.2, y + K.WIN_BOT, stoneLt, K.SLAB_OUT);  // stHonore352.ts:131
        wl(0, l, y + K.WIN_BOT, y + K.WIN_BOT + K.RAIL_H, iron, K.RAIL_OUT + 0.1);  // stHonore352.ts:132
        wl(0, l, y + K.WIN_BOT + K.RAIL_H - 0.08, y + K.WIN_BOT + K.RAIL_H, hex("#1d2f38"), K.RAIL_OUT + 0.12);  // stHonore352.ts:133
        for (double s = 0.5; s < l - 0.4; s += 0.8) wl(s, s + 0.4, y + K.WIN_BOT + 0.2, y + K.WIN_BOT + 0.6, hex("#1a2a33"), K.RAIL_OUT + 0.12);  // stHonore352.ts:134
      }
      for (const double c : bays) {  // stHonore352.ts:136
        const double top = y + (tall ? K.WIN_TOP + 0.35 : K.WIN_TOP * 0.9), bot = y + K.WIN_BOT;  // stHonore352.ts:137
        wl(c - K.WIN_W / 2 - K.FRAME, c + K.WIN_W / 2 + K.FRAME, bot, top + 0.28, stoneLt, 0.04);  // stHonore352.ts:138
        wl(c - K.WIN_W / 2, c + K.WIN_W / 2, bot + 0.05, top, glass, 0.08);  // stHonore352.ts:139
        wl(c - 0.03, c + 0.03, bot + 0.05, top, hex("#c9c2ae"), 0.1);  // stHonore352.ts:140 casement mullion
        wl(c - 0.12, c + 0.12, top + 0.28, top + 0.45, stoneDk, 0.08);  // stHonore352.ts:141 keystone
        if (!tall) { wl(c - K.WIN_W / 2 - 0.1, c + K.WIN_W / 2 + 0.1, bot, bot + K.RAIL_H * 0.85, iron, 0.2); }  // stHonore352.ts:142
      }
    }
    for (const double c : bays) {  // stHonore352.ts:145 dormers on the mansard
      const double dv = -K.INSET * k2 * 0.5, y0 = eave + 0.55, y1 = y0 + K.DORMER_H, hd = K.DORMER_W / 2;  // stHonore352.ts:146
      q({P3(c - hd - 0.12, dv + 0.02, y0), P3(c + hd + 0.12, dv + 0.02, y0), P3(c + hd + 0.12, dv + 0.02, y1), P3(c - hd - 0.12, dv + 0.02, y1)}, Q3{nx, 0, nz}, stoneLt);  // stHonore352.ts:147
      q({P3(c - hd, dv + 0.05, y0 + 0.1), P3(c + hd, dv + 0.05, y0 + 0.1), P3(c + hd, dv + 0.05, y1 - 0.1), P3(c - hd, dv + 0.05, y1 - 0.1)}, Q3{nx, 0, nz}, glass);  // stHonore352.ts:148
      tri(P3(c - hd - 0.18, dv + 0.03, y1), P3(c + hd + 0.18, dv + 0.03, y1), P3(c, dv + 0.03, y1 + 0.5), Q3{nx, 0, nz}, stoneLt);  // stHonore352.ts:149
    }
  }

  // stHonore352.ts:154 flat roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // stHonore352.ts:155
  int guard = 0;  // stHonore352.ts:156
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // stHonore352.ts:157
  while (idx.size() > 3 && guard++ < 400) {  // stHonore352.ts:158
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // stHonore352.ts:160
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];
      if (cross(a, b, c) <= 1e-9) continue;  // stHonore352.ts:162
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // stHonore352.ts:163
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // stHonore352.ts:164
    }
    if (!cut) break;  // stHonore352.ts:166
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // stHonore352.ts:168
}
}  // namespace geo
