// paris/commercial1/stHonore368.ts — 352 rue Saint-Honore, Paris 1er, whole file. Line-by-line; `// stHonore368.ts:N` tags.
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

namespace sth368_ts {  // stHonore368.ts's file-local names
using P = std::array<double, 2>;  // stHonore368.ts:12
using Q3 = V3;
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // stHonore368.ts:13
// stHonore368.ts:15
struct Const368 {
  std::array<double, 4> FLOORS;  // ground, piano nobile, two upper floors: relative heights
  double CORNICE, MANSARD, INSET, EAVE_FRAC;
  double STREET_NZ;  // an edge faces the street when its outward normal's local z is below this
  double BAY;  // window spacing
  double DOOR_AT, DOOR_W, DOOR_H, BALC_W;  // door centre as a fraction of the street front, width and height of the arch's crown
  double SHOP_FROM, SHOP_W, WINDOW_G, ARCH_W;  // shopfronts as fractions of the front: [from, to] (right one starts after the door)
  double WIN_W, WIN_BOT, WIN_TOP, FRAME, RAIL_H, RAIL_OUT, SLAB_OUT, ARCH_SEG;
  double DORMER_W, DORMER_H, BAND_OUT;
};
inline const Const368 STHONORE368 = {{1.15, 1.1, 1.0, 0.9}, 0.45, 3.2, 2.0, 0.82, -0.8, 2.75, 0.2, 2.4, 3.5, 3.6, 0.55, 3.6, 1.15, 1.8, 1.15, 0.1, 2.45, 0.14, 0.95, 0.3, 0.45, 8, 0.9, 1.5, 0.06};
// stHonore368.ts:25
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
}  // namespace sth368_ts

// stHonore368.ts:27 — stHonore368: street front with an arched blue door between two shopfronts, scroll balcony, slate mansard
inline void stHonore368(MeshBuilder& out, const Fit& fit) {
  using sth368_ts::P;
  using sth368_ts::Q3;
  const sth368_ts::Const368& K = sth368_ts::STHONORE368;  // stHonore368.ts:28
  const double H = fit.height;  // stHonore368.ts:28
  const Rgb stone = hex("#d3c5a4"), stoneLt = hex("#e2d8bf"), stoneDk = hex("#b3a481"), party = hex("#b0a590"), glass = hex("#5a6a78"), shopGlass = hex("#2f3a44");  // stHonore368.ts:29
  const Rgb door = hex("#1d2c48"), iron = hex("#33505e"), slate = hex("#4f5560"), slateLt = hex("#5d6470"), roofFlat = hex("#6c7176"), awning = hex("#1c1c20"), gold = hex("#d6b04a");  // stHonore368.ts:30
  std::vector<P> raw;  // stHonore368.ts:31
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = sth368_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // stHonore368.ts:32
  const int n = (int)ring.size();  // stHonore368.ts:33
  double sumW = 0; for (const double v : K.FLOORS) sumW = sumW + v;  // stHonore368.ts:34
  std::vector<double> fh;  // stHonore368.ts:35
  for (const double w : K.FLOORS) fh.push_back(w * (H * K.EAVE_FRAC - K.CORNICE) / sumW);
  std::vector<double> fy = {0};  // stHonore368.ts:36 floor levels, last = eave base
  for (const double h : fh) fy.push_back(fy.back() + h);
  const double eave = fy.back() + K.CORNICE, ridge = eave + K.MANSARD, fl0 = fh[0];  // stHonore368.ts:37
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, sth368_ts::UVq, c, 0); };  // stHonore368.ts:38
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, sth368_ts::UVq, c, 0); };  // stHonore368.ts:39
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // stHonore368.ts:40
  auto faces = [&](int i) -> bool { const P a = ring[i], b = ring[(i + 1) % n]; return jsHypot({b[0] - a[0], b[1] - a[1]}) > 2 && nrmOf(a, b)[1] < K.STREET_NZ; };  // stHonore368.ts:41
  // stHonore368.ts:42 only the longest run of -z-facing edges is the street front (courtyard returns face -z too)
  auto elen = [&](int i) -> double { return jsHypot({ring[(i + 1) % n][0] - ring[i][0], ring[(i + 1) % n][1] - ring[i][1]}); };  // stHonore368.ts:43
  std::set<int> street;  // stHonore368.ts:44
  {  // stHonore368.ts:45
    double best = 0;
    for (int i = 0; i < n; i++) {
      if (!faces(i) || faces((i + n - 1) % n)) continue;
      std::vector<int> run = {i};
      while (faces((run.back() + 1) % n) && (int)run.size() < n) run.push_back((run.back() + 1) % n);
      double t = 0; for (const int e : run) t = t + elen(e);
      if (t > best) { best = t; street.clear(); for (const int e : run) street.insert(e); }
    }
  }
  auto isStreet = [&](int i) -> bool { return street.count(i) > 0; };  // stHonore368.ts:46

  // stHonore368.ts:48 inset only where the mansard stands: vertices on street edges move in along their normals
  std::vector<P> inset;
  for (int i = 0; i < n; i++) {  // stHonore368.ts:49
    const P p = ring[i];
    const bool e0 = isStreet((i + n - 1) % n), e1 = isStreet(i);
    const P n1 = nrmOf(ring[(i + n - 1) % n], p), n2 = nrmOf(p, ring[(i + 1) % n]);  // stHonore368.ts:51
    if (!e0 && !e1) { inset.push_back(P{p[0], p[1]}); continue; }  // stHonore368.ts:52
    if (e0 && !e1) { inset.push_back(P{p[0] - n1[0] * K.INSET, p[1] - n1[1] * K.INSET}); continue; }  // stHonore368.ts:53
    if (!e0 && e1) { inset.push_back(P{p[0] - n2[0] * K.INSET, p[1] - n2[1] * K.INSET}); continue; }  // stHonore368.ts:54
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // stHonore368.ts:55
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // stHonore368.ts:56
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // stHonore368.ts:57
  }

  for (int i = 0; i < n; i++) {  // stHonore368.ts:60
    if (isStreet(i) && isStreet((i + n - 1) % n)) continue;  // stHonore368.ts:61 a later edge of a run: drawn with the run's first
    int j = i;  // stHonore368.ts:62 a run of street edges (the kink at a cadastre vertex is a few centimetres) is one facade along its chord
    if (isStreet(i)) while (isStreet((j + 1) % n) && (j + 1) % n != i) j++;  // stHonore368.ts:63
    const P a = ring[i], b = ring[(j + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});  // stHonore368.ts:64
    if (l < 0.05) continue;  // stHonore368.ts:65
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;  // stHonore368.ts:66
    auto P3 = [&](double s, double v, double y) -> Q3 { return Q3{a[0] + ux * s + nx * v, y, a[1] + uz * s + nz * v}; };  // stHonore368.ts:67
    auto wl = [&](double s0, double s1, double y0, double y1, const Rgb& c, double v = 0) { if (y1 - y0 > 0.005 && s1 > s0) q({P3(s0, v, y0), P3(s1, v, y0), P3(s1, v, y1), P3(s0, v, y1)}, Q3{nx, 0, nz}, c); };  // stHonore368.ts:68
    auto sl = [&](double s0, double s1, double y, double v0, double v1, const Rgb& c) { q({P3(s0, v0, y), P3(s1, v0, y), P3(s1, v1, y), P3(s0, v1, y)}, Q3{0, 1, 0}, c); };  // stHonore368.ts:69
    if (!isStreet(i)) {  // stHonore368.ts:70 party wall or side return: plain, to the roof line
      wl(0, l, 0, ridge, party);
      continue;
    }
    wl(0, l, 0, eave, stone);  // stHonore368.ts:74
    wl(0, l, eave - K.CORNICE, eave, stoneLt, 0.26); sl(0, l, eave, 0, 0.26, stoneLt);  // stHonore368.ts:75
    wl(0, l, fl0 - 0.12, fl0 + 0.2, stoneLt, 0.1);  // stHonore368.ts:76 string course over the shops
    const P A2 = inset[i], B2 = inset[(j + 1) % n];
    const double rise = ridge - eave, k1 = 0.78, k2 = 0.52;  // stHonore368.ts:77
    const P mA = {a[0] + (A2[0] - a[0]) * k2, a[1] + (A2[1] - a[1]) * k2}, mB = {b[0] + (B2[0] - b[0]) * k2, b[1] + (B2[1] - b[1]) * k2};
    const double ym = eave + rise * k1;  // stHonore368.ts:78
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{mB[0], ym, mB[1]}, Q3{mA[0], ym, mA[1]}}, Q3{nx, 0.4, nz}, slate);  // stHonore368.ts:79
    q({Q3{mA[0], ym, mA[1]}, Q3{mB[0], ym, mB[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{0, 1, 0}, slateLt);  // stHonore368.ts:80
    tri(Q3{a[0], eave, a[1]}, Q3{a[0], ridge, a[1]}, Q3{A2[0], ridge, A2[1]}, Q3{-ux, 0, -uz}, slate);  // stHonore368.ts:81 close the slope's ends against the party walls
    tri(Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{b[0], ridge, b[1]}, Q3{ux, 0, uz}, slate);  // stHonore368.ts:82
    wl(0, l, ridge, ridge + 0.4, iron, -K.INSET * 0.9);  // stHonore368.ts:83

    // stHonore368.ts:85 ground floor: arched blue door between two shopfronts
    const double dc = l * K.DOOR_AT, dw = K.DOOR_W / 2, spr = K.DOOR_H - dw;  // stHonore368.ts:86 arch springs at spr
    wl(0, l, 0, fl0 - 0.12, stoneDk, K.BAND_OUT);  // stHonore368.ts:87
    auto shop = [&](double s0, double s1, const Rgb& c, bool withAwning) {  // stHonore368.ts:88
      if (s1 - s0 < 0.5) return;
      wl(s0, s1, 0.3, fl0 - 1.1, shopGlass, K.BAND_OUT + 0.04);  // stHonore368.ts:90
      wl(s0 - 0.15, s0, 0, fl0 - 0.2, c, K.BAND_OUT + 0.08); wl(s1, s1 + 0.15, 0, fl0 - 0.2, c, K.BAND_OUT + 0.08);  // stHonore368.ts:91 jambs
      wl(s0 - 0.15, s1 + 0.15, 0, 0.3, c, K.BAND_OUT + 0.08);  // stHonore368.ts:92 stall riser
      wl(s0 - 0.15, s1 + 0.15, fl0 - 1.1, fl0 - 0.2, c, K.BAND_OUT + 0.08);  // stHonore368.ts:93 fascia
      if (withAwning) q({P3(s0 - 0.1, 0.9, fl0 - 1.5), P3(s1 + 0.1, 0.9, fl0 - 1.5), P3(s1 + 0.1, K.BAND_OUT + 0.08, fl0 - 1.1), P3(s0 - 0.1, K.BAND_OUT + 0.08, fl0 - 1.1)}, Q3{nx * 0.6, -0.5, nz * 0.6}, awning);  // stHonore368.ts:94
    };
    const double shopFrom = l * K.SHOP_FROM;  // stHonore368.ts:97
    shop(shopFrom, shopFrom + K.SHOP_W, stoneDk, true);  // stHonore368.ts:98
    shop(shopFrom + K.SHOP_W + 0.5, l - 0.25, stoneDk, true);  // stHonore368.ts:99
    // stHonore368.ts:100 small arched ground-floor windows between the door and the shops, on the bay rhythm
    for (double s = dc + dw + 1.9; s < shopFrom - 1; s += K.BAY * 0.85) {  // stHonore368.ts:101
      const double hw = K.ARCH_W / 2, y0 = 0.9, yr = y0 + 1.3;  // stHonore368.ts:102
      wl(s - hw - 0.1, s + hw + 0.1, y0 - 0.1, yr, stoneLt, 0.05); wl(s - hw, s + hw, y0, yr, shopGlass, 0.09);  // stHonore368.ts:103
      for (double k = 0; k < 4; k++) { const double t0 = M_PI * k / 4, t1 = M_PI * (k + 1) / 4;  // stHonore368.ts:104
        q({P3(s + jsCos(t0) * hw, 0.09, yr + jsSin(t0) * hw * 0.8), P3(s + jsCos(t1) * hw, 0.09, yr + jsSin(t1) * hw * 0.8), P3(s, 0.09, yr), P3(s, 0.09, yr)}, Q3{nx, 0, nz}, glass); }  // stHonore368.ts:105
    }
    // stHonore368.ts:107 the door: pale surround, arched dark leaves with two roundels
    wl(dc - dw - 0.3, dc - dw, 0, spr, stoneLt, 0.1); wl(dc + dw, dc + dw + 0.3, 0, spr, stoneLt, 0.1);  // stHonore368.ts:108
    auto arc = [&](double r, double v, const Rgb& c, const Q3& nrm, double r0 = 0) {  // stHonore368.ts:109
      for (double k = 0; k < K.ARCH_SEG; k++) {
        const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;  // stHonore368.ts:111
        q({P3(dc + jsCos(t0) * r0, v, spr + jsSin(t0) * r0), P3(dc + jsCos(t0) * r, v, spr + jsSin(t0) * r), P3(dc + jsCos(t1) * r, v, spr + jsSin(t1) * r), P3(dc + jsCos(t1) * r0, v, spr + jsSin(t1) * r0)}, nrm, c);  // stHonore368.ts:112
      }
    };
    arc(dw + 0.3, 0.1, stoneLt, Q3{nx, 0, nz}, dw);  // stHonore368.ts:115
    wl(dc - dw, dc + dw, 0, spr, door, 0.06); arc(dw, 0.06, door, Q3{nx, 0, nz});  // stHonore368.ts:116
    for (const double sx : {-0.5, 0.5}) {  // stHonore368.ts:117 carved roundels, upper panels, lower panels
      const double cx = dc + sx * dw * 0.95;
      for (double k = 0; k < 8; k++) { const double t0 = M_PI * 2 * k / 8, t1 = M_PI * 2 * (k + 1) / 8, r = 0.38; tri(P3(cx, 0.09, spr - 0.1), P3(cx + jsCos(t0) * r, 0.09, spr - 0.1 + jsSin(t0) * r), P3(cx + jsCos(t1) * r, 0.09, spr - 0.1 + jsSin(t1) * r), Q3{nx, 0, nz}, hex("#16223a")); }  // stHonore368.ts:119
      wl(cx - 0.4, cx + 0.4, 0.45, 1.5, hex("#243759"), 0.09);  // stHonore368.ts:120
    }
    wl(dc - 0.03, dc + 0.03, 0, spr + dw, hex("#0e1626"), 0.1);  // stHonore368.ts:122 meeting stile
    // stHonore368.ts:123 mascaron keystone and two consoles carrying the balcony slab
    wl(dc - 0.22, dc + 0.22, fl0 - 0.2, fl0 + 0.45, stoneLt, 0.2); wl(dc - 0.12, dc + 0.12, fl0 - 0.05, fl0 + 0.35, gold, 0.24);  // stHonore368.ts:124
    for (const double sx : {-1.0, 1.0}) {  // stHonore368.ts:125
      const double cx = dc + sx * (dw + 0.55);
      wl(cx - 0.2, cx + 0.2, spr - 0.8, fl0 + 0.05, stoneLt, 0.28);  // stHonore368.ts:127
      wl(cx - 0.14, cx + 0.14, spr - 1.4, spr - 0.8, stoneLt, 0.2);  // stHonore368.ts:128
    }

    // stHonore368.ts:131 upper floors on the door's axis: bays each side of it
    std::vector<double> bays;
    for (double s = dc; s > 0.9; s -= K.BAY) bays.push_back(s);  // stHonore368.ts:133
    for (double s = dc + K.BAY; s < l - 0.9; s += K.BAY) bays.push_back(s);  // stHonore368.ts:134
    for (size_t f = 1; f < K.FLOORS.size(); f++) {  // stHonore368.ts:135
      const double y = fy[f];
      const bool tall = f == 1;  // stHonore368.ts:136
      wl(0, l, y - 0.1, y + 0.1, stoneLt, 0.07);  // stHonore368.ts:137 string course
      if (tall) {  // stHonore368.ts:138 scroll balcony over the door on its consoles: slab, rail, medallions
        const double b0 = jsMax(0, dc - K.BALC_W / 2), b1 = jsMin(l, dc + K.BALC_W / 2), by = y + K.WIN_BOT;  // stHonore368.ts:139
        sl(b0, b1, by, 0, K.SLAB_OUT, stoneDk); wl(b0, b1, by - 0.2, by, stoneLt, K.SLAB_OUT);  // stHonore368.ts:140
        wl(b0, b1, by, by + K.RAIL_H, iron, K.RAIL_OUT + 0.1); wl(b0, b1, by + K.RAIL_H - 0.08, by + K.RAIL_H, hex("#1d2f38"), K.RAIL_OUT + 0.12);  // stHonore368.ts:141
        for (double s = b0 + 0.2; s < b1 - 0.4; s += 0.6) wl(s, s + 0.35, by + 0.2, by + 0.6, hex("#1a2a33"), K.RAIL_OUT + 0.12);  // stHonore368.ts:142
      }
      for (const double c : bays) {  // stHonore368.ts:144
        const double top = y + K.WIN_TOP, bot = y + K.WIN_BOT, hw = K.WIN_W / 2, spr2 = top - hw * 0.9;  // stHonore368.ts:145
        wl(c - hw - K.FRAME, c + hw + K.FRAME, bot, spr2, stoneLt, 0.04); wl(c - hw, c + hw, bot + 0.05, spr2, glass, 0.08);  // stHonore368.ts:146
        wl(c - 0.03, c + 0.03, bot + 0.05, top, hex("#c9c2ae"), 0.1);  // stHonore368.ts:147 casement mullion
        wl(c - hw, c + hw, bot + 1.0, bot + 1.06, hex("#c9c2ae"), 0.1);  // stHonore368.ts:148 transom
        for (double k = 0; k < K.ARCH_SEG; k++) {  // stHonore368.ts:149 arched head: surround ring then glass fan
          const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG, ro = hw + K.FRAME;  // stHonore368.ts:150
          q({P3(c + jsCos(t0) * hw, 0.04, spr2 + jsSin(t0) * hw * 0.9), P3(c + jsCos(t0) * ro, 0.04, spr2 + jsSin(t0) * ro * 0.9), P3(c + jsCos(t1) * ro, 0.04, spr2 + jsSin(t1) * ro * 0.9), P3(c + jsCos(t1) * hw, 0.04, spr2 + jsSin(t1) * hw * 0.9)}, Q3{nx, 0, nz}, stoneLt);  // stHonore368.ts:151
          tri(P3(c, 0.08, spr2), P3(c + jsCos(t0) * hw, 0.08, spr2 + jsSin(t0) * hw * 0.9), P3(c + jsCos(t1) * hw, 0.08, spr2 + jsSin(t1) * hw * 0.9), Q3{nx, 0, nz}, glass);  // stHonore368.ts:152
        }
        if (!(tall && std::fabs(c - dc) < K.BALC_W / 2)) wl(c - hw - 0.1, c + hw + 0.1, bot, bot + K.RAIL_H * 0.7, iron, 0.22);  // stHonore368.ts:154 small iron rail
      }
    }
    for (const double c : bays) {  // stHonore368.ts:158 dormers on the mansard
      const double dv = -K.INSET * k2 * 0.5, y0 = eave + 0.55, y1 = y0 + K.DORMER_H, hd = K.DORMER_W / 2;  // stHonore368.ts:159
      q({P3(c - hd - 0.12, dv + 0.02, y0), P3(c + hd + 0.12, dv + 0.02, y0), P3(c + hd + 0.12, dv + 0.02, y1), P3(c - hd - 0.12, dv + 0.02, y1)}, Q3{nx, 0, nz}, stoneLt);  // stHonore368.ts:160
      q({P3(c - hd, dv + 0.05, y0 + 0.1), P3(c + hd, dv + 0.05, y0 + 0.1), P3(c + hd, dv + 0.05, y1 - 0.1), P3(c - hd, dv + 0.05, y1 - 0.1)}, Q3{nx, 0, nz}, glass);  // stHonore368.ts:161
      tri(P3(c - hd - 0.18, dv + 0.03, y1), P3(c + hd + 0.18, dv + 0.03, y1), P3(c, dv + 0.03, y1 + 0.5), Q3{nx, 0, nz}, stoneLt);  // stHonore368.ts:162
    }
  }

  // stHonore368.ts:167 flat roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // stHonore368.ts:168
  int guard = 0;  // stHonore368.ts:169
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // stHonore368.ts:170
  while (idx.size() > 3 && guard++ < 400) {  // stHonore368.ts:171
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // stHonore368.ts:173
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];
      if (cross(a, b, c) <= 1e-9) continue;  // stHonore368.ts:175
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // stHonore368.ts:176
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // stHonore368.ts:177
    }
    if (!cut) break;  // stHonore368.ts:179
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // stHonore368.ts:181
}
}  // namespace geo
