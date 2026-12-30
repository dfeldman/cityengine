// paris/commercial1/liszt3.ts — 3 place Franz-Liszt / 108 rue La Fayette, Paris 10e, whole file. Line-by-line; `// liszt3.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"

namespace geo {

namespace liszt3_ts {  // liszt3.ts's file-local names
using P = std::array<double, 2>;  // liszt3.ts:14
using Q3 = V3;  // liszt3.ts:15
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // liszt3.ts:16
// liszt3.ts:18
struct ConstLiszt3 {
  std::array<double, 5> FLOORS;  // ground shop, mezzanine, balcony floor, rail floor, top balcony floor: relative heights
  double CORNICE, MANSARD, INSET, EAVE_FRAC;
  double STREET_NZ;  // an edge is street front when its outward normal's local z is below this
  double SPLIT;  // radians of turn that start a new facade chord
  double BAY, MARGIN, WIN_W, FRAME, LINTEL;
  double SHUT_W, SHUT_OUT;  // louvred shutters either side of each window
  double WIN_BOT;
  std::array<double, 5> WIN_TOP;  // window head above each floor level
  double MEZZ_BOT;  // mezzanine sill
  double RAIL_H, RAIL_OUT, SLAB_T, BAR_GAP, SMALL_RAIL_OUT, SMALL_RAIL_H;
  std::array<double, 2> BALCONY_FLOORS;  // floor indices whose base carries the continuous balcony
  double BAND_OUT, QUOIN_W, QUOIN_OUT, QUOIN_COURSE;
  double SHOP_FASCIA, PIER, ARCH_BAY_FROM_CORNER, ARCH_SEG, DOOR_BAY;  // the arch bay counts from the corner end on the first chord; the glazed door is bay 0 of that chord
  double SKY_W, SKY_F0, SKY_F1, SKY_EVERY;
  double CHIMNEY, CHIMNEY_H;
};
inline const ConstLiszt3 LISZT3 = {{4.0, 2.3, 3.3, 3.1, 3.0}, 0.55, 4.2, 2.2, 0.78, -0.6, 0.2, 2.7, 1.0, 1.0, 0.13, 0.28, 0.46, 0.08, 0.12, {0, 1.75, 2.55, 2.45, 2.35}, 0.35,
                                   0.95, 0.5, 0.16, 0.28, 0.2, 0.8, {2, 4}, 0.08, 0.55, 0.07, 0.55, 0.9, 0.55, 1, 8, 0, 0.9, 0.3, 0.78, 1, 0.85, 2.6};
// liszt3.ts:37
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
struct Chord { int i0, i1; };  // liszt3.ts:65
}  // namespace liszt3_ts

// liszt3.ts:39 — liszt3: corner block, shopfronts with an arched window, shuttered floors, two continuous balconies, slate mansard
inline void liszt3(MeshBuilder& out, const Fit& fit) {
  using liszt3_ts::P;
  using liszt3_ts::Q3;
  using liszt3_ts::Chord;
  const liszt3_ts::ConstLiszt3& K = liszt3_ts::LISZT3;
  const double H = fit.height;  // liszt3.ts:40
  const Rgb stone = hex("#d9caa8"), stoneLt = hex("#e6dcc2"), stoneDk = hex("#b9a982"), party = hex("#b8ac94"), glass = hex("#62788a"), shopGlass = hex("#2f3a44");  // liszt3.ts:41
  const Rgb iron = hex("#1d2124"), slate = hex("#4f5560"), slateLt = hex("#5d6470"), roofFlat = hex("#6c7176"), shutter = hex("#f6f3ea"), shutterDk = hex("#8a8574"), sign = hex("#16181c"), signLt = hex("#e8e4d4"), sky = hex("#9cb4c6"), quoin = hex("#cdbd98");  // liszt3.ts:42
  std::vector<P> raw;  // liszt3.ts:43
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = liszt3_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // liszt3.ts:44 outward normal of a->b is (dz,-dx)
  const int n = (int)ring.size();  // liszt3.ts:45
  double sumW = 0; for (const double v : K.FLOORS) sumW = sumW + v;  // liszt3.ts:46
  std::vector<double> fh;  // liszt3.ts:47
  for (const double w : K.FLOORS) fh.push_back(w * (H * K.EAVE_FRAC - K.CORNICE) / sumW);
  std::vector<double> fy = {0};  // liszt3.ts:48 floor levels
  for (const double h : fh) fy.push_back(fy.back() + h);
  const double eave = fy.back() + K.CORNICE, ridge = eave + K.MANSARD, fl0 = fh[0];  // liszt3.ts:49
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, liszt3_ts::UVq, c, 0); };  // liszt3.ts:50
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, liszt3_ts::UVq, c, 0); };  // liszt3.ts:51
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // liszt3.ts:52
  auto elen = [&](int i) -> double { return jsHypot({ring[(i + 1) % n][0] - ring[i][0], ring[(i + 1) % n][1] - ring[i][1]}); };  // liszt3.ts:53
  auto faces = [&](int i) -> bool { return elen(i) > 1.2 && nrmOf(ring[i], ring[(i + 1) % n])[1] < K.STREET_NZ; };  // liszt3.ts:54
  // liszt3.ts:55 the longest run of consecutive street edges, split into straight chords at real turns
  std::vector<int> run;  // liszt3.ts:56
  auto rsum = [&](const std::vector<int>& r) -> double { double m = 0; for (const int e : r) m = m + elen(e); return m; };
  for (int i = 0; i < n; i++) {  // liszt3.ts:57
    if (!faces(i) || faces((i + n - 1) % n)) continue;  // liszt3.ts:58
    std::vector<int> r = {i};
    while (faces((r.back() + 1) % n) && (int)r.size() < n) r.push_back((r.back() + 1) % n);  // liszt3.ts:59
    if (r.size() > run.size() || (r.size() == run.size() && rsum(r) > rsum(run))) run = r;  // liszt3.ts:60
  }
  std::vector<Chord> chords;  // liszt3.ts:62 ring vertex indices of each chord's ends
  if (!run.empty()) {  // liszt3.ts:63
    int start = run[0];  // liszt3.ts:64
    for (size_t k = 1; k < run.size(); k++) {  // liszt3.ts:65
      const int e0 = run[k - 1], e1 = run[k];
      const double d0 = jsAtan2(ring[(e0 + 1) % n][1] - ring[e0][1], ring[(e0 + 1) % n][0] - ring[e0][0]), d1 = jsAtan2(ring[(e1 + 1) % n][1] - ring[e1][1], ring[(e1 + 1) % n][0] - ring[e1][0]);  // liszt3.ts:66
      double d = std::fabs(d1 - d0); if (d > M_PI) d = 2 * M_PI - d;  // liszt3.ts:67
      if (d > K.SPLIT) { chords.push_back(Chord{start, e1}); start = e1; }  // liszt3.ts:68
    }
    chords.push_back(Chord{start, (run.back() + 1) % n});  // liszt3.ts:70
  }
  std::set<int> inChord;  // liszt3.ts:72 vertices strictly inside a chord
  for (const Chord& c : chords) for (int v = (c.i0 + 1) % n; v != c.i1; v = (v + 1) % n) inChord.insert(v);  // liszt3.ts:73
  const std::set<int> edgeInRun(run.begin(), run.end());  // liszt3.ts:74

  // liszt3.ts:76 inset vertices of the mansard: shared corners mitre, chord ends move in along their own normal
  auto insetOf = [&](int v) -> P {  // liszt3.ts:77
    const P p = ring[v];
    const Chord* ca = nullptr; for (const Chord& c : chords) if (c.i1 == v) { ca = &c; break; }
    const Chord* cb = nullptr; for (const Chord& c : chords) if (c.i0 == v) { cb = &c; break; }  // liszt3.ts:78
    const bool hA = ca != nullptr, hB = cb != nullptr;
    const P nA = hA ? nrmOf(ring[ca->i0], p) : P{0, 0}, nB = hB ? nrmOf(p, ring[cb->i1]) : P{0, 0};  // liszt3.ts:79
    if (hA && hB) { double mx = nA[0] + nB[0], mz = nA[1] + nB[1]; const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0; mx /= ml; mz /= ml; const double k = jsMin(3, 1 / jsMax(0.35, mx * nA[0] + mz * nA[1])); return P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k}; }  // liszt3.ts:80
    const P nn = hA ? nA : nB;  // liszt3.ts:81
    return P{p[0] - nn[0] * K.INSET, p[1] - nn[1] * K.INSET};  // liszt3.ts:82
  };

  // liszt3.ts:85 party walls and side returns: plain, to the roof line
  for (int i = 0; i < n; i++) {
    if (edgeInRun.count(i)) continue;  // liszt3.ts:87
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = elen(i);  // liszt3.ts:88
    if (l < 0.05) continue;  // liszt3.ts:89
    const P nn = nrmOf(a, b);  // liszt3.ts:90
    q({Q3{a[0], 0, a[1]}, Q3{b[0], 0, b[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}}, Q3{nn[0], 0, nn[1]}, party);  // liszt3.ts:91
  }

  for (size_t ci = 0; ci < chords.size(); ci++) {  // liszt3.ts:94
    const Chord ch = chords[ci];
    const P a = ring[ch.i0], b = ring[ch.i1];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});  // liszt3.ts:95
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;  // liszt3.ts:96
    auto P3 = [&](double s, double v, double y) -> Q3 { return Q3{a[0] + ux * s + nx * v, y, a[1] + uz * s + nz * v}; };  // liszt3.ts:97
    auto wl = [&](double s0, double s1, double y0, double y1, const Rgb& c, double v = 0) { if (y1 - y0 > 0.005 && s1 > s0) q({P3(s0, v, y0), P3(s1, v, y0), P3(s1, v, y1), P3(s0, v, y1)}, Q3{nx, 0, nz}, c); };  // liszt3.ts:98
    auto sl = [&](double s0, double s1, double y, double v0, double v1, const Rgb& c) { q({P3(s0, v0, y), P3(s1, v0, y), P3(s1, v1, y), P3(s0, v1, y)}, Q3{0, 1, 0}, c); };  // liszt3.ts:99
    bool cornerAtEnd = false; for (const Chord& o : chords) if (o.i0 == ch.i1) { cornerAtEnd = true; break; }  // liszt3.ts:100 shared corner at the chord's end
    bool cornerAtStart = false; for (const Chord& o : chords) if (o.i1 == ch.i0) { cornerAtStart = true; break; }  // liszt3.ts:101

    wl(0, l, 0, eave, stone);  // liszt3.ts:103
    wl(0, l, eave - K.CORNICE, eave, stoneLt, 0.28); sl(0, l, eave, 0, 0.28, stoneLt);  // liszt3.ts:104
    wl(0, l, eave - K.CORNICE - 0.35, eave - K.CORNICE, stoneDk, 0.06);  // liszt3.ts:105 carved frieze under the cornice
    // liszt3.ts:106 string courses with a ledge over the shops and at each balcony floor
    wl(0, l, fl0 - 0.3, fl0 + 0.12, stoneLt, 0.12); sl(0, l, fl0 + 0.12, 0, 0.12, stoneLt);  // liszt3.ts:107
    wl(0, l, fl0 - 0.05, fl0 + 0.05, stoneDk, 0.16);  // liszt3.ts:108

    // liszt3.ts:110 mansard, closed against the party walls
    const P A2 = insetOf(ch.i0), B2 = insetOf(ch.i1);
    const double rise = ridge - eave, k1 = 0.78, k2 = 0.52;  // liszt3.ts:111
    const P mA = {a[0] + (A2[0] - a[0]) * k2, a[1] + (A2[1] - a[1]) * k2}, mB = {b[0] + (B2[0] - b[0]) * k2, b[1] + (B2[1] - b[1]) * k2};
    const double ym = eave + rise * k1;  // liszt3.ts:112
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{mB[0], ym, mB[1]}, Q3{mA[0], ym, mA[1]}}, Q3{nx, 0.4, nz}, slate);  // liszt3.ts:113
    q({Q3{mA[0], ym, mA[1]}, Q3{mB[0], ym, mB[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{0, 1, 0}, slateLt);  // liszt3.ts:114
    if (!cornerAtStart) tri(Q3{a[0], eave, a[1]}, Q3{a[0], ridge, a[1]}, Q3{A2[0], ridge, A2[1]}, Q3{-ux, 0, -uz}, slate);  // liszt3.ts:115
    if (!cornerAtEnd) tri(Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{b[0], ridge, b[1]}, Q3{ux, 0, uz}, slate);  // liszt3.ts:116
    wl(0, l, ridge, ridge + 0.4, iron, -K.INSET * 0.9);  // liszt3.ts:117

    const double nb = jsMax(1, jsRound((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // liszt3.ts:119
    auto bc = [&](double w) -> double { return K.MARGIN + (w + 0.5) * bw; };  // liszt3.ts:120 bay centres
    // liszt3.ts:121 rusticated quoins on the corner side(s)
    auto quoins = [&](bool atEnd) {  // liszt3.ts:122
      double k = 0;
      for (double y = 0.6; y < eave - K.CORNICE - 0.4; y += K.QUOIN_COURSE, k++) {  // liszt3.ts:123
        const double w = K.QUOIN_W * (std::fmod(k, 2) != 0 ? 1 : 0.65), s0 = atEnd ? l - w : 0, s1 = atEnd ? l : w;  // liszt3.ts:124
        wl(s0, s1, y, y + K.QUOIN_COURSE - 0.06, quoin, K.QUOIN_OUT);  // liszt3.ts:125
      }
    };
    if (cornerAtEnd) quoins(true);  // liszt3.ts:128
    if (cornerAtStart) quoins(false);  // liszt3.ts:129

    // liszt3.ts:131 ground floor: shopfronts between stone piers, dark signs, an arched window and a glazed door on the first chord
    wl(0, l, 0, fl0 - 0.3, stoneDk, K.BAND_OUT);  // liszt3.ts:132
    for (double w = 0; w < nb; w++) {  // liszt3.ts:133
      const double c = bc(w), hw = bw / 2 - K.PIER / 2;  // liszt3.ts:134
      const double fromCorner = cornerAtEnd ? nb - 1 - w : w;  // liszt3.ts:135
      const bool arch = ci == 0 && fromCorner == K.ARCH_BAY_FROM_CORNER && cornerAtEnd;  // liszt3.ts:136
      const bool isDoor = ci == 0 && ((cornerAtEnd && w == 0) || (!cornerAtEnd && w == K.DOOR_BAY)) && !arch;  // liszt3.ts:137
      if (arch) {  // liszt3.ts:138
        const double r = hw, spr = fl0 - 0.5 - r * 0.7;  // liszt3.ts:139
        wl(c - hw, c + hw, 0.85, spr, shopGlass, K.BAND_OUT + 0.04);  // liszt3.ts:140
        wl(c - hw, c + hw, 0, 0.85, stoneDk, K.BAND_OUT + 0.06);  // liszt3.ts:141
        for (double k = 0; k < K.ARCH_SEG; k++) {  // liszt3.ts:142
          const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;  // liszt3.ts:143
          q({P3(c + jsCos(t0) * r, K.BAND_OUT + 0.04, spr + jsSin(t0) * r * 0.7), P3(c + jsCos(t1) * r, K.BAND_OUT + 0.04, spr + jsSin(t1) * r * 0.7), P3(c, K.BAND_OUT + 0.04, spr), P3(c, K.BAND_OUT + 0.04, spr)}, Q3{nx, 0, nz}, iron);  // liszt3.ts:144
          q({P3(c + jsCos(t0) * (r + 0.2), K.BAND_OUT + 0.02, spr + jsSin(t0) * (r + 0.2) * 0.7), P3(c + jsCos(t1) * (r + 0.2), K.BAND_OUT + 0.02, spr + jsSin(t1) * (r + 0.2) * 0.7), P3(c + jsCos(t1) * r, K.BAND_OUT + 0.03, spr + jsSin(t1) * r * 0.7), P3(c + jsCos(t0) * r, K.BAND_OUT + 0.03, spr + jsSin(t0) * r * 0.7)}, Q3{nx, 0, nz}, stoneLt);  // liszt3.ts:145
        }
        wl(c - hw - 0.2, c - hw, 0.6, spr, stoneLt, K.BAND_OUT + 0.03); wl(c + hw, c + hw + 0.2, 0.6, spr, stoneLt, K.BAND_OUT + 0.03);  // liszt3.ts:147
        wl(c - hw * 0.8, c + hw * 0.8, 1.7, 3.0, signLt, K.BAND_OUT + 0.06);  // liszt3.ts:148 window-vinyl panel
        wl(c - hw * 0.8, c + hw * 0.8, 1.9, 2.05, sign, K.BAND_OUT + 0.07);  // liszt3.ts:149
        continue;  // liszt3.ts:150
      }
      wl(c - hw, c + hw, isDoor ? 0.1 : 0.35, fl0 - K.SHOP_FASCIA - 0.25, isDoor ? glass : shopGlass, K.BAND_OUT + 0.04);  // liszt3.ts:152
      if (isDoor) { wl(c - 0.03, c + 0.03, 0.1, fl0 - K.SHOP_FASCIA - 0.25, iron, K.BAND_OUT + 0.07); wl(c - hw, c + hw, fl0 - K.SHOP_FASCIA - 0.35, fl0 - K.SHOP_FASCIA - 0.25, iron, K.BAND_OUT + 0.07); }  // liszt3.ts:153
      else wl(c - hw, c + hw, 0, 0.35, stoneDk, K.BAND_OUT + 0.06);  // liszt3.ts:154
      wl(c - hw, c + hw, fl0 - K.SHOP_FASCIA - 0.25, fl0 - 0.3, sign, K.BAND_OUT + 0.07);  // liszt3.ts:155 fascia board
      if (!isDoor) wl(c - hw * 0.75, c + hw * 0.75, fl0 - K.SHOP_FASCIA - 0.05, fl0 - 0.5, signLt, K.BAND_OUT + 0.08);  // liszt3.ts:156 lettering strip
    }

    // liszt3.ts:159 upper floors
    for (size_t f = 1; f < fh.size(); f++) {  // liszt3.ts:160
      const double y = fy[f];  // liszt3.ts:161 (`top` is unused in the TS: `void top`)
      if (f > 1) { wl(0, l, y - 0.06, y + 0.06, stoneLt, 0.06); sl(0, l, y + 0.06, 0, 0.06, stoneLt); }  // liszt3.ts:162 string course between floors
      const bool bal = std::find(K.BALCONY_FLOORS.begin(), K.BALCONY_FLOORS.end(), (double)f) != K.BALCONY_FLOORS.end();  // liszt3.ts:163
      if (bal) {  // liszt3.ts:164 continuous balcony slab on corbels with an iron rail
        sl(0, l, y + 0.01, 0, K.RAIL_OUT, stoneDk);  // liszt3.ts:165
        wl(0, l, y - K.SLAB_T, y + 0.01, stoneLt, K.RAIL_OUT);  // liszt3.ts:166
        const double vr = K.RAIL_OUT - 0.03;  // liszt3.ts:167 open balustrade: a low band, a top rail and thin bars
        wl(0, l, y + 0.02, y + 0.2, iron, vr); wl(0, l, y + K.RAIL_H - 0.07, y + K.RAIL_H, iron, vr);  // liszt3.ts:168
        for (double s = 0.15; s < l - 0.1; s += K.BAR_GAP) wl(s, s + 0.04, y + 0.2, y + K.RAIL_H - 0.07, iron, vr);  // liszt3.ts:169
        for (double w = 0; w <= nb; w++) { const double s = K.MARGIN + w * bw; wl(s - 0.28, s + 0.28, y - K.SLAB_T - 0.3, y - K.SLAB_T, stoneLt, K.RAIL_OUT * 0.7); }  // liszt3.ts:170 corbels
      }
      for (double w = 0; w < nb; w++) {  // liszt3.ts:172
        const double c = bc(w);  // liszt3.ts:173
        const double bot = f == 1 ? K.MEZZ_BOT : K.WIN_BOT, hd = f == 1 ? K.MEZZ_BOT + K.WIN_TOP[1] - 0.2 : K.WIN_TOP[f];  // liszt3.ts:174
        const double hw = K.WIN_W / 2;  // liszt3.ts:175
        wl(c - hw - K.FRAME, c + hw + K.FRAME, y + bot - 0.04, y + hd + K.LINTEL, stoneLt, 0.04);  // liszt3.ts:176 surround
        wl(c - hw, c + hw, y + bot, y + hd, glass, 0.07);  // liszt3.ts:177
        wl(c - 0.025, c + 0.025, y + bot, y + hd, iron, 0.09);  // liszt3.ts:178 mullion
        wl(c - hw, c + hw, y + (bot + hd) * 0.5 - 0.025 + 0.35, y + (bot + hd) * 0.5 + 0.025 + 0.35, iron, 0.09);  // liszt3.ts:179 transom
        for (const double sg : {-1.0, 1.0}) {  // liszt3.ts:180 louvred shutters folded back against the wall
          const double s0 = sg < 0 ? c - hw - K.FRAME - K.SHUT_W : c + hw + K.FRAME, s1 = s0 + K.SHUT_W;  // liszt3.ts:181
          wl(s0 - 0.03, s1 + 0.03, y + bot - 0.02, y + hd + 0.02, shutterDk, K.SHUT_OUT - 0.015);  // liszt3.ts:182 shadow edge behind the leaf
          wl(s0, s1, y + bot, y + hd, shutter, K.SHUT_OUT + 0.02);  // liszt3.ts:183
          for (double ly = y + bot + 0.2; ly < y + hd - 0.1; ly += 0.24) wl(s0 + 0.03, s1 - 0.03, ly, ly + 0.025, shutterDk, K.SHUT_OUT + 0.03);  // liszt3.ts:184 louvre lines
        }
        if (f == 2) {  // liszt3.ts:186 pedimented windows over the mezzanine
          tri(P3(c - hw - 0.3, 0.06, y + hd + K.LINTEL), P3(c + hw + 0.3, 0.06, y + hd + K.LINTEL), P3(c, 0.1, y + hd + K.LINTEL + 0.5), Q3{nx, 0, nz}, stoneLt);  // liszt3.ts:187
          wl(c - hw - 0.3, c + hw + 0.3, y + hd + K.LINTEL - 0.06, y + hd + K.LINTEL, stoneDk, 0.08);  // liszt3.ts:188
        } else if (f == 1) {  // liszt3.ts:189 small rail under each mezzanine window
          wl(c - hw - 0.1, c + hw + 0.1, y + bot, y + bot + 0.7, iron, K.SMALL_RAIL_OUT * 0.6);  // liszt3.ts:190
          sl(c - hw - 0.1, c + hw + 0.1, y + bot, 0, K.SMALL_RAIL_OUT * 0.6, stoneDk);  // liszt3.ts:191
        } else if (!bal) {  // liszt3.ts:192 small balcony rail with its slab
          wl(c - hw - 0.15, c + hw + 0.15, y + bot, y + bot + K.SMALL_RAIL_H, iron, K.SMALL_RAIL_OUT);  // liszt3.ts:193
          sl(c - hw - 0.15, c + hw + 0.15, y + bot, 0, K.SMALL_RAIL_OUT, stoneDk);  // liszt3.ts:194
        }
        if (f == fh.size() - 1 && std::fmod(w, K.SKY_EVERY) == 0) {  // liszt3.ts:196 a roof light on the lower mansard slope
          const double f0 = K.SKY_F0, f1 = K.SKY_F1;
          auto pt = [&](double s, double f2) -> Q3 { return P3(s, -K.INSET * k2 * f2 + 0.04, eave + rise * k1 * f2); };  // liszt3.ts:197
          q({pt(c - K.SKY_W / 2, f0), pt(c + K.SKY_W / 2, f0), pt(c + K.SKY_W / 2, f1), pt(c - K.SKY_W / 2, f1)}, Q3{nx * 0.7, 0.7, nz * 0.7}, sky);  // liszt3.ts:198
        }
      }
    }
  }

  // liszt3.ts:205 flat roof: ear-clipped inset ring (chord interiors dropped, chord ends inset)
  std::vector<P> poly;  // liszt3.ts:206
  for (int v = 0; v < n; v++) {  // liszt3.ts:207
    if (inChord.count(v)) continue;  // liszt3.ts:208
    bool end = false; for (const Chord& c : chords) if (c.i0 == v || c.i1 == v) { end = true; break; }
    poly.push_back(end ? insetOf(v) : ring[v]);  // liszt3.ts:209
  }
  std::vector<int> idx;
  for (int i = 0; i < (int)poly.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // liszt3.ts:211
  int guard = 0;  // liszt3.ts:212
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // liszt3.ts:213
  while (idx.size() > 3 && guard++ < 400) {  // liszt3.ts:214
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // liszt3.ts:216
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = poly[ia], b = poly[ib], c = poly[ic];  // liszt3.ts:217
      if (cross(a, b, c) <= 1e-9) continue;  // liszt3.ts:218
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, poly[k]) >= 0 && cross(b, c, poly[k]) >= 0 && cross(c, a, poly[k]) >= 0) { some = true; break; }  // liszt3.ts:219
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // liszt3.ts:220
    }
    if (!cut) break;  // liszt3.ts:222
  }
  if (idx.size() == 3) T(poly[idx[0]], poly[idx[1]], poly[idx[2]]);  // liszt3.ts:224

  // liszt3.ts:226 two stone chimney stacks standing out of the roof, set back from the street corner
  double ps0 = 0, ps1 = 0; for (const P& p : poly) ps0 = ps0 + p[0]; for (const P& p : poly) ps1 = ps1 + p[1];
  const P mid = {ps0 / (double)poly.size(), ps1 / (double)poly.size()};  // liszt3.ts:227
  auto stack = [&](double cx, double cz) {  // liszt3.ts:228
    const double h = K.CHIMNEY / 2, y1 = ridge + K.CHIMNEY_H;  // liszt3.ts:229
    auto f = [&](double x0, double z0, double x1, double z1, const Q3& nn) { q({Q3{x0, ridge, z0}, Q3{x1, ridge, z1}, Q3{x1, y1, z1}, Q3{x0, y1, z0}}, nn, stoneLt); };  // liszt3.ts:230
    f(cx - h, cz - h, cx + h, cz - h, Q3{0, 0, -1}); f(cx + h, cz - h, cx + h, cz + h, Q3{1, 0, 0}); f(cx + h, cz + h, cx - h, cz + h, Q3{0, 0, 1}); f(cx - h, cz + h, cx - h, cz - h, Q3{-1, 0, 0});  // liszt3.ts:231
    q({Q3{cx - h - 0.08, y1, cz - h - 0.08}, Q3{cx + h + 0.08, y1, cz - h - 0.08}, Q3{cx + h + 0.08, y1, cz + h + 0.08}, Q3{cx - h - 0.08, y1, cz + h + 0.08}}, Q3{0, 1, 0}, stoneDk);  // liszt3.ts:232
  };
  stack(mid[0] + 1.5, mid[1] + 0.5); stack(mid[0] - 2.2, mid[1] - 0.8);  // liszt3.ts:236
}
}  // namespace geo
