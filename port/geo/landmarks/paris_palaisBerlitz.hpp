// paris/commercial1/palaisBerlitz.ts — Palais Berlitz (Palais de Hanovre), Paris 2e, whole file. Line-by-line; `// palaisBerlitz.ts:N` tags.
#pragma once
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

namespace berlitz_ts {  // palaisBerlitz.ts's file-local names
using P = std::array<double, 2>;  // palaisBerlitz.ts:13
using Q3 = V3;  // palaisBerlitz.ts:14
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // palaisBerlitz.ts:15
// palaisBerlitz.ts:17
struct ConstBerlitz {
  double GROUND, FLOOR, FLOORS, CORNICE;  // eave = 25.4
  double SET1, SET1_H, SET2, SET2_H, PARAPET;
  double CORNER_L, CORNER_UP;  // edges shorter than CORNER_L are the chamfered corners, raised CORNER_UP above the top
  double BAY, MARGIN, WIN_W, WIN_IN;
  double PIER_EVERY, PIER_W, PIER_OUT, PIER_CAP, ARC_W, ARC_IN;
  double DOOR_W, DOOR_H, ARCH_W, ARCH_SEG;
};
inline const ConstBerlitz PALAIS_BERLITZ = {5.6, 3.2, 6, 0.6, 1.6, 3.3, 3.4, 3.0, 0.6, 9, 3.4, 3.7, 1.0, 2.5, 0.12, 4, 0.9, 0.55, 1.4, 0.7, 1.2, 4.2, 8.5, 1.6, 5};
// palaisBerlitz.ts:26
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
// palaisBerlitz.ts:47
struct F { P a; P u; double nx, nz, l; };
}  // namespace berlitz_ts

// palaisBerlitz.ts:28 — palaisBerlitz: Art Deco block, arcade, paired windows, fluted piers, two set-back attics, chamfered corners
inline void palaisBerlitz(MeshBuilder& out, const Fit& fit) {
  using berlitz_ts::P;
  using berlitz_ts::Q3;
  using berlitz_ts::F;
  const berlitz_ts::ConstBerlitz& K = berlitz_ts::PALAIS_BERLITZ;  // palaisBerlitz.ts:29
  const Rgb stone = hex("#ddd6c6"), stoneLt = hex("#ece6d8"), stoneDk = hex("#bdb5a3"), glass = hex("#3a4650"), dark = hex("#262c31"), roof = hex("#77797a"), sign = hex("#a69a80");  // palaisBerlitz.ts:30
  std::vector<P> raw;  // palaisBerlitz.ts:31
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = berlitz_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // palaisBerlitz.ts:32
  const int n = (int)ring.size();  // palaisBerlitz.ts:33
  const double eave = K.GROUND + K.FLOORS * K.FLOOR + K.CORNICE, top1 = eave + K.SET1_H, top2 = top1 + K.SET2_H;  // palaisBerlitz.ts:34
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, berlitz_ts::UVq, c, 0); };  // palaisBerlitz.ts:35
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, berlitz_ts::UVq, c, 0); };  // palaisBerlitz.ts:36
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // palaisBerlitz.ts:37
  auto insetBy = [&](double d) -> std::vector<P> {  // palaisBerlitz.ts:38
    std::vector<P> r;
    for (int i = 0; i < n; i++) {
      const P p = ring[i];
      const P n1 = nrmOf(ring[(i + n - 1) % n], p), n2 = nrmOf(p, ring[(i + 1) % n]);  // palaisBerlitz.ts:39
      double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
      const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
      mx /= ml; mz /= ml;  // palaisBerlitz.ts:40
      const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // palaisBerlitz.ts:41
      r.push_back(P{p[0] - mx * d * k, p[1] - mz * d * k});  // palaisBerlitz.ts:42
    }
    return r;
  };
  const std::vector<P> in1 = insetBy(K.SET1), in2 = insetBy(K.SET2);  // palaisBerlitz.ts:44

  // palaisBerlitz.ts:47
  auto frame = [&](const P& a, const P& b) -> F { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; const P nn = nrmOf(a, b); return F{a, P{(b[0] - a[0]) / l, (b[1] - a[1]) / l}, nn[0], nn[1], l}; };
  auto P3 = [](const F& f, double s, double v, double y) -> Q3 { return Q3{f.a[0] + f.u[0] * s + f.nx * v, y, f.a[1] + f.u[1] * s + f.nz * v}; };  // palaisBerlitz.ts:48
  auto face = [&](const F& f, double s0, double s1, double y0, double y1, double v, const Rgb& c) {  // palaisBerlitz.ts:49
    if (y1 - y0 < 0.01 || s1 - s0 < 0.01) return;  // palaisBerlitz.ts:50
    q({P3(f, s0, v, y0), P3(f, s1, v, y0), P3(f, s1, v, y1), P3(f, s0, v, y1)}, Q3{f.nx, 0, f.nz}, c);  // palaisBerlitz.ts:51
  };
  auto boss = [&](const F& f, double s0, double s1, double y0, double y1, double v, const Rgb& c, bool top = true) {  // palaisBerlitz.ts:53
    face(f, s0, s1, y0, y1, v, c);  // palaisBerlitz.ts:54
    q({P3(f, s0, 0, y0), P3(f, s0, v, y0), P3(f, s0, v, y1), P3(f, s0, 0, y1)}, Q3{-f.u[0], 0, -f.u[1]}, c);  // palaisBerlitz.ts:55
    q({P3(f, s1, v, y0), P3(f, s1, 0, y0), P3(f, s1, 0, y1), P3(f, s1, v, y1)}, Q3{f.u[0], 0, f.u[1]}, c);  // palaisBerlitz.ts:56
    if (top) q({P3(f, s0, v, y1), P3(f, s1, v, y1), P3(f, s1, 0, y1), P3(f, s0, 0, y1)}, Q3{0, 1, 0}, c);  // palaisBerlitz.ts:57
  };
  auto arch = [&](const F& f, double c, double w, double y0, double y1, double v, const Rgb& col) {  // palaisBerlitz.ts:59
    const double r = w / 2, spring = y1 - r;  // palaisBerlitz.ts:60
    face(f, c - r, c + r, y0, spring, v, col);  // palaisBerlitz.ts:61
    for (double k = 0; k < K.ARCH_SEG; k++) {  // palaisBerlitz.ts:62
      const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;  // palaisBerlitz.ts:63
      tri(P3(f, c, v, spring), P3(f, c + r * jsCos(t0), v, spring + r * jsSin(t0)), P3(f, c + r * jsCos(t1), v, spring + r * jsSin(t1)), Q3{f.nx, 0, f.nz}, col);  // palaisBerlitz.ts:64
    }
  };
  // palaisBerlitz.ts:67 fluted pier: a proud shaft with two flute grooves, rounded cap rising above the eave
  auto pier = [&](const F& f, double s) {
    const double h = K.PIER_W / 2;  // palaisBerlitz.ts:69
    boss(f, s - h, s + h, K.GROUND - 0.4, eave + K.PIER_CAP * 0.5, K.PIER_OUT, stoneLt, false);  // palaisBerlitz.ts:70
    for (const double d : {-h / 3, h / 3}) face(f, s + d - 0.06, s + d + 0.06, K.GROUND, eave - 0.4, K.PIER_OUT + 0.01, stoneDk);  // palaisBerlitz.ts:71
    const double y0 = eave + K.PIER_CAP * 0.5, seg = 4;  // palaisBerlitz.ts:72
    for (double k = 0; k < seg; k++) {  // palaisBerlitz.ts:73 quarter-round cap as stepped segments
      const double a0 = M_PI / 2 * k / seg, a1 = M_PI / 2 * (k + 1) / seg, r = K.PIER_OUT;  // palaisBerlitz.ts:74
      const double v0 = r * jsCos(a0), v1 = r * jsCos(a1), yA = y0 + K.PIER_CAP * 0.5 * jsSin(a0), yB = y0 + K.PIER_CAP * 0.5 * jsSin(a1);  // palaisBerlitz.ts:75
      q({P3(f, s - h, v0, yA), P3(f, s + h, v0, yA), P3(f, s + h, v1, yB), P3(f, s - h, v1, yB)}, Q3{f.nx * 0.7, 0.7, f.nz * 0.7}, stoneLt);  // palaisBerlitz.ts:76
      q({P3(f, s - h, 0, yA), P3(f, s - h, v0, yA), P3(f, s - h, v1, yB), P3(f, s - h, 0, yB)}, Q3{-f.u[0], 0, -f.u[1]}, stoneLt);  // palaisBerlitz.ts:77
      q({P3(f, s + h, v0, yA), P3(f, s + h, 0, yA), P3(f, s + h, 0, yB), P3(f, s + h, v1, yB)}, Q3{f.u[0], 0, f.u[1]}, stoneLt);  // palaisBerlitz.ts:78
    }
  };

  for (int i = 0; i < n; i++) {  // palaisBerlitz.ts:82
    const P a = ring[i], b = ring[(i + 1) % n];
    const F f = frame(a, b);
    const double l = f.l;  // palaisBerlitz.ts:83
    if (l < 0.2) continue;  // palaisBerlitz.ts:84
    const bool corner = l < K.CORNER_L;  // palaisBerlitz.ts:85
    // palaisBerlitz.ts:86 set-back storeys and terraces
    const F f1 = frame(in1[i], in1[(i + 1) % n]), f2 = frame(in2[i], in2[(i + 1) % n]);  // palaisBerlitz.ts:87
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{in1[(i + 1) % n][0], eave, in1[(i + 1) % n][1]}, Q3{in1[i][0], eave, in1[i][1]}}, Q3{0, 1, 0}, roof);  // palaisBerlitz.ts:88
    q({Q3{in1[i][0], top1, in1[i][1]}, Q3{in1[(i + 1) % n][0], top1, in1[(i + 1) % n][1]}, Q3{in2[(i + 1) % n][0], top1, in2[(i + 1) % n][1]}, Q3{in2[i][0], top1, in2[i][1]}}, Q3{0, 1, 0}, roof);  // palaisBerlitz.ts:89
    face(f, 0, l, eave, eave + K.PARAPET, 0, stoneLt);  // palaisBerlitz.ts:90
    face(f1, 0, f1.l, eave, top1, 0, stone); face(f1, 0, f1.l, top1, top1 + K.PARAPET, 0, stoneLt);  // palaisBerlitz.ts:91
    face(f2, 0, f2.l, top1, top2, 0, stone);  // palaisBerlitz.ts:92
    if (corner) {  // palaisBerlitz.ts:93 raised corner block with the lettering band
      boss(f2, 0, f2.l, top2, top2 + K.CORNER_UP, 0, stone);  // palaisBerlitz.ts:94
      face(f2, 0.6, f2.l - 0.6, top2 + 0.8, top2 + 2.0, 0.03, sign);  // palaisBerlitz.ts:95
    }
    {  // palaisBerlitz.ts:97
      const F ffs[2] = {f1, f2};
      const double ys[2][2] = {{eave + 0.7, top1 - 0.4}, {top1 + 0.5, top2 - 0.3}};
      for (int t = 0; t < 2; t++) {
        const F& ff = ffs[t];
        const double nw = std::floor(ff.l / K.BAY);  // palaisBerlitz.ts:98
        for (double w = 0; w < nw; w++) arch(ff, (w + 0.5) * ff.l / nw, K.ARCH_W, ys[t][0], ys[t][1], 0.04, glass);  // palaisBerlitz.ts:99
      }
    }
    // palaisBerlitz.ts:101 main wall
    face(f, 0, l, K.GROUND, eave, 0, stone);  // palaisBerlitz.ts:102
    boss(f, 0, l, eave - K.CORNICE, eave, 0.35, stoneLt);  // palaisBerlitz.ts:103
    boss(f, 0, l, K.GROUND - 0.4, K.GROUND, 0.25, stoneLt);  // palaisBerlitz.ts:104
    if (corner) {  // palaisBerlitz.ts:105
      face(f, 0, l, 0, K.GROUND, 0, stoneDk);  // palaisBerlitz.ts:106
      const double dw = jsMin(K.DOOR_W, l - 2 * K.PIER_W - 0.4);  // palaisBerlitz.ts:107
      face(f, l / 2 - dw / 2, l / 2 + dw / 2, 0, K.DOOR_H, 0.04, dark);  // palaisBerlitz.ts:108
      for (double fl = 0; fl < K.FLOORS; fl++) { const double y = K.GROUND + fl * K.FLOOR; if (y + 0.5 > K.DOOR_H) face(f, l / 2 - dw / 2, l / 2 + dw / 2, y + 0.5, y + K.FLOOR - 0.5, K.WIN_IN, glass); }  // palaisBerlitz.ts:109
      pier(f, K.PIER_W / 2 + 0.05); pier(f, l - K.PIER_W / 2 - 0.05);  // palaisBerlitz.ts:110
      continue;  // palaisBerlitz.ts:111
    }
    const double nb = jsMax(1, jsRound((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // palaisBerlitz.ts:113
    // palaisBerlitz.ts:114 ground arcade: piers proud, dark recess between
    face(f, 0, l, 0, K.GROUND - 0.4, -K.ARC_IN, dark);  // palaisBerlitz.ts:115
    for (double w = 0; w <= nb; w++) {  // palaisBerlitz.ts:116
      const double s = K.MARGIN + w * bw;  // palaisBerlitz.ts:117
      boss(f, jsMax(0, s - K.ARC_W / 2), jsMin(l, s + K.ARC_W / 2), 0, K.GROUND - 0.4, 0, stone, false);  // palaisBerlitz.ts:118
      F fb = f; fb.a = P{f.a[0] - f.nx * K.ARC_IN, f.a[1] - f.nz * K.ARC_IN};  // palaisBerlitz.ts:119
      face(fb, jsMax(0, s - K.ARC_W / 2), jsMin(l, s + K.ARC_W / 2), 0, K.GROUND - 0.4, K.ARC_IN, stone);
    }
    boss(f, 0, K.MARGIN, 0, K.GROUND, 0.01, stone, false); boss(f, l - K.MARGIN, l, 0, K.GROUND, 0.01, stone, false);  // palaisBerlitz.ts:121
    // palaisBerlitz.ts:122 window bays: paired lights as one recessed glazed panel per floor, thin string courses
    for (double w = 0; w < nb; w++) {  // palaisBerlitz.ts:123
      const double c = K.MARGIN + (w + 0.5) * bw;  // palaisBerlitz.ts:124
      for (double fl = 0; fl < K.FLOORS; fl++) {  // palaisBerlitz.ts:125
        const double y = K.GROUND + fl * K.FLOOR;  // palaisBerlitz.ts:126
        face(f, c - K.WIN_W / 2, c + K.WIN_W / 2, y + 0.75, y + K.FLOOR - 0.35, K.WIN_IN, glass);  // palaisBerlitz.ts:127
        face(f, c - 0.05, c + 0.05, y + 0.75, y + K.FLOOR - 0.35, K.WIN_IN + 0.01, stoneLt);  // palaisBerlitz.ts:128
      }
    }
    for (double fl = 1; fl < K.FLOORS; fl++) boss(f, 0, l, K.GROUND + fl * K.FLOOR + 0.55, K.GROUND + fl * K.FLOOR + 0.7, 0.08, stoneLt, false);  // palaisBerlitz.ts:131
    for (double w = 0; w <= nb; w += K.PIER_EVERY) pier(f, K.MARGIN + w * bw);  // palaisBerlitz.ts:132
    if (std::fmod(nb, K.PIER_EVERY) != 0) pier(f, l - K.MARGIN);  // palaisBerlitz.ts:133
  }

  // palaisBerlitz.ts:136 flat roof: ear-clipped top inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)in2.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // palaisBerlitz.ts:137
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], top2, c[1]}, Q3{b[0], top2, b[1]}, Q3{a[0], top2, a[1]}, Q3{c[0], top2, c[1]}}, Q3{0, 1, 0}, roof); };  // palaisBerlitz.ts:138
  int guard = 0;  // palaisBerlitz.ts:139
  while (idx.size() > 3 && guard++ < 400) {  // palaisBerlitz.ts:140
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // palaisBerlitz.ts:142
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = in2[ia], b = in2[ib], c = in2[ic];  // palaisBerlitz.ts:143
      if (cross(a, b, c) <= 1e-9) continue;  // palaisBerlitz.ts:144
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, in2[k]) >= 0 && cross(b, c, in2[k]) >= 0 && cross(c, a, in2[k]) >= 0) { some = true; break; }  // palaisBerlitz.ts:145
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // palaisBerlitz.ts:146
    }
    if (!cut) break;  // palaisBerlitz.ts:148
  }
  if (idx.size() == 3) T(in2[idx[0]], in2[idx[1]], in2[idx[2]]);  // palaisBerlitz.ts:150
}
}  // namespace geo
